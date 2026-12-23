/* Rozdział 33: rachunek prędkości transmisji.
   Wszystkie generatory prędkości działają tak samo: B = f_clk / (k * n), gdzie k jest stałym
   podziałem zależnym od układu i trybu (np. 16 dla ATmega), a n liczbą podziałów ustawianą
   w rejestrze (często jako n - 1). */
#ifndef PREDKOSC_H
#define PREDKOSC_H
#include <stdint.h>

/* Dzielenie z zaokrągleniem do najbliższej (-> 6.6) */
#define DZIEL_ZAOKR(a, b)           (((a) + (b) / 2UL) / (b))

/* Liczba podziałów dla żądanej prędkości – makro dla stałych, liczone przez kompilator */
#define UART_PODZIAL(f_clk, k, b)   DZIEL_ZAOKR((f_clk), (uint32_t)(k) * (b))

/* Prędkość, która naprawdę wyjdzie przy n podziałach */
#define UART_PREDKOSC_RZECZ(f_clk, k, n)    DZIEL_ZAOKR((f_clk), (uint32_t)(k) * (n))

/* To samo jako funkcje, do rachunków w czasie pracy programu */
static inline uint32_t uart_podzial(uint32_t f_clk, uint16_t k, uint32_t b)
{
    return UART_PODZIAL(f_clk, k, b);
}

static inline uint32_t uart_predkosc(uint32_t f_clk, uint16_t k, uint32_t n)
{
    return UART_PREDKOSC_RZECZ(f_clk, k, n);
}

/* Błąd prędkości w setnych częściach procenta, ze znakiem: 100 * 100 * (rzecz - zadana) / zadana.
   Poprawny, gdy różnica prędkości nie przekracza 200 000 b/s (-> 8.8). */
static inline int16_t uart_blad_x100(uint32_t rzeczywista, uint32_t zadana)
{
    int32_t roznica = (int32_t)(rzeczywista - zadana) * 10000L;

    if (roznica >= 0) {
        return (int16_t)((roznica + (int32_t)(zadana / 2UL)) / (int32_t)zadana);
    }
    return (int16_t)(-((-roznica + (int32_t)(zadana / 2UL)) / (int32_t)zadana));
}

#endif
