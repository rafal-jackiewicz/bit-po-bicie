/* Rozdział 43: tablice charakterystyk z interpolacją liniową. */
#ifndef TABLICA_H
#define TABLICA_H
#include <stdint.h>
#include "pamiec.h"
#include "skala.h"

/* Tablica o równych odstępach w x. Punkt i leży w x0 + i * 2^przes.
   Indeks i odległość od punktu to przesunięcie i maska (-> 16.2), bez dzielenia przez zmienną.
   Poza tablicą funkcja zwraca wartość skrajną. */
static inline int16_t interp_rowno(const W_FLASH int16_t *tab, uint8_t n, int16_t x0,
                                   uint8_t przes, int16_t x)
{
    uint16_t dx, reszta;
    uint8_t i;
    int16_t y0, y1;

    if (x <= x0) {
        return tab[0];
    }
    dx = (uint16_t)(x - x0);
    i = (uint8_t)(dx >> przes);                         /* numer odcinka */
    if (i >= (uint8_t)(n - 1U)) {
        return tab[n - 1U];
    }
    reszta = dx & (uint16_t)((1U << przes) - 1U);       /* położenie wewnątrz odcinka */
    y0 = tab[i];
    y1 = tab[i + 1U];
    return (int16_t)(y0 + dziel_zaokr((int32_t)(y1 - y0) * (int32_t)reszta, 1L << przes));
}

/* Tablica o dowolnych odstępach: dwie tablice, x rosnące. Odcinek trzeba wyszukać,
   a jego długość jest zmienna, więc dzielenie jest prawdziwym dzieleniem. */
static inline int16_t interp_punkty(const W_FLASH int16_t *xs, const W_FLASH int16_t *ys,
                                    uint8_t n, int16_t x)
{
    uint8_t i;

    if (x <= xs[0]) {
        return ys[0];
    }
    if (x >= xs[n - 1U]) {
        return ys[n - 1U];
    }
    i = 1;
    while (xs[i] < x) {                 /* wyszukiwanie liniowe: tablica ma kilkanaście punktów */
        i++;
    }
    return (int16_t)skaluj(x, xs[i - 1U], xs[i], ys[i - 1U], ys[i]);
}

#endif
