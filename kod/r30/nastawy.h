/* Rozdział 30: nastawy timera ze wzoru  T = P * N / f_clk.
   P – podział preskalera, N – liczba zliczeń licznika na jeden okres, f_clk – zegar timera.
   Makra liczą nastawy w czasie kompilacji. To samo w czasie pracy programu robi dobor.h. */
#ifndef NASTAWY_H
#define NASTAWY_H
#include <stdint.h>

/* Dzielenie z zaokrągleniem do najbliższej liczby całkowitej (-> 6.6) */
#define DZIEL_ZAOKR(a, b)       (((a) + (b) / 2UL) / (b))

/* Liczba zliczeń N dla częstotliwości przerwań f przy preskalerze p */
#define TIMER_N(f_clk, p, f)    DZIEL_ZAOKR((uint32_t)(f_clk), (uint32_t)(p) * (uint32_t)(f))

/* Czy para (p, n) daje częstotliwość f dokładnie, bez błędu zaokrąglenia */
#define TIMER_DOKLADNY(f_clk, p, n, f) \
    ((uint32_t)(p) * (uint32_t)(n) * (uint32_t)(f) == (uint32_t)(f_clk))

#endif
