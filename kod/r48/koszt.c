/* Rozdział 48: ile trwają zamiany liczby na tekst i tekstu na liczbę. Czas mierzy licznik
   przerwań 1 ms. Każda funkcja ma własne opakowanie (-> 45.9). Ostatni wariant to funkcja
   sprintf() z biblioteki kompilatora. */
#include <stdint.h>
#include <stdio.h>
#include "start.h"
#include "sekcja.h"
#include "tyk.h"
#include "tekst.h"

static volatile uint16_t milisekundy;

void tyk_przerwanie(void)               /* wykonuje się w przerwaniu, co 1 ms */
{
    milisekundy++;
}

static uint16_t teraz(void)
{
    sekcja_t s;
    uint16_t t;

    SEKCJA_START(s);                    /* 16 bitów na rdzeniu 8-bitowym: atomowo (-> 17.6) */
    t = milisekundy;
    SEKCJA_KONIEC(s);
    return t;
}

static char t[24];
static const uint8_t dwa = 2U, cztery = 4U;     /* stałe argumenty przez zmienne (-> 45.9) */
static char napis16[6] = "54321";
static char napis_dz[8] = "-123,45";

/* Suma kontrolna napisu: zależy od każdego znaku i od jego miejsca. Liczymy ją w osobnym
   przebiegu, poza pomiarem czasu, żeby jej koszt nie zależał od długości napisu. */
static uint16_t suma_napisu(void)
{
    uint16_t s = 0;
    uint8_t i;

    for (i = 0; t[i] != '\0'; i++) {
        s = (uint16_t)(s * 31U + (uint8_t)t[i]);
    }
    return s;
}

/* W pomiarze czasu każde opakowanie zwraca pierwszy i ostatni znak napisu. */
static uint16_t skrot(uint8_t dlugosc)
{
    return (uint16_t)((uint8_t)t[0] | ((uint16_t)(uint8_t)t[dlugosc - 1U] << 8));
}

static uint16_t f_dzielenie(uint16_t x) { return skrot(u16_na_tekst(x, t)); }
static uint16_t f_mnozenie(uint16_t x)  { return skrot(u16_na_tekst_mnoz(x, t)); }
static uint16_t f_odejm(uint16_t x)     { return skrot(u16_na_tekst_odejm(x, t)); }
static uint16_t f_bcd(uint16_t x)       { return skrot(u16_na_tekst_bcd(x, t)); }
static uint16_t f_u32(uint16_t x)       { return skrot(u32_na_tekst(3000000000UL + x, t)); }

static uint16_t f_u32_czesci(uint16_t x)
{
    return skrot(u32_na_tekst_czesci(3000000000UL + x, t));
}

static uint16_t f_hex(uint16_t x)       { return skrot(na_hex(x, cztery, t)); }
static uint16_t f_q(uint16_t x)         { return skrot(q_na_tekst((int16_t)x, cztery, dwa, t)); }

static uint16_t f_dziesietne(uint16_t x)
{
    return skrot(dziesietne_na_tekst((int16_t)x, dwa, t));
}

static uint16_t f_z_tekstu(uint16_t x)
{
    uint16_t w = 0;

    napis16[4] = (char)('0' + (uint8_t)(x & 7U));
    (void)tekst_na_u16(napis16, &w);
    return w;
}

static uint16_t f_z_dziesietnego(uint16_t x)
{
    int32_t w = 0;

    napis_dz[6] = (char)('0' + (uint8_t)(x & 7U));
    (void)tekst_na_dziesietne(napis_dz, dwa, &w);
    return (uint16_t)w;
}

static uint16_t f_sprintf(uint16_t x)
{
    return skrot((uint8_t)sprintf(t, "%u", x));
}
#define WARIANTOW 13U

static uint16_t f_pusta(uint16_t x)     /* sam koszt pętli, wywołania i funkcji skrot() */
{
    t[0] = (char)('0' + (uint8_t)(x & 7U));
    t[1] = '\0';
    return skrot(1);
}

static uint16_t licz(uint8_t wariant, uint16_t n)
{
    uint16_t x = (uint16_t)(54321U + (n & 7U));     /* zawsze pięć cyfr */

    switch (wariant) {
    case 0:  return f_pusta(x);
    case 1:  return f_dzielenie(x);
    case 2:  return f_mnozenie(x);
    case 3:  return f_odejm(x);
    case 4:  return f_bcd(x);
    case 5:  return f_u32(x);
    case 6:  return f_u32_czesci(x);
    case 7:  return f_hex(x);
    case 8:  return f_q(x);
    case 9:  return f_dziesietne(x);
    case 10: return f_z_tekstu(x);
    case 11: return f_z_dziesietnego(x);
    default: return f_sprintf(x);
    }
}

static void liczba(uint16_t x)
{
    char c[U16_ZNAKOW];

    (void)u16_na_tekst(x, c);
    wyslij_tekst(c);
}

int main(void)
{
    static const char *const nazwy[13] = {
        "pusta petla        ", "u16_na_tekst       ", "u16_na_tekst_mnoz  ", "u16_na_tekst_odejm ",
        "u16_na_tekst_bcd   ", "u32_na_tekst       ", "u32_na_tekst_czesci", "na_hex, 4 cyfry    ",
        "q_na_tekst         ", "dziesietne_na_tekst", "tekst_na_u16       ", "tekst_na_dziesietne",
        "sprintf %u         " };
    uint8_t wariant;
    uint16_t n, start, czas, suma;

    start_init();
    tyk_init();
    PRZERWANIA_WLACZ();
    wyslij_tekst("kolumny: funkcja, liczba wywolan, czas [ms], suma kontrolna\r\n");
    for (wariant = 0; wariant < WARIANTOW; wariant++) {
        suma = 0;
        start = teraz();
        for (n = 0; n < 2000U; n++) {
            suma = (uint16_t)(suma + licz(wariant, n));
        }
        czas = (uint16_t)(teraz() - start);     /* różnica modulo 2^16 (-> 16.5) */
        for (n = 0; n < 8U; n++) {              /* poza pomiarem: pełna suma napisów */
            suma = (uint16_t)(suma + licz(wariant, n));
            if (wariant < 10U || wariant == 12U) {
                suma = (uint16_t)(suma + suma_napisu());
            }
        }
        wyslij_tekst("  ");
        wyslij_tekst(nazwy[wariant]);
        wyslij_tekst("  2000  ");
        liczba(czas);
        wyslij_tekst("  ");
        liczba(suma);
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
