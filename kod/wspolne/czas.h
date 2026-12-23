/* Znaczniki czasu, timery programowe i numery sekwencyjne (rozdziały 16.5–16.8, Dodatek D).
   Wszystkie funkcje liczą różnicę modulo 2^n i dlatego działają także wtedy, gdy licznik
   przewinie się między dwoma odczytami. */
#ifndef CZAS_H
#define CZAS_H
#include <stdint.h>

/* Ile tyknięć minęło od chwili "poprzednio". Poprawne dla odstępów do 65 535 tyknięć. */
static inline uint16_t uplynelo16(uint16_t teraz, uint16_t poprzednio)
{
    return (uint16_t)(teraz - poprzednio);
}

/* Czy termin już minął. Poprawne, gdy termin leży nie dalej niż 32 767 tyknięć od "teraz". */
static inline uint8_t termin_minal16(uint16_t teraz, uint16_t termin)
{
    return (uint8_t)((uint16_t)(teraz - termin) < 0x8000U);
}

/* --- timer programowy (rozdział 16.7) -------------------------------------------------------- */

typedef struct {
    uint16_t start;                 /* znacznik czasu początku bieżącego okresu */
    uint16_t okres;                 /* długość okresu w tyknięciach, 1..65 535 */
} timer_prog_t;

static inline void timer_ustaw(timer_prog_t *t, uint16_t teraz, uint16_t okres)
{
    t->start = teraz;
    t->okres = okres;
}

/* Timer okresowy: zwraca 1 raz na okres. Początek przesuwa o okres, a nie na "teraz",
   więc spóźnione sprawdzenie nie opóźnia następnych okresów. */
static inline uint8_t timer_minal(timer_prog_t *t, uint16_t teraz)
{
    if ((uint16_t)(teraz - t->start) < t->okres) {
        return 0;
    }
    t->start = (uint16_t)(t->start + t->okres);
    return 1;
}

/* --- numery sekwencyjne (rozdział 16.8) ------------------------------------------------------ */

/* Czy numer a jest nowszy niż b: a wyprzedza b o 1..127 (dla 16 bitów o 1..32 767). */
static inline uint8_t nowszy8(uint8_t a, uint8_t b)
{
    uint8_t d = (uint8_t)(a - b);
    return (uint8_t)(d != 0 && d < 0x80U);
}

static inline uint8_t nowszy16(uint16_t a, uint16_t b)
{
    uint16_t d = (uint16_t)(a - b);
    return (uint8_t)(d != 0 && d < 0x8000U);
}

#endif
