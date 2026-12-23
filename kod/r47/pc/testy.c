/* Rozdział 47: testy na PC. Pełne przeglądy wszystkich wartości – szybkie na komputerze,
   zbyt długie dla symulatora mikrokontrolera. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../lfsr.h"
#include "../manchester.h"
#include "../hamming.h"
#include "../ramki.h"
#include "../pilot.h"
#include "../nadajniki.h"

static int bledy;

static void sprawdz(int warunek, const char *opis)
{
    printf("%s  %s\n", warunek ? "dobrze" : "ZLE   ", opis);
    if (!warunek) {
        bledy++;
    }
}

static int waga(unsigned x)
{
    int n = 0;

    for (; x; x &= x - 1U) {
        n++;
    }
    return n;
}

/* Czy ciągi bitów wyjściowych obu postaci są tym samym ciągiem przesuniętym w czasie. */
static long przesuniecie(uint16_t maska, uint8_t n)
{
    static uint8_t g[65535], f[65535];
    long okres = (1L << n) - 1L, i, s;
    uint16_t x = 1, y = 1, odczepy = lfsr_odczepy(maska, n);

    for (i = 0; i < okres; i++) {
        g[i] = (uint8_t)(x & 1U);
        f[i] = (uint8_t)(y & 1U);
        x = lfsr_galois(x, maska);
        y = lfsr_fib(y, odczepy, n);
    }
    for (s = 0; s < okres; s++) {
        for (i = 0; i < okres && g[i] == f[(i + s) % okres]; i++) {
        }
        if (i == okres) {
            return s;
        }
    }
    return -1;
}

/* CRC-8 magistrali 1-Wire policzone inaczej: w lewo, wielomian 0x31, z odbiciem bitów. */
static uint8_t odbij8(uint8_t x)
{
    uint8_t r = 0, i;

    for (i = 0; i < 8; i++) {
        r = (uint8_t)((r << 1) | ((x >> i) & 1U));
    }
    return r;
}

static uint8_t crc8_wzorzec(const uint8_t *dane, int n)
{
    uint8_t crc = 0;
    int i, k;

    for (i = 0; i < n; i++) {
        crc ^= odbij8(dane[i]);
        for (k = 0; k < 8; k++) {
            crc = (uint8_t)((crc & 0x80U) ? ((unsigned)crc << 1) ^ 0x31U : (unsigned)crc << 1);
        }
    }
    return odbij8(crc);
}

int main(void)
{
    static uint16_t odstepy[40];
    static uint8_t odstepy8[40];
    uint32_t x, okres;
    long s4, s8, s16;
    int a, b, i, k, dobrze, min;
    uint8_t dane[9], bajt, syndrom;
    double najgorszy = 0.0;

    s4 = przesuniecie(LFSR4_MASKA, 4);
    s8 = przesuniecie(LFSR8_MASKA, 8);
    s16 = przesuniecie(LFSR16_MASKA, 16);
    printf("przesuniecie ciagu Fibonacciego wzgledem Galois (4, 8, 16 bitow): %ld %ld %ld\n",
           s4, s8, s16);
    sprawdz(s4 >= 0 && s8 >= 0 && s16 >= 0, "obie postaci daja ten sam ciag, przesuniety w czasie");

    x = 1;
    okres = 0;
    do {
        x = lfsr32_krok(x);
        okres++;
    } while (x != 1UL && okres != 0UL);
    printf("okres rejestru 32-bitowego: %lu\n", (unsigned long)okres);
    sprawdz(okres == 0xFFFFFFFFUL, "rejestr 32-bitowy: okres 2^32 - 1");

    dobrze = 1;
    for (a = 0; a < 256; a++) {
        uint16_t w = man_koduj((uint8_t)a);

        dobrze &= (waga(w) == 8) && man_dekoduj(w, &bajt) && bajt == a;
        for (i = 0; i < 16; i++) {
            dobrze &= !man_dekoduj((uint16_t)(w ^ (1U << i)), &bajt);
        }
    }
    sprawdz(dobrze, "Manchester: 256 bajtow, osiem jedynek w slowie, kazda zla polowka wykryta");

    min = 8;
    for (a = 0; a < 16; a++) {
        for (b = a + 1; b < 16; b++) {
            k = waga(ham74_koduj((uint8_t)a) ^ ham74_koduj((uint8_t)b));
            min = (k < min) ? k : min;
        }
    }
    sprawdz(min == 3, "Hamming (7,4): odleglosc minimalna 3");
    min = 8;
    dobrze = 1;
    for (a = 0; a < 16; a++) {
        for (b = a + 1; b < 16; b++) {
            k = waga(ham84_koduj((uint8_t)a) ^ ham84_koduj((uint8_t)b));
            min = (k < min) ? k : min;
        }
        for (i = 0; i < 8; i++) {
            bajt = 0xFF;
            dobrze &= ham84_dekoduj((uint8_t)(ham84_koduj((uint8_t)a) ^ (1U << i)), &bajt)
                      == HAM_POPRAWIONY && bajt == a;
        }
        dobrze &= ham84_dekoduj(ham84_koduj((uint8_t)a), &bajt) == HAM_DOBRY && bajt == a;
    }
    sprawdz(min == 4 && dobrze, "Hamming (8,4): odleglosc 4, kazdy pojedynczy blad poprawiony");
    dobrze = 1;
    for (a = 0; a < 128; a++) {                 /* każde z 128 słów leży o najwyżej 1 bit od kodu */
        bajt = ham74_dekoduj((uint8_t)a, &syndrom);
        dobrze &= waga(ham74_koduj(bajt) ^ (unsigned)a) <= 1;
    }
    sprawdz(dobrze, "Hamming (7,4): kod doskonaly - kazde slowo 7-bitowe ma swoje slowo kodowe");

    dobrze = 1;
    srand(1);
    for (i = 0; i < 100000; i++) {
        for (k = 0; k < 9; k++) {
            dane[k] = (uint8_t)rand();
        }
        dobrze &= ow_crc8(dane, 9) == crc8_wzorzec(dane, 9);
    }
    sprawdz(dobrze, "CRC-8 1-Wire: zgodne z wersja liczona w lewo z odbiciem bitow");
    for (k = 0; k < 9; k++) {
        dane[k] = 0;
    }
    printf("CRC dziewieciu bajtow zerowych: %u (linia zwarta do masy wyglada na dobra ramke)\n",
           (unsigned)ow_crc8(dane, 9));

    dane[4] = 0x7F;
    for (a = -55 * 16; a <= 125 * 16; a++) {
        double blad;

        dane[0] = (uint8_t)a;
        dane[1] = (uint8_t)((uint16_t)a >> 8);
        blad = fabs(ds18b20_temperatura(dane) / 100.0 - a / 16.0);
        najgorszy = (blad > najgorszy) ? blad : najgorszy;
    }
    printf("DS18B20: najwiekszy blad przeliczenia: %.4f st. C\n", najgorszy);
    sprawdz(najgorszy < 0.00501, "DS18B20: przeliczenie na setne dokladne do 0,005 st. C");

    dobrze = 1;
    nad_drganie = 5;
    for (k = -15; k <= 15; k += 15) {           /* DHT22: wszystkie bajty danych po kolei */
        nad_zegar = (int8_t)k;
        for (a = 0; a < 256; a++) {
            uint8_t ramka[5], odebrane[5];

            ramka[0] = (uint8_t)a;
            ramka[1] = (uint8_t)(a * 7);
            ramka[2] = (uint8_t)(255 - a);
            ramka[3] = (uint8_t)(a * 13);
            ramka[4] = (uint8_t)(ramka[0] + ramka[1] + ramka[2] + ramka[3]);
            dht22_nadaj(ramka, odstepy8);
            dobrze &= dht22_dekoduj(odstepy8, odebrane) && odebrane[1] == ramka[1]
                      && odebrane[3] == ramka[3];
        }
    }
    sprawdz(dobrze, "DHT22: 768 ramek, zegar czujnika -15%, 0, +15%, drganie +-5 us");

    dobrze = 1;
    nad_zegar = 0;
    nad_drganie = 0;
    for (a = 0; a < 65536; a++) {
        nec_t d;
        uint8_t adres = 0, rozkaz = 0, wynik = NEC_NIC;

        nec_init(&d);
        nec_nadaj((uint8_t)a, (uint8_t)(a >> 8), odstepy);
        for (i = 0; i < 33; i++) {
            wynik = nec_zbocze(&d, odstepy[i], &adres, &rozkaz);
        }
        dobrze &= wynik == NEC_RAMKA && adres == (uint8_t)a && rozkaz == (uint8_t)(a >> 8);
    }
    sprawdz(dobrze, "NEC: 65536 par adres-rozkaz nadanych i odebranych");

    dobrze = 1;
    nad_drganie = 100;
    for (k = -15; k <= 15; k += 15) {
        nad_zegar = (int8_t)k;
        for (a = 0; a < 4096; a++) {
            rc5_t r;
            uint8_t ile = man_nadaj(0x3000UL | (uint32_t)a, 14, RC5_POLOWKA_US, odstepy);

            dobrze &= rc5_dekoduj(odstepy, ile, &r) && r.przelacznik == ((a >> 11) & 1)
                      && r.adres == ((a >> 6) & 0x1F) && r.rozkaz == (a & 0x3F);
        }
    }
    sprawdz(dobrze, "RC5: 4096 ramek, zegar -15%, 0, +15%, drganie +-100 us");

    printf(bledy ? "BLEDY: %d\n" : "wszystkie testy zaliczone\n", bledy);
    return bledy != 0;
}
