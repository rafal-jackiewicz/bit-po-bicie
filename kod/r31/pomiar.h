/* Rozdział 31: rachunki na przechwyconych stanach licznika.
   Funkcje nie dotykają rejestrów: dostają liczby i zwracają liczby, więc można je sprawdzić
   na komputerze PC i na zapisanych danych. Wyniki ułamkowe są w stałym przecinku (-> rozdział 8). */
#ifndef POMIAR_H
#define POMIAR_H
#include <stdint.h>

/* Odstęp między dwoma przechwyceniami licznika 16-bitowego: różnica modulo 2^16 (-> 16.5).
   Poprawna, gdy prawdziwy odstęp jest krótszy niż 65 536 zliczeń. */
static inline uint16_t odstep16(uint16_t nowy, uint16_t stary)
{
    return (uint16_t)(nowy - stary);
}

/* Częstotliwość w dziesiątych częściach herca: f = k * f_licznika / zliczenia,
   gdzie 'zliczenia' to czas trwania k okresów. Mnożymy przed dzieleniem i zaokrąglamy
   do najbliższej (-> 6.6). Iloczyn mieści się w 32 bitach dla k * f_licznika < 429 MHz. */
static inline uint32_t czestotliwosc_x10(uint32_t f_licznika, uint32_t zliczenia, uint8_t k)
{
    if (zliczenia == 0) {
        return 0;
    }
    return (f_licznika * 10UL * k + zliczenia / 2UL) / zliczenia;
}

/* Wypełnienie w promilach: 1000 * t_wysoki / okres, z zaokrągleniem */
static inline uint16_t wypelnienie_promile(uint16_t t_wysoki, uint16_t okres)
{
    if (okres == 0) {
        return 0;
    }
    return (uint16_t)(((uint32_t)t_wysoki * 1000UL + okres / 2U) / okres);
}

/* Zliczenia na mikrosekundy. Dzielimy w dwóch krokach po tysiąc (-> 8.8); wynik jest dokładny,
   gdy f_licznika jest wielokrotnością 1 kHz, a 'zliczenia' nie przekraczają 4 294 967. */
static inline uint32_t na_mikrosekundy(uint32_t zliczenia, uint32_t f_licznika)
{
    return (zliczenia * 1000UL) / (f_licznika / 1000UL);
}

/* Znacznik 32-bitowy: licznik przepełnień jako starsze słowo, przechwycony stan jako młodsze.
   'czeka' = 1 oznacza, że flaga przepełnienia jest ustawiona, ale przepełnienie nie zostało
   jeszcze doliczone. Jeśli przechwycony stan jest mały, zbocze przyszło już po tym
   przepełnieniu i trzeba je doliczyć; jeśli duży – zbocze było przed nim. */
static inline uint32_t znacznik32(uint16_t przepelnienia, uint16_t przechwyt, uint8_t czeka)
{
    if (czeka && przechwyt < 0x8000U) {
        przepelnienia++;
    }
    return ((uint32_t)przepelnienia << 16) | przechwyt;
}

#endif
