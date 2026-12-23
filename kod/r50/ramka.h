/* Rozdział 50.7: raport termostatu jako wiersz tekstu zabezpieczony CRC-16.

       $T,125,6000,5987,412,0*BC50<CR><LF>
          |   |    |    |   |  +-- CRC-16 (wielomian 0x1021, początek 0xFFFF) znaków między $ a *
          |   |    |    |   +----- stan: 0 praca, 1 awaria czujnika, 2 przegrzanie
          |   |    |    +--------- moc grzałki w promilach
          |   |    +-------------- temperatura w setnych częściach stopnia (może być ujemna)
          |   +------------------- temperatura zadana w setnych częściach stopnia
          +----------------------- czas od startu w sekundach                              */
#ifndef RAMKA_H
#define RAMKA_H
#include <stdint.h>
#include "tekst.h"              /* rozdział 48: liczba na tekst bez printf */
#include "crc.h"                /* rozdział 42: crc16_krok */
#include "przeliczenia.h"

#define RAMKA_MAX   40U         /* najdłuższa ramka ma 36 znaków i zero na końcu */

/* Składa ramkę w tablicy (co najmniej RAMKA_MAX znaków) i zwraca jej długość. */
static inline uint8_t ramka_zloz(char *r, uint16_t czas_s, int16_t zadana, int16_t temp,
                                 uint16_t moc_q15, uint8_t stan)
{
    uint8_t n = 0, i;
    uint16_t crc = 0xFFFFU;

    r[n++] = '$';
    r[n++] = 'T';
    r[n++] = ',';
    n = (uint8_t)(n + u16_na_tekst(czas_s, &r[n]));
    r[n++] = ',';
    n = (uint8_t)(n + i16_na_tekst(zadana, &r[n]));
    r[n++] = ',';
    n = (uint8_t)(n + i16_na_tekst(temp, &r[n]));
    r[n++] = ',';
    n = (uint8_t)(n + u16_na_tekst(q15_na_promile(moc_q15), &r[n]));
    r[n++] = ',';
    r[n++] = (char)('0' + stan);
    for (i = 1; i < n; i++) {           /* CRC wszystkiego po znaku $ */
        crc = crc16_krok(crc, (uint8_t)r[i]);
    }
    r[n++] = '*';
    n = (uint8_t)(n + na_hex(crc, 4, &r[n]));
    r[n++] = '\r';
    r[n++] = '\n';
    r[n] = '\0';
    return n;
}

/* Strona odbiorcza: 1, gdy napis ma postać $...*HHHH i CRC się zgadza.
   Znaki CR i LF na końcu są dozwolone. */
static inline uint8_t ramka_dobra(const char *r)
{
    uint16_t crc = 0xFFFFU, odebrane = 0;
    uint8_t i, w;

    if (*r++ != '$') {
        return 0;
    }
    while (*r != '*') {
        if (*r == '\0') {
            return 0;
        }
        crc = crc16_krok(crc, (uint8_t)*r++);
    }
    r++;
    for (i = 0; i < 4U; i++) {
        w = hex_wartosc(*r++);
        if (w == 0xFFU) {
            return 0;
        }
        odebrane = (uint16_t)((odebrane << 4) | w);
    }
    if (*r == '\r') {
        r++;
    }
    if (*r == '\n') {
        r++;
    }
    return (uint8_t)(*r == '\0' && odebrane == crc);
}

#endif
