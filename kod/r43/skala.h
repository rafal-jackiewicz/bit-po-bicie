/* Rozdział 43: skalowanie liniowe w liczbach całkowitych. */
#ifndef SKALA_H
#define SKALA_H
#include <stdint.h>

/* Dzielenie z zaokrągleniem do najbliższej liczby całkowitej, poprawne także dla liczb ujemnych.
   Dzielnik musi być dodatni. Samo "/" w C obcina w stronę zera (-> 6.6). */
static inline int32_t dziel_zaokr(int32_t a, int32_t b)
{
    if (a >= 0) {
        return (a + b / 2) / b;
    }
    return -((-a + b / 2) / b);
}

/* Ograniczenie do przedziału [min, max]. */
static inline int32_t ogranicz(int32_t x, int32_t min, int32_t max)
{
    if (x < min) {
        return min;
    }
    if (x > max) {
        return max;
    }
    return x;
}

/* Prosta przez dwa punkty (x0, y0) i (x1, y1), policzona wprost ze wzoru:
       y = y0 + (x - x0) * (y1 - y0) / (x1 - x0)
   Najpierw mnożenie, potem dzielenie. Iloczyn (x - x0) * (y1 - y0) musi mieścić się w 31 bitach. */
static inline int32_t skaluj(int32_t x, int32_t x0, int32_t x1, int32_t y0, int32_t y1)
{
    return y0 + dziel_zaokr((x - x0) * (y1 - y0), x1 - x0);
}

/* Ta sama prosta w postaci y = (a * x) / 2^q + b: dzielenie wykonane raz, przy kalibracji.
   Współczynnik a jest liczbą stałoprzecinkową z q bitami ułamkowymi (-> 8.2). */
typedef struct {
    int32_t a;                          /* nachylenie pomnożone przez 2^q */
    int32_t b;                          /* przesunięcie pomnożone przez 2^q */
    uint8_t q;
} skala_t;

/* Wyznacz współczynniki z dwóch punktów kalibracji. x_max to największa wartość x, jaka się
   pojawi: funkcja dobiera największe q, przy którym a * x_max + b nie przepełni 31 bitów.
   Zwraca 0, gdy punkty mają ten sam x. */
static inline uint8_t skala_z_punktow(skala_t *s, int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                                      int32_t x_max)
{
    int32_t dy = y1 - y0, dx = x1 - x0, a;
    uint8_t q = 16;

    if (dx == 0) {
        return 0;
    }
    if (dx < 0) {                       /* dzielnik ma być dodatni */
        dx = -dx;
        dy = -dy;
    }
    while (q > 0 && (dy < 0 ? -dy : dy) > (0x7FFFFFFFL >> q)) {
        q--;                            /* dy * 2^q musi mieścić się w 31 bitach */
    }
    a = dziel_zaokr(dy * (1L << q), dx);
    while (q > 0 && (a < 0 ? -a : a) > 0x3FFFFFFFL / x_max) {
        q--;                            /* |a * x_max| < 2^30: zostaje zapas na b */
        a = dziel_zaokr(dy * (1L << q), dx);
    }
    s->a = a;
    s->b = y0 * (1L << q) - a * x0;     /* prosta przechodzi dokładnie przez (x0, y0) */
    s->q = q;
    return 1;
}

static inline int32_t skala_licz(const skala_t *s, int32_t x)
{
    return dziel_zaokr(s->a * x + s->b, 1L << s->q);
}

#endif
