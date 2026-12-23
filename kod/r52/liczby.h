/* Rozdział 52: wypisywanie liczb przez UART zestawu (bez printf) */
#ifndef LICZBY_H
#define LICZBY_H
#include <stdint.h>
#include "start.h"

static inline void wyslij_liczbe(uint32_t x, uint8_t szerokosc)       /* dziesiętnie, do prawej */
{
    char cyfry[10];
    uint8_t n = 0;

    do {
        cyfry[n++] = (char)('0' + (uint8_t)(x % 10UL));
        x /= 10UL;
    } while (x != 0);
    while (szerokosc > n) {
        wyslij_znak(' ');
        szerokosc--;
    }
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

static inline void wyslij_hex8(uint8_t x)             /* dwie cyfry szesnastkowe */
{
    static const char cyfry[] = "0123456789ABCDEF";

    wyslij_znak(cyfry[x >> 4]);
    wyslij_znak(cyfry[x & 0x0FU]);
}

static inline void wyslij_bajty(const uint8_t *b, uint8_t n)   /* bajty szesnastkowo, ze spacjami */
{
    uint8_t i;

    for (i = 0; i < n; i++) {
        wyslij_znak(' ');
        wyslij_hex8(b[i]);
    }
}

static inline void wyslij_setne(int16_t x)      /* liczba w setnych częściach: -1013 -> -10,13 */
{
    uint16_t m = (uint16_t)((x < 0) ? -(int32_t)x : x);

    if (x < 0) {
        wyslij_znak('-');
    }
    wyslij_liczbe(m / 100U, 0);
    wyslij_znak(',');
    wyslij_znak((char)('0' + (uint8_t)((m % 100U) / 10U)));
    wyslij_znak((char)('0' + (uint8_t)(m % 10U)));
}

#endif
