/* Rozdział 49: wypisywanie liczb przez UART zestawu (bez printf) */
#ifndef LICZBY_H
#define LICZBY_H
#include <stdint.h>
#include "start.h"

static void wyslij_liczbe(uint32_t x)   /* dziesiętnie, bez zer wiodących */
{
    char cyfry[10];
    uint8_t n = 0;

    do {
        cyfry[n++] = (char)('0' + (uint8_t)(x % 10UL));
        x /= 10UL;
    } while (x != 0);
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

static inline void wyslij_hex8(uint8_t x)      /* dwie cyfry szesnastkowe */
{
    static const char cyfry[] = "0123456789ABCDEF";

    wyslij_znak(cyfry[x >> 4]);
    wyslij_znak(cyfry[x & 0x0FU]);
}

static inline void wyslij_modul(int16_t x)      /* sam znak minus, gdy liczba jest ujemna */
{
    if (x < 0) {
        wyslij_znak('-');
    }
}

static inline void wyslij_dziesiate(int16_t x)  /* liczba w dziesiątych częściach: -101 -> -10,1 */
{
    uint16_t m = (uint16_t)((x < 0) ? -(int32_t)x : x);

    wyslij_modul(x);
    wyslij_liczbe(m / 10U);
    wyslij_znak(',');
    wyslij_liczbe(m % 10U);
}

static inline void wyslij_setne(int16_t x)      /* liczba w setnych częściach: -1013 -> -10,13 */
{
    uint16_t m = (uint16_t)((x < 0) ? -(int32_t)x : x);

    wyslij_modul(x);
    wyslij_liczbe(m / 100U);
    wyslij_znak(',');
    if ((m % 100U) < 10U) {
        wyslij_znak('0');
    }
    wyslij_liczbe(m % 100U);
}

static inline void liczba(uint32_t x)
{
    wyslij_tekst("  ");
    wyslij_liczbe(x);
}

static inline void hex16(uint16_t x)
{
    wyslij_tekst("  ");
    wyslij_hex8((uint8_t)(x >> 8));
    wyslij_hex8((uint8_t)x);
}

static inline void dwojkowo(uint8_t x, uint8_t bitow)
{
    while (bitow--) {
        wyslij_znak((char)('0' + ((x >> bitow) & 1U)));
    }
}

static inline void procent(int8_t x)            /* liczba ze znakiem, np. +20 albo -6 */
{
    wyslij_tekst("  ");
    if (x != 0) {
        wyslij_znak((char)((x < 0) ? '-' : '+'));
    }
    wyslij_liczbe((uint8_t)((x < 0) ? -x : x));
}

static inline void nowy_wiersz(void)
{
    wyslij_tekst("\r\n");
}

#endif
