/* Rozdział 32: wypisywanie liczb przez UART zestawu (bez printf) */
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

#endif
