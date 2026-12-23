/* Rozdział 32: przeliczanie wypełnienia na nastawę rejestru porównania.
   Funkcje nie dotykają rejestrów i nie dzielą: dzielenie przez stałą jest zastąpione
   mnożeniem i przesunięciem (-> 7.7). 'okres' to liczba zliczeń na okres PWM. */
#ifndef WYPELNIENIE_H
#define WYPELNIENIE_H
#include <stdint.h>

#define Q15_JEDEN   0x8000U             /* 1,0 w formacie Q1.15: wypełnienie 100% */

/* Wypełnienie w formacie Q1.15 (0 .. 0x8000) -> nastawa: okres * q / 2^15, z zaokrągleniem */
static inline uint16_t pwm_z_q15(uint16_t q, uint16_t okres)
{
    return (uint16_t)(((uint32_t)q * okres + 0x4000UL) >> 15);
}

/* Procenty (0 .. 100) -> nastawa, bez dzielenia. Najpierw procent / 100 jako ułamek Q1.16:
   stała 21 474 837 to 2^31 / 100, więc iloczyn przesunięty o 15 bitów daje procent * 2^16 / 100.
   Potem jak wyżej. Wynik różni się od dokładnego o mniej niż jedno zliczenie. */
static inline uint16_t pwm_z_procentow(uint8_t procent, uint16_t okres)
{
    uint32_t q16 = ((uint32_t)procent * 21474837UL + 0x4000UL) >> 15;   /* 100% -> 65 536 */

    return (uint16_t)((q16 * okres + 0x8000UL) >> 16);
}

/* Jasność odczuwana (0 .. 255) -> nastawa 16-bitowa (0 .. 65 025): kwadrat.
   Oko reaguje na jasność nieliniowo; kwadrat przybliża tę zależność. */
static inline uint16_t jasnosc_na_wypelnienie(uint8_t jasnosc)
{
    return (uint16_t)((uint16_t)jasnosc * jasnosc);
}

/* Kąt serwomechanizmu (0 .. 180 stopni) -> szerokość impulsu w mikrosekundach (1000 .. 2000).
   1000 / 180 = 5,5556; stała to 5,5556 * 2^16. */
static inline uint16_t serwo_impuls_us(uint8_t kat)
{
    return (uint16_t)(1000U + (uint16_t)(((uint32_t)kat * 364089UL) >> 16));
}

/* Napięcie średnie w miliwoltach: U * nastawa / okres. Jedyna funkcja z dzieleniem:
   okres nie jest tu stałą. Wołać w pętli głównej, nie w przerwaniu. */
static inline uint16_t srednia_mv(uint16_t nastawa, uint16_t okres, uint16_t u_mv)
{
    return (uint16_t)(((uint32_t)u_mv * nastawa + okres / 2U) / okres);
}

#endif
