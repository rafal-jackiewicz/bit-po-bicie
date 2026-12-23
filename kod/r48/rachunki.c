/* Rozdział 48.2–48.5: liczba na tekst. Wydruki do rozdziału; wszystkie liczby wypisują
   funkcje z pliku tekst.h, program nie używa printf. */
#include <stdint.h>
#include "start.h"
#include "tekst.h"

static char t[40], pole[12];

/* Stałe argumenty funkcji inline podajemy przez zmienne: SDCC ostrzega, gdy po wstawieniu
   funkcji w miejsce wywołania część jej warunków staje się stała (-> 45.9). */
static const uint8_t z_grupami = 1U, bez_grup = 0U, osiem = 8U, szesnascie = 16U;
static const uint8_t bajt_5a = 0x5AU, bajt_59 = 0x59U;

static void odstep(void) { wyslij_tekst("  "); }
static void wiersz(void) { wyslij_tekst("\r\n"); }

static void pisz_u16(uint16_t x)
{
    (void)u16_na_tekst(x, t);
    wyslij_tekst(t);
}

static void w_polu(uint16_t x, uint8_t szerokosc, char wypelnienie)
{
    uint8_t n = u16_na_tekst(x, t);

    do_prawej(t, n, pole, szerokosc, wypelnienie);
    wyslij_tekst("[");
    wyslij_tekst(pole);
    wyslij_tekst("]");
}

static void dzielenia(uint16_t x)           /* 48.2: kolejne dzielenia przez 10 */
{
    wyslij_tekst("kolejne dzielenia; kolumny: liczba, iloraz, reszta\r\n");
    do {
        odstep(); pisz_u16(x);
        odstep(); pisz_u16((uint16_t)(x / 10U));
        odstep(); pisz_u16((uint16_t)(x % 10U));
        wiersz();
        x /= 10U;
    } while (x != 0);
}

static void cztery_metody(void)
{
    static const uint16_t liczby[6] = { 0U, 7U, 10U, 9056U, 40000U, 65535U };
    uint8_t i;

    wyslij_tekst("cztery metody; kolumny: dzielenie, mnozenie, odejmowanie, BCD\r\n");
    for (i = 0; i < 6U; i++) {
        odstep(); (void)u16_na_tekst(liczby[i], t); wyslij_tekst(t);
        odstep(); (void)u16_na_tekst_mnoz(liczby[i], t); wyslij_tekst(t);
        odstep(); (void)u16_na_tekst_odejm(liczby[i], t); wyslij_tekst(t);
        odstep(); (void)u16_na_tekst_bcd(liczby[i], t); wyslij_tekst(t);
        wiersz();
    }
}

static void znak_i_32_bity(void)
{
    static const int16_t ze_znakiem[5] = { 0, -1, 32767, -32767, -32767 - 1 };
    static const uint32_t dlugie[6] = { 0UL, 9999UL, 10000UL, 100000UL, 3000000042UL,
                                        4294967295UL };
    static const int32_t dlugie_zn[2] = { -1L, -2147483647L - 1L };
    uint8_t i;

    wyslij_tekst("ze znakiem, 16 bitow:");
    for (i = 0; i < 5U; i++) {
        odstep(); (void)i16_na_tekst(ze_znakiem[i], t); wyslij_tekst(t);
    }
    wiersz();
    wyslij_tekst("32 bity; kolumny: dzielenia 32-bitowe, kawalki po 4 cyfry\r\n");
    for (i = 0; i < 6U; i++) {
        odstep(); (void)u32_na_tekst(dlugie[i], t); wyslij_tekst(t);
        odstep(); (void)u32_na_tekst_czesci(dlugie[i], t); wyslij_tekst(t);
        wiersz();
    }
    wyslij_tekst("ze znakiem, 32 bity:");
    for (i = 0; i < 2U; i++) {
        odstep(); (void)i32_na_tekst(dlugie_zn[i], t); wyslij_tekst(t);
    }
    wiersz();
}

static void pola(void)
{
    static const uint16_t liczby[4] = { 7U, 42U, 1000U, 12345U };
    uint8_t i;

    wyslij_tekst("pole o szerokosci 4; kolumny: wypelnienie spacja, wypelnienie zerem\r\n");
    for (i = 0; i < 4U; i++) {
        odstep(); w_polu(liczby[i], 4, ' ');
        odstep(); w_polu(liczby[i], 4, '0');
        wiersz();
    }
}

static void szesnastkowo(void)              /* 48.4 */
{
    static const uint32_t liczby[4] = { 0x0AUL, 0xBEEFUL, 0x00C0FFEEUL, 0xA5C3UL };
    static const uint8_t cyfr[4] = { 2U, 4U, 8U, 4U };
    uint8_t i;

    wyslij_tekst("szesnastkowo i dwojkowo:\r\n");
    for (i = 0; i < 4U; i++) {
        odstep(); (void)na_hex(liczby[i], cyfr[i], t); wyslij_tekst(t);
        odstep(); (void)na_dwojkowy(liczby[i], (uint8_t)(cyfr[i] * 4U), z_grupami, t);
        wyslij_tekst(t);
        wiersz();
    }
    odstep(); (void)u8_na_hex(bajt_5a, t); wyslij_tekst(t);
    odstep(); (void)na_dwojkowy(bajt_5a, osiem, bez_grup, t); wyslij_tekst(t);
    odstep(); bcd_na_tekst(bajt_59, t); wyslij_tekst(t);
    wiersz();
}

static void skala_dziesietna(void)          /* 48.5 */
{
    static const int32_t liczby[6] = { 2506L, -5L, 7L, 100L, -12345L, 0L };
    static const uint8_t miejsc[6] = { 2U, 1U, 3U, 2U, 2U, 1U };
    uint8_t i;

    wyslij_tekst("skala dziesietna; kolumny: liczba calkowita, miejsc, tekst\r\n");
    for (i = 0; i < 6U; i++) {
        odstep(); (void)i32_na_tekst(liczby[i], t); wyslij_tekst(t);
        odstep(); pisz_u16(miejsc[i]);
        odstep(); (void)dziesietne_na_tekst(liczby[i], miejsc[i], t); wyslij_tekst(t);
        wiersz();
    }
}

static void format_q(void)
{
    /* wartość, liczba bitów ułamka */
    static const int32_t liczby[8] = { 0x0191L, 0x0191L, -0x0008L, 0x0180L, 0x7FFFL, -1L, -1L,
                                       205887L };
    static const uint8_t q[8] = { 4U, 4U, 4U, 8U, 15U, 8U, 8U, 16U };
    static const uint8_t miejsc[8] = { 2U, 1U, 1U, 2U, 3U, 2U, 4U, 4U };
    static const uint16_t ulamki[4] = { 0x8000U, 0x0001U, 0x1999U, 0xFFFFU };
    uint8_t i;

    wyslij_tekst("format Q; kolumny: liczba (hex), bitow ulamka, miejsc, tekst\r\n");
    for (i = 0; i < 8U; i++) {
        odstep(); (void)na_hex((uint32_t)liczby[i], osiem, t); wyslij_tekst(t);
        odstep(); pisz_u16(q[i]);
        odstep(); pisz_u16(miejsc[i]);
        odstep(); (void)q_na_tekst(liczby[i], q[i], miejsc[i], t); wyslij_tekst(t);
        wiersz();
    }
    wyslij_tekst("ulamek 16-bitowy; kolumny: licznik (hex), 16 cyfr po przecinku\r\n");
    for (i = 0; i < 4U; i++) {
        odstep(); (void)na_hex(ulamki[i], (uint8_t)(osiem / 2U), t); wyslij_tekst(t);
        odstep(); wyslij_tekst("0,"); ulamek_na_cyfry(ulamki[i], szesnascie, t); wyslij_tekst(t);
        wiersz();
    }
}

int main(void)
{
    static const uint16_t przyklad = 9056U;

    start_init();
    dzielenia(przyklad);
    cztery_metody();
    znak_i_32_bity();
    pola();
    szesnastkowo();
    skala_dziesietna();
    format_q();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
