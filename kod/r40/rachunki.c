/* Rozdział 40: rachunki bez sprzętu – BCD, czas uniksowy, lata przestępne, dzień tygodnia,
   korekcja dryfu. Wydruk przez UART zestawu. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "kalendarz.h"
#include "rtc_pola.h"
#include "dryf.h"

static void pokaz(const char *opis, uint32_t x)
{
    wyslij_tekst(opis);
    wyslij_liczbe(x);
}

static void dwie(uint8_t x)             /* dwie cyfry, z zerem wiodącym */
{
    wyslij_znak((char)('0' + x / 10U));
    wyslij_znak((char)('0' + x % 10U));
}

static void hex8(uint32_t x)            /* osiem cyfr szesnastkowych */
{
    static const char cyfry[] = "0123456789ABCDEF";
    uint8_t i;

    for (i = 0; i < 8; i++) {
        wyslij_znak(cyfry[(uint8_t)(x >> 28)]);
        x <<= 4;
    }
}

static void hex2(uint8_t x)
{
    static const char cyfry[] = "0123456789ABCDEF";

    wyslij_znak(cyfry[x >> 4]);
    wyslij_znak(cyfry[x & 0x0FU]);
}

static void pokaz_date(const data_t *d, uint16_t dni)
{
    static const char nazwy[] = "ndpnwtsrczptso";
    uint8_t dt = dzien_tygodnia(dni);

    wyslij_liczbe(d->rok);
    wyslij_znak('-');
    dwie(d->miesiac);
    wyslij_znak('-');
    dwie(d->dzien);
    wyslij_znak(' ');
    dwie(d->godzina);
    wyslij_znak(':');
    dwie(d->minuta);
    wyslij_znak(':');
    dwie(d->sekunda);
    wyslij_znak(' ');
    wyslij_znak(nazwy[dt * 2U]);
    wyslij_znak(nazwy[dt * 2U + 1U]);
}

static void bcd(void)
{
    wyslij_tekst("BCD: 59 dziesietnie to bajt 0x");
    hex2(bin_na_bcd(59));
    pokaz("; bajt 0x23 to ", bcd_na_bin(0x23));
    wyslij_tekst("\r\n");
}

static void uniks(void)
{
    static const uint32_t chwile[] = {
        0UL, 86399UL, 951782400UL, 1709251199UL, 1709251200UL,
        2147483647UL, 2147483648UL, 4107542400UL, 4294967295UL
    };
    data_t d;
    uint8_t i;

    wyslij_tekst("licznik sekund -> data\r\n");
    for (i = 0; i < sizeof(chwile) / sizeof(chwile[0]); i++) {
        uint16_t dni = sekundy_na_date(chwile[i], &d);

        wyslij_tekst("  ");
        hex8(chwile[i]);
        wyslij_tekst("  ");
        pokaz_date(&d, dni);
        wyslij_tekst("\r\n");
    }
}

static void odwrotnie(void)
{
    data_t d, e;
    uint32_t t, bledow = 0;
    uint16_t n;

    d.rok = 2026;
    d.miesiac = 12;
    d.dzien = 21;
    d.godzina = 12;
    d.minuta = 30;
    d.sekunda = 0;
    t = data_na_sekundy(&d);
    pokaz("data -> licznik: 2026-12-21 12:30:00 to ", t);
    pokaz(", dzien numer ", data_na_dni(d.rok, d.miesiac, d.dzien));
    wyslij_tekst("\r\n");

    t = 0;                              /* tam i z powrotem: 430 chwil co 9 999 991 s */
    for (n = 0; n < 430; n++) {
        sekundy_na_date(t, &e);
        if (data_na_sekundy(&e) != t) {
            bledow++;
        }
        t += 9999991UL;
    }
    pokaz("tam i z powrotem, 430 chwil od 1970 do 2106: bledow ", bledow);
    wyslij_tekst("\r\n");
}

static void przestepne(void)
{
    static const uint16_t lata[] = { 1900, 2000, 2024, 2025, 2100, 2104 };
    uint8_t i;

    wyslij_tekst("lata przestepne:");
    for (i = 0; i < 6; i++) {
        pokaz("  ", lata[i]);
        wyslij_tekst(rok_przestepny(lata[i]) ? " tak" : " nie");
    }
    pokaz("\r\n  od 1970 do 2105 wlacznie: ", przestepnych_do(2105) - przestepnych_do(1969));
    wyslij_tekst("\r\n");
}

static void pola(void)
{
    data_t d, e;
    uint8_t rej[7], i;
    uint32_t tr, dr;

    sekundy_na_date(1709251199UL, &d);          /* 2024-02-29 23:59:59 */
    data_na_ds(&d, rej);
    wyslij_tekst("DS3231, rejestry 0..6:");
    for (i = 0; i < 7; i++) {
        wyslij_znak(' ');
        dwie(bcd_na_bin(rej[i]));
    }
    ds_na_date(rej, &e);
    pokaz("  -> licznik ", data_na_sekundy(&e));
    tr = f4_tr(&d);
    dr = f4_dr(&d);
    wyslij_tekst("\r\nSTM32F411: RTC_TR = 0x");
    hex8(tr);
    wyslij_tekst(", RTC_DR = 0x");
    hex8(dr);
    f4_na_date(tr, dr, &e);
    pokaz("  -> licznik ", data_na_sekundy(&e));
    wyslij_tekst("\r\n");
}

static void dryf(void)
{
    static const uint16_t ppm[] = { 2, 20, 100, 10000 };
    static const int16_t korekty[] = { -20, 20 };
    korekta_t k;
    uint32_t suma, s;
    uint8_t i;

    wyslij_tekst("dryf: ppm, ms na dobe, sekund do bledu 1 s\r\n");
    for (i = 0; i < 4; i++) {
        pokaz("  ", ppm[i]);
        pokaz("  ", dryf_ms_na_dobe(ppm[i]));
        pokaz("  ", sekund_do_bledu_1s(ppm[i]));
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("korekcja programowa 20 ppm przez dobe: tykniec dodanych\r\n");
    korekta_ustaw(&k, 20, 32768U);
    suma = 0;
    for (s = 0; s < SEKUND_W_DOBIE; s++) {
        suma += korekta_sekunda(&k);
    }
    pokaz("  kwarc 32768 Hz: ", suma);
    korekta_ustaw(&k, 20, 1000U);
    suma = 0;
    for (s = 0; s < SEKUND_W_DOBIE; s++) {
        suma += korekta_sekunda(&k);
    }
    pokaz("   przerwanie 1 kHz: ", suma);
    pokaz("\r\nkorekcja sprzetowa: 20 ppm to impulsow na 2^20: ", ppm_na_impulsy(20));
    pokaz(", 121 ppm: ", ppm_na_impulsy(121));
    wyslij_tekst("\r\n  RTC_CALR dla -20 ppm: 0x");
    hex8(f4_calr(korekty[0]));
    wyslij_tekst(", dla +20 ppm: 0x");
    hex8(f4_calr(korekty[1]));
    wyslij_tekst("\r\n");
}

int main(void)
{
    start_init();
    bcd();
    uniks();
    odwrotnie();
    przestepne();
    pola();
    dryf();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
