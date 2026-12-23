/* Rozdział 8: arytmetyka stałoprzecinkowa bez typu float.
   1. Temperatura z czujnika DS18B20 (format Q12.4) wypisana z dwiema cyframi po przecinku.
   2. Kod przetwornika 10-bitowego przeliczony na miliwolty w arytmetyce 16-bitowej.
   3. Mnożenie dwóch liczb w formacie Q8.8. */
#include "start.h"

/* Stała w formacie Q8.8 zaokrąglona do najbliższej. Liczy ją kompilator, nie procesor. */
#define Q8_8(x)  ((int16_t)((int32_t)((x) * 256.0 + 32768.5) - 32768))

static void wyslij_liczbe(uint16_t x)               /* liczba dziesiętna bez zer wiodących */
{
    char cyfry[5];
    uint8_t n = 0;
    do {
        cyfry[n++] = (char)('0' + x % 10);
        x /= 10;
    } while (x != 0);
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

/* Wypisuje liczbę stałoprzecinkową ze znakiem; n to liczba bitów ułamkowych (od 1 do 8). */
static void wyslij_q(int16_t x, uint8_t n)
{
    uint16_t modul, ulamek;

    if (x < 0) {
        wyslij_znak('-');
        modul = (uint16_t)(-x);
    } else {
        modul = (uint16_t)x;
    }
    wyslij_liczbe(modul >> n);                      /* część całkowita: bity powyżej przecinka */
    ulamek = modul & ((1U << n) - 1);               /* część ułamkowa: n młodszych bitów */
    ulamek = (uint16_t)((ulamek * 100U) >> n);      /* ułamek * 100 = dwie cyfry dziesiętne */
    wyslij_znak(',');
    wyslij_znak((char)('0' + ulamek / 10));
    wyslij_znak((char)('0' + ulamek % 10));
}

/* Kod przetwornika 10-bitowego (0..1023) na miliwolty przy napięciu odniesienia 5 V.
   5000 / 1024 = 5 - 15 / 128, więc wszystkie wyniki pośrednie mieszczą się w 16 bitach. */
static uint16_t adc_na_mv(uint16_t kod)
{
    return (uint16_t)(5 * kod - ((15 * kod + 64) >> 7));
}

/* Mnożenie Q8.8 * Q8.8 -> Q8.8 z zaokrągleniem do najbliższej. */
static int16_t q_mnoz(int16_t a, int16_t b)
{
    int32_t iloczyn = (int32_t)a * b;               /* Q16.16: szesnaście bitów ułamkowych */
    return (int16_t)((iloczyn + 128) >> 8);         /* powrót do ośmiu bitów ułamkowych */
}

int main(void)
{
    /* odczyty czujnika DS18B20: liczba ze znakiem, cztery bity ułamkowe */
    static const int16_t czujnik[4] = { 0x0191, 0x0550, 0x0008, (int16_t)0xFF5E };
    static const uint16_t kody[4] = { 0, 1, 512, 1023 };
    int16_t a = Q8_8(3.25), b = Q8_8(-1.5), c;
    uint8_t i;

    start_init();

    while (1) {
        for (i = 0; i < 4; i++) {
            wyslij_tekst("temperatura ");
            wyslij_q(czujnik[i], 4);
            wyslij_tekst(" C\r\n");
            pokaz_bajt((uint8_t)(czujnik[i] >> 4)); /* na diodach: część całkowita */
            czekaj_ms(1500);
        }
        for (i = 0; i < 4; i++) {
            wyslij_tekst("kod ");
            wyslij_liczbe(kody[i]);
            wyslij_tekst(" = ");
            wyslij_liczbe(adc_na_mv(kody[i]));
            wyslij_tekst(" mV\r\n");
        }
        c = q_mnoz(a, b);
        wyslij_q(a, 8);
        wyslij_tekst(" * ");
        wyslij_q(b, 8);
        wyslij_tekst(" = ");
        wyslij_q(c, 8);
        wyslij_tekst("\r\n\r\n");
        czekaj_ms(1500);
    }
}
