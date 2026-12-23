/* Rozdział 34.4: dobór dzielnika zegara SPI.
   Prędkość SPI jest ograniczeniem z góry, a nie wartością do trafienia, więc dzielnik
   zaokrąglamy W GÓRĘ: f_SCK = f_clk / dzielnik nie może przekroczyć f_max. */
#ifndef DZIELNIKI_H
#define DZIELNIKI_H
#include <stdint.h>

#define DZIEL_W_GORE(a, b)      (((a) + (b) - 1UL) / (b))

/* Najmniejszy dzielnik postaci 2^k, k = k_min..k_max, przy którym f_clk / 2^k <= f_max.
   Zwraca k; gdy nawet największy dzielnik nie wystarcza, zwraca 0. */
static uint8_t spi_wykladnik(uint32_t f_clk, uint32_t f_max, uint8_t k_min, uint8_t k_max)
{
    uint8_t k;

    for (k = k_min; k <= k_max; k++) {
        if ((f_clk >> k) <= f_max) {
            return k;
        }
    }
    return 0;
}

/* Najmniejszy dzielnik będący wielokrotnością 'krok' (np. 4 w PIC18 z rejestrem SSPxADD) */
static uint32_t spi_dzielnik_krok(uint32_t f_clk, uint32_t f_max, uint8_t krok)
{
    uint32_t n = DZIEL_W_GORE(f_clk, (uint32_t)krok * f_max);

    if (n == 0) {
        n = 1;
    }
    return n * krok;
}

/* Czas przesłania bloku w mikrosekundach: 8 taktów zegara na bajt, bez przerw */
static uint32_t spi_czas_us(uint32_t bajty, uint32_t f_sck)
{
    return (bajty * 8000UL + f_sck / 2000UL) / (f_sck / 1000UL);
}

#endif
