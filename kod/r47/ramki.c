/* Rozdział 47.6–47.7: ramki czujników DHT22 i DS18B20 oraz pilotów NEC i RC5.
   Wydruk przez UART. Czujniki i piloty zastępują modele: tablice odstępów między zboczami
   i model czujnika DS18B20 (model_ow.h). Tablice są statyczne (stos 8051 -> 18.5). */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "lfsr.h"
#include "manchester.h"
#include "ramki.h"
#include "model_ow.h"
#include "ow.h"
#include "pilot.h"
#include "nadajniki.h"

static uint16_t odstepy[40];
static uint8_t odstepy8[40];
static uint8_t bajty[9];

/* --- 47.6: czujniki ------------------------------------------------------------------------- */

static void wiersz_dht(const uint8_t *ramka, int8_t zegar)
{
    uint8_t i, dobra;

    nad_zegar = zegar;
    nad_drganie = (uint8_t)(zegar ? 5U : 0U);
    dht22_nadaj(ramka, odstepy8);
    dobra = dht22_dekoduj(odstepy8, bajty);
    wyslij_tekst(" ");
    for (i = 0; i < 5U; i++) {
        wyslij_znak(' ');
        wyslij_hex8(ramka[i]);
    }
    procent(zegar);
    if (dobra) {
        wyslij_tekst("  dobra  ");
        wyslij_dziesiate((int16_t)dht22_wilgotnosc(bajty));
        wyslij_tekst("  ");
        wyslij_dziesiate(dht22_temperatura(bajty));
    } else {
        wyslij_tekst("  odrzucona");
    }
    nowy_wiersz();
}

static void czujniki(void)
{
    static const uint8_t r1[5] = { 0x02, 0x8C, 0x01, 0x5F, 0xEE };  /* przykład z noty */
    static const uint8_t r2[5] = { 0x01, 0xF4, 0x80, 0x65, 0xDA };  /* 50,0 %, -10,1 st. C */
    static const uint8_t r3[5] = { 0x02, 0x8C, 0x01, 0x5F, 0xEF };  /* zła suma */
    static const int16_t kody[] = { 0x0191, 0x00A2, 0x0008, 0x0000, (int16_t)0xFFF8,
                                    (int16_t)0xFF5E, (int16_t)0xFE6F, (int16_t)0xFC90, 0x07D0 };
    static const uint8_t rom[8] = { 0x02, 0x1C, 0xB8, 0x01, 0x00, 0x00, 0x00, 0xA2 };
    uint8_t i, k, dobra;

    wyslij_tekst("DHT22; kolumny: ramka, blad zegara czujnika [%], ocena, wilgotnosc [%],\r\n");
    wyslij_tekst("    temperatura [st. C]\r\n");
    los_ziarno(0x4321U);
    wiersz_dht(r1, 0);
    wiersz_dht(r1, 15);
    wiersz_dht(r2, -15);
    wiersz_dht(r3, 15);
    wiersz_dht(r1, 35);

    wyslij_tekst("CRC-8 numeru seryjnego 02 1C B8 01 00 00 00:  ");
    wyslij_hex8(ow_crc8(rom, 7));
    wyslij_tekst(", razem z bajtem CRC:  ");
    wyslij_hex8(ow_crc8(rom, 8));
    nowy_wiersz();

    wyslij_tekst("DS18B20 (model); kolumny: dziewiec bajtow pamieci, ocena, temperatura\r\n");
    for (k = 0; k < 12U; k++) {
        if (k >= 1U && k <= 9U) {
            mo_ustaw_temperature(kody[k - 1U]);
            (void)ds18b20_mierz();              /* k = 0: odczyt bez pomiaru, zaraz po włączeniu */
        }
        mo_przeklamanie = (uint8_t)((k == 10U) ? 37U : 0U);
        mo_odlaczony = (uint8_t)(k == 11U);
        for (i = 0; i < 9U; i++) {
            bajty[i] = 0;
        }
        dobra = ds18b20_czytaj(bajty);
        wyslij_tekst(" ");
        for (i = 0; i < 9U; i++) {
            wyslij_znak(' ');
            wyslij_hex8(bajty[i]);
        }
        if (dobra) {
            wyslij_tekst("  dobra  ");
            wyslij_setne(ds18b20_temperatura(bajty));
        } else {
            wyslij_tekst(mo_odlaczony ? "  brak odpowiedzi" : "  zle CRC");
        }
        nowy_wiersz();
    }
    wyslij_tekst("  naruszenia czasow zgloszone przez model:");
    liczba(mo_bledy);
    wyslij_tekst(", czas jednego odczytu [us]:");
    {
        uint32_t t0 = mo_czas;

        mo_odlaczony = 0;
        (void)ds18b20_czytaj(bajty);
        liczba(mo_czas - t0);
    }
    nowy_wiersz();
}

/* --- 47.7: piloty --------------------------------------------------------------------------- */

static uint16_t proba_nec(int8_t zegar)      /* ile z 200 ramek odebrano poprawnie */
{
    nec_t d;
    uint16_t dobre = 0, n;
    uint8_t i, a, r, adres = 0, rozkaz = 0, wynik;

    los_ziarno(0x7777U);
    nad_zegar = zegar;
    nad_drganie = 100;
    nec_init(&d);
    for (n = 0; n < 200U; n++) {
        a = los_bajt();
        r = los_bajt();
        nec_nadaj(a, r, odstepy);
        wynik = NEC_NIC;
        for (i = 0; i < 33U && wynik == NEC_NIC; i++) {
            wynik = nec_zbocze(&d, odstepy[i], &adres, &rozkaz);
        }
        if (wynik == NEC_RAMKA && adres == a && rozkaz == r) {
            dobre++;
        }
    }
    return dobre;
}

static void piloty(void)
{
    static const int8_t zegary[] = { -12, -6, 0, 6, 12 };
    static const uint16_t powtorzenie = NEC_POWT_US;
    static const uint8_t adres_proby = 0xEC, rozkaz_proby = 0x58;
    nec_t d;
    rc5_t rc;
    uint8_t i, adres = 0, rozkaz = 0, wynik = NEC_NIC, ile;
    uint16_t bity;

    nad_zegar = 0;
    nad_drganie = 0;
    wyslij_tekst("NEC: adres 0xEC, rozkaz 0x58; bity w kolejnosci nadawania:\r\n  ");
    nec_nadaj(adres_proby, rozkaz_proby, odstepy);
    for (i = 1; i < 33U; i++) {
        wyslij_znak((char)((odstepy[i] >= 1688U) ? '1' : '0'));
        if ((i & 7U) == 0U && i < 32U) {
            wyslij_znak(' ');
        }
    }
    nowy_wiersz();
    nec_init(&d);
    for (i = 0; i < 33U; i++) {
        wynik = nec_zbocze(&d, odstepy[i], &adres, &rozkaz);
    }
    wyslij_tekst("  wynik dekodera, adres, rozkaz:");
    liczba(wynik);
    wyslij_tekst("  ");
    wyslij_hex8(adres);
    wyslij_tekst("  ");
    wyslij_hex8(rozkaz);
    wyslij_tekst("\r\n  odstep 11250 us (powtorzenie):");
    liczba(nec_zbocze(&d, powtorzenie, &adres, &rozkaz));
    odstepy[20] = (uint16_t)(odstepy[20] ^ (1125U ^ 2250U));    /* jeden bit odwrócony */
    for (i = 0; i < 33U; i++) {
        wynik = nec_zbocze(&d, odstepy[i], &adres, &rozkaz);
    }
    wyslij_tekst(";  ramka z jednym odwroconym bitem:");
    liczba(wynik);
    nowy_wiersz();
    wyslij_tekst("  200 ramek, drganie zboczy +-100 us; kolumny: blad zegara pilota [%],\r\n");
    wyslij_tekst("      ramki odebrane poprawnie\r\n");
    for (i = 0; i < 5U; i++) {
        procent(zegary[i]);
        liczba(proba_nec(zegary[i]));
        nowy_wiersz();
    }
    nad_zegar = 0;
    nad_drganie = 0;

    bity = (uint16_t)(0x3000U | (1U << 11) | (5U << 6) | 53U);  /* przełącznik 1, adres 5 */
    ile = man_nadaj(bity, 14, RC5_POLOWKA_US, odstepy);
    wyslij_tekst("RC5: przelacznik 1, adres 5, rozkaz 53; odstepy miedzy zboczami [us]:\r\n ");
    for (i = 0; i < ile; i++) {
        liczba(odstepy[i]);
        if (i == 9U) {
            wyslij_tekst("\r\n ");
        }
    }
    nowy_wiersz();
    los_ziarno(0x2468U);
    nad_zegar = 15;
    nad_drganie = 100;
    ile = man_nadaj(bity, 14, RC5_POLOWKA_US, odstepy);
    wyslij_tekst("  zegar pilota +15%, drganie +-100 us: wynik, przelacznik, adres, rozkaz:");
    liczba(rc5_dekoduj(odstepy, ile, &rc));
    liczba(rc.przelacznik);
    liczba(rc.adres);
    liczba(rc.rozkaz);
    nowy_wiersz();
    odstepy[3] = 3000;
    wyslij_tekst("  z odstepem 3000 us w srodku: wynik:");
    liczba(rc5_dekoduj(odstepy, ile, &rc));
    nowy_wiersz();
}

int main(void)
{
    start_init();
    czujniki();
    piloty();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
