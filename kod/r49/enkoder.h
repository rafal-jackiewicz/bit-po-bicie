/* Rozdział 49.5: dekoder enkodera kwadraturowego. Stan wyjść enkodera to dwa bity:
   bit 1 = A, bit 0 = B. Przy obrocie "w przód" stany idą w kolejności 00, 01, 11, 10
   (dwubitowy kod Graya, -> 10.3). Indeks tablicy to złączenie (poprzedni stan, nowy stan). */
#ifndef ENKODER_H
#define ENKODER_H
#include <stdint.h>
#include "pamiec.h"

#define ENK_BLAD    2           /* zmieniły się oba bity naraz: zgubiona próbka */

static const W_FLASH int8_t ENK_TAB[16] = {
    /* nowy:        00         01         10         11                    poprzedni */
                     0,        +1,        -1,  ENK_BLAD,                    /* 00 */
                    -1,         0,  ENK_BLAD,        +1,                    /* 01 */
                    +1,  ENK_BLAD,         0,        -1,                    /* 10 */
              ENK_BLAD,        -1,        +1,         0                     /* 11 */
};

typedef struct {
    uint8_t ab;             /* poprzedni stan wyjść: 0..3 */
    int16_t pozycja;        /* liczba zmian stanu: w przód +1, w tył -1 */
    int8_t reszta;          /* zmiany jeszcze nierozliczone na pełne kroki: -3..3 */
    uint8_t bledy;          /* ile razy zmieniły się oba bity naraz */
} enkoder_t;

static inline void enkoder_init(enkoder_t *e, uint8_t ab)
{
    e->ab = ab;
    e->pozycja = 0;
    e->reszta = 0;
    e->bledy = 0;
}

/* Wywoływana dla każdej próbki wyjść enkodera (ab = 0..3). Zwraca -1, 0 albo +1. */
static inline int8_t enkoder_probka(enkoder_t *e, uint8_t ab)
{
    int8_t ruch = ENK_TAB[(uint8_t)((e->ab << 2) | ab)];

    e->ab = ab;
    if (ruch == ENK_BLAD) {
        e->bledy++;
        return 0;
    }
    e->pozycja = (int16_t)(e->pozycja + ruch);
    e->reszta = (int8_t)(e->reszta + ruch);
    return ruch;
}

/* Pokrętło z zapadkami: jeden wyczuwalny krok to cztery zmiany stanu.
   Zwraca liczbę pełnych kroków od poprzedniego wywołania; niepełny krok zostaje w reszcie. */
static inline int8_t enkoder_kroki(enkoder_t *e)
{
    int8_t kroki = (int8_t)(e->reszta / 4);

    e->reszta = (int8_t)(e->reszta - (int8_t)(kroki * 4));
    return kroki;
}

/* Dekoder naiwny, do porównania: liczy zbocza narastające A, kierunek bierze z B. */
typedef struct {
    uint8_t a;              /* poprzedni stan wyjścia A */
    int16_t pozycja;
} naiwny_t;

static inline void naiwny_probka(naiwny_t *n, uint8_t ab)
{
    uint8_t a = (uint8_t)(ab >> 1), b = (uint8_t)(ab & 1U);

    if (a && !n->a) {                   /* zbocze narastające A */
        n->pozycja = (int16_t)(n->pozycja + (b ? 1 : -1));
    }
    n->a = a;
}

#endif
