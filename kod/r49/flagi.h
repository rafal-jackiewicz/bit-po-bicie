/* Rozdział 49.1: to samo oświetlenie schodów zapisane flagami, tak jak takie programy
   zwykle powstają: po jednej zmiennej na każde "czy". Trzy flagi dają osiem kombinacji,
   a sensowne są cztery. Program zawiera dwa błędy tego rodzaju; wyszukuje je rachunki.c. */
#ifndef FLAGI_H
#define FLAGI_H
#include <stdint.h>
#include "schody.h"

typedef struct {
    uint8_t swieci;         /* lampa zapalona na czas */
    uint8_t ostrzega;       /* trwa ostrzeżenie przed zgaszeniem */
    uint8_t stale;          /* światło włączone na stałe */
    uint8_t jasnosc;
    uint8_t czas;
} flagi_t;

static inline void flagi_init(flagi_t *f)
{
    f->swieci = 0;
    f->ostrzega = 0;
    f->stale = 0;
    f->jasnosc = 0;
    f->czas = 0;
}

static inline void flagi_zdarzenie(flagi_t *f, uint8_t zd)
{
    if (zd == ZD_KROTKIE) {
        if (f->stale) {
            f->stale = 0;
            f->swieci = 0;
            f->jasnosc = 0;
        } else {
            f->swieci = 1;              /* zapomniane: f->ostrzega = 0 */
            f->jasnosc = JASNO;
            f->czas = CZAS_SWIECENIA;
        }
    } else if (zd == ZD_DLUGIE) {
        f->stale = 1;                   /* zapomniane: f->swieci = 0 i f->ostrzega = 0 */
        f->jasnosc = JASNO;
        f->czas = 0;
    } else if (f->ostrzega) {           /* ZD_CZAS w czasie ostrzeżenia */
        f->ostrzega = 0;
        f->swieci = 0;
        f->jasnosc = 0;
        f->czas = 0;
    } else if (f->swieci) {             /* ZD_CZAS w czasie świecenia */
        f->ostrzega = 1;
        f->jasnosc = PRZYGASZONE;
        f->czas = CZAS_OSTRZEZENIA;
    }
}

#endif
