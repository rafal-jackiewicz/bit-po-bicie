/* Rozdział 45.1 i 45.9: czas funkcji bez math.h i ich odpowiedników z biblioteki.
   Funkcje całkowite liczone 2000 razy, biblioteczne 200 razy; czas mierzy licznik przerwań 1 ms. */
#include <stdint.h>
#include <math.h>
#include "start.h"
#include "liczby.h"
#include "sekcja.h"
#include "tyk.h"
#include "funkcje.h"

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

#define DWA_PI_PRZEZ_65536  9.5873799e-5f

/* Każda funkcja ma własne opakowanie. Bez nich funkcje `static inline` trafiłyby do jednej dużej
   funkcji z instrukcją switch, a w takiej SDCC 4.0.0 wytwarza dla log2_q11 błędny kod (-> 45.9). */
static uint16_t f_sin_tab(uint16_t kat)     { return (uint16_t)sin_tab(kat); }
static uint16_t f_sin_interp(uint16_t kat)  { return (uint16_t)sin_interp(kat); }
static uint16_t f_sin_wiel(uint16_t kat)    { return (uint16_t)sin_wiel(kat); }
static uint16_t f_pierwiastek(uint32_t x)   { return pierwiastek32(x); }
static uint16_t f_log2(uint32_t x)          { return log2_q11(x); }
static uint16_t f_exp2(uint16_t y)          { return (uint16_t)exp2_q11(y); }

static uint16_t f_cordic_sin(uint16_t kat)
{
    int16_t s, c;

    cordic_sincos(kat, &s, &c);
    return (uint16_t)s;
}

static uint16_t f_cordic_bieg(int16_t x, int16_t y)
{
    uint16_t m, kat = cordic_biegunowe(x, y, &m);

    return (uint16_t)(kat + m);
}

/* Jedno wywołanie wybranej funkcji dla argumentów zależnych od n; wynik idzie do sumy kontrolnej */
static uint16_t licz(uint8_t wariant, uint16_t n)
{
    uint16_t kat = (uint16_t)(n * 331U + 7U);
    uint32_t duza = (uint32_t)n * 2147483UL + 5UL;
    int16_t x = (int16_t)(n * 29U - 20000U), y = (int16_t)(n * 13U - 9000U);

    switch (wariant) {
    case 0:  return (uint16_t)(kat + (uint16_t)duza + (uint16_t)x + (uint16_t)y);
    case 1:  return f_sin_tab(kat);
    case 2:  return f_sin_interp(kat);
    case 3:  return f_sin_wiel(kat);
    case 4:  return f_cordic_sin(kat);
    case 5:  return f_pierwiastek(duza);
    case 6:  return f_cordic_bieg(x, y);
    case 7:  return f_log2(duza);
    case 8:  return f_exp2(kat);
    case 9:  return (uint16_t)(int16_t)(32767.0f * sinf((float)kat * DWA_PI_PRZEZ_65536));
    case 10: return (uint16_t)sqrtf((float)duza);
    case 11: return (uint16_t)(int16_t)(10430.378f * atan2f((float)y, (float)x));
    case 12: return (uint16_t)(2048.0f * 1.442695f * logf((float)duza));
    default: return (uint16_t)expf(0.6931472f / 2048.0f * (float)(kat >> 2));
    }
}

int main(void)
{
    static const char *const nazwy[] = {
        "same argumenty   ", "sin_tab          ", "sin_interp       ", "sin_wiel         ",
        "cordic_sincos    ", "pierwiastek32    ", "cordic_biegunowe ", "log2_q11         ",
        "exp2_q11         ", "sinf             ", "sqrtf            ", "atan2f           ",
        "logf             ", "expf             " };
    uint8_t wariant;
    uint16_t n, ile, start, czas, suma;

    start_init();
    tyk_init();
    PRZERWANIA_WLACZ();
    wyslij_tekst("kolumny: funkcja, liczba wywolan, czas [ms], suma kontrolna\r\n");
    for (wariant = 0; wariant < 14U; wariant++) {
        ile = (wariant < 9U) ? 2000U : 200U;
        suma = 0;
        start = teraz();
        for (n = 0; n < ile; n++) {
            suma = (uint16_t)(suma + licz(wariant, n));
        }
        czas = (uint16_t)(teraz() - start);     /* różnica modulo 2^16 (-> 16.5) */
        wyslij_tekst("  ");
        wyslij_tekst(nazwy[wariant]);
        wyslij_tekst("  ");
        wyslij_liczbe(ile);
        wyslij_tekst("  ");
        wyslij_liczbe(czas);
        wyslij_tekst("  ");
        wyslij_liczbe(suma);
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
