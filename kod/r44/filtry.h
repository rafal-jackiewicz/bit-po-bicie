/* Rozdział 44: filtry cyfrowe w arytmetyce całkowitej.
   Wszystkie funkcje są zwykłym C; pamięć filtru trzyma program w strukturze.
   Przesunięcie w prawo liczby ujemnej jest tu arytmetyczne (kopiuje bit znaku): tak działają
   wszystkie cztery kompilatory książki (-> 12.11). */
#ifndef FILTRY_H
#define FILTRY_H
#include <stdint.h>
#include "pamiec.h"

/* ---- 44.2. Średnia z 2^n próbek: suma, dodanie połowy, przesunięcie ---- */
static inline uint16_t srednia_2n(const uint16_t *x, uint8_t n_log2)
{
    uint32_t suma = 0;
    uint16_t i, n = (uint16_t)(1U << n_log2);

    for (i = 0; i < n; i++) {
        suma += x[i];
    }
    return (uint16_t)((suma + (n >> 1)) >> n_log2);     /* zaokrąglenie do najbliższej (-> 6.6) */
}

/* ---- 44.3. Średnia krocząca z 8 ostatnich próbek ---- */
#define KROCZACA_LOG2   3U
#define KROCZACA_N      (1U << KROCZACA_LOG2)

typedef struct {
    uint16_t probki[KROCZACA_N];        /* bufor kołowy (-> 16.3) */
    uint32_t suma;                      /* suma zawartości bufora */
    uint8_t i;                          /* miejsce najstarszej próbki */
} kroczaca_t;

static inline void kroczaca_init(kroczaca_t *f, uint16_t x0)
{
    uint8_t i;

    for (i = 0; i < KROCZACA_N; i++) {
        f->probki[i] = x0;
    }
    f->suma = (uint32_t)x0 * KROCZACA_N;
    f->i = 0;
}

static inline uint16_t kroczaca_krok(kroczaca_t *f, uint16_t x)
{
    f->suma += x;                       /* nowa próbka wchodzi do sumy ... */
    f->suma -= f->probki[f->i];         /* ... najstarsza z niej wychodzi */
    f->probki[f->i] = x;
    f->i = (uint8_t)((f->i + 1U) & (KROCZACA_N - 1U));
    return (uint16_t)((f->suma + KROCZACA_N / 2U) >> KROCZACA_LOG2);
}

/* ---- 44.4. Filtr wykładniczy, wersja najprostsza: y += (x - y) >> k ---- */
static inline int16_t wykl_prosty(int16_t y, int16_t x, uint8_t k)
{
    return (int16_t)(y + (((int16_t)(x - y)) >> k));
}

/* ---- 44.5. Filtr wykładniczy ze stanem w stałym przecinku: stan = y * 2^k ---- */
typedef struct {
    int32_t stan;                       /* wyjście z k bitami ułamkowymi */
    uint8_t k;
} wykl_t;

static inline void wykl_init(wykl_t *f, uint8_t k, int16_t x0)
{
    f->k = k;
    f->stan = (int32_t)x0 << k;
}

static inline int16_t wykl_krok(wykl_t *f, int16_t x)
{
    f->stan += (int32_t)x - (f->stan >> f->k);  /* stan += x - y */
    return (int16_t)(f->stan >> f->k);          /* część całkowita stanu */
}

/* ---- 44.6. Filtr FIR: współczynniki Q15, linia opóźniająca w buforze kołowym ---- */
#define FIR_MAX     8U

typedef struct {
    int16_t linia[FIR_MAX];             /* ostatnie próbki */
    uint8_t i;                          /* miejsce na następną próbkę */
} fir_t;

static inline void fir_init(fir_t *f, int16_t x0)
{
    uint8_t i;

    for (i = 0; i < FIR_MAX; i++) {
        f->linia[i] = x0;
    }
    f->i = 0;
}

/* wsp: n współczynników Q15 (n <= FIR_MAX), których suma modułów nie przekracza 2^15 */
static inline int16_t fir_krok(fir_t *f, const W_FLASH int16_t *wsp, uint8_t n, int16_t x)
{
    int32_t akum = 0;
    uint8_t j, m = f->i;

    f->linia[m] = x;
    for (j = 0; j < n; j++) {
        akum += (int32_t)wsp[j] * f->linia[m];  /* Q15 * Q0 = Q15, iloczyn 32-bitowy (-> 8.5) */
        m = (m == 0U) ? (uint8_t)(n - 1U) : (uint8_t)(m - 1U);  /* krok wstecz po buforze */
    }
    f->i = (uint8_t)((f->i + 1U == n) ? 0U : f->i + 1U);
    return (int16_t)((akum + (1L << 14)) >> 15);                /* z Q15 do Q0, z zaokrągleniem */
}

/* ---- 44.7. Mediana z trzech i z pięciu próbek ---- */
static inline int16_t mediana3(int16_t a, int16_t b, int16_t c)
{
    if (a > b) {                        /* po zamianie a <= b */
        int16_t t = a;
        a = b;
        b = t;
    }
    if (b > c) {                        /* największa to b: mediana jest większą z a i c */
        b = (a > c) ? a : c;
    }
    return b;
}

static inline int16_t mediana5(const int16_t *x)
{
    int16_t t[5];
    uint8_t i, j;

    for (i = 0; i < 5U; i++) {          /* sortowanie przez wstawianie do tablicy pomocniczej */
        int16_t v = x[i];

        j = i;
        while (j > 0U && t[j - 1U] > v) {
            t[j] = t[j - 1U];
            j--;
        }
        t[j] = v;
    }
    return t[2];                        /* środkowy element */
}

/* ---- 44.8. Histereza: dwa progi i jeden bit pamięci ---- */
typedef struct {
    int16_t prog_wl;                    /* powyżej: włącz */
    int16_t prog_wyl;                   /* poniżej: wyłącz; prog_wyl < prog_wl */
    uint8_t stan;
} histereza_t;

static inline uint8_t histereza_krok(histereza_t *h, int16_t x)
{
    if (h->stan) {
        if (x < h->prog_wyl) {
            h->stan = 0;
        }
    } else if (x > h->prog_wl) {
        h->stan = 1;
    }
    return h->stan;                     /* między progami stan się nie zmienia */
}

/* ---- 44.9. Różnica (pochodna) i suma (całka) ---- */
static inline int16_t roznica(int16_t x, int16_t x_poprz)
{
    return (int16_t)(x - x_poprz);      /* przyrost na jedną próbkę */
}

typedef struct {
    int32_t suma;                       /* podwojona całka: w połówkach „jednostka * próbka” */
    int32_t granica;                    /* ograniczenie sumy (nasycenie -> 4.11) */
    int16_t poprz;
} calka_t;

static inline void calka_init(calka_t *c, int16_t x0, int32_t granica)
{
    c->suma = 0;
    c->granica = granica;
    c->poprz = x0;
}

/* Metoda trapezów: pole między dwiema próbkami to (x + x_poprz) / 2.
   Dzielenie przez 2 odkładamy na koniec. */
static inline int32_t calka_krok(calka_t *c, int16_t x)
{
    c->suma += (int32_t)x + c->poprz;
    c->poprz = x;
    if (c->suma > c->granica) {
        c->suma = c->granica;
    } else if (c->suma < -c->granica) {
        c->suma = -c->granica;
    }
    return c->suma / 2;
}

#endif
