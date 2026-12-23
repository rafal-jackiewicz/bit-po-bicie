/* Rozdział 30.3: dobór pary (preskaler, liczba zliczeń) w czasie pracy programu.
   Funkcje nie dotykają rejestrów, więc można je sprawdzić także na komputerze PC. */
#ifndef DOBOR_H
#define DOBOR_H
#include <stdint.h>
#include "pamiec.h"
#include "nastawy.h"

typedef struct {
    uint16_t p;                 /* podział preskalera */
    uint32_t n;                 /* liczba zliczeń na okres, 1..n_max */
} nastawa_t;

/* Preskaler z listy: bierze najmniejszy podział, przy którym N mieści się w liczniku.
   Lista musi być uporządkowana rosnąco. Zwraca 1, gdy znalazła nastawę. */
static uint8_t dobierz_z_listy(uint32_t f_clk, uint32_t f, const W_FLASH uint16_t *lista,
                               uint8_t ile, uint32_t n_max, nastawa_t *wynik)
{
    uint8_t i;

    for (i = 0; i < ile; i++) {
        uint32_t n = TIMER_N(f_clk, lista[i], f);
        if (n == 0) {
            return 0;                       /* okres krótszy niż jeden takt po preskalerze */
        }
        if (n <= n_max) {
            wynik->p = lista[i];
            wynik->n = n;
            return 1;
        }
    }
    return 0;                               /* okres za długi nawet dla największego podziału */
}

/* Preskaler dowolny od 1 do 65 536 (STM32): zaczyna od najmniejszego możliwego podziału
   i przez najwyżej 'proby' kolejnych szuka takiego, który dzieli liczbę taktów bez reszty. */
static uint8_t dobierz_dowolny(uint32_t f_clk, uint32_t f, uint32_t n_max, uint8_t proby,
                               nastawa_t *wynik)
{
    uint32_t k = DZIEL_ZAOKR(f_clk, f);     /* liczba taktów zegara na jeden okres */
    uint32_t p_min = (k + n_max - 1UL) / n_max;     /* dzielenie z zaokrągleniem w górę */
    uint32_t p;

    if (k == 0 || p_min > 65536UL) {
        return 0;
    }
    wynik->p = (uint16_t)p_min;             /* na wypadek, gdyby dzielnika nie było */
    wynik->n = DZIEL_ZAOKR(k, p_min);
    for (p = p_min; p < p_min + proby && p <= 65535UL; p++) {
        if (k % p == 0) {
            wynik->p = (uint16_t)p;
            wynik->n = k / p;
            break;
        }
    }
    return 1;
}

/* Błąd okresu w milionowych częściach (ppm): dodatni, gdy okres wychodzi za długi.
   Dzielimy w dwóch krokach po tysiąc, żeby iloczyn zmieścił się w 32 bitach (-> 8.8). */
static int32_t blad_ppm(uint32_t f_clk, uint32_t f, const nastawa_t *w)
{
    int32_t roznica = (int32_t)((uint32_t)w->p * w->n * f - f_clk);

    return (roznica * 1000L) / (int32_t)(f_clk / 1000UL);
}

#endif
