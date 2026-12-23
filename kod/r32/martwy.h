/* Rozdział 32.5: kod pola DTG (rejestr BDTR timera TIM1 w STM32, rejestr PWMA_DTR w STC8H)
   dla czasu martwego podanego w taktach zegara timera. Pole ma 8 bitów i cztery zakresy
   o coraz grubszym kroku; funkcja wybiera pierwszy, w którym czas się mieści, i zaokrągla
   w górę, bo za krótki czas martwy jest groźniejszy niż za długi. */
#ifndef MARTWY_H
#define MARTWY_H
#include <stdint.h>

static inline uint8_t dtg_z_taktow(uint16_t takty)
{
    if (takty <= 127U) {                                    /* 0xxxxxxx: krok 1 */
        return (uint8_t)takty;
    }
    if (takty <= 254U) {                                    /* 10xxxxxx: (64 + x) * 2 */
        return (uint8_t)(0x80U | (((takty + 1U) >> 1) - 64U));
    }
    if (takty <= 504U) {                                    /* 110xxxxx: (32 + x) * 8 */
        return (uint8_t)(0xC0U | (((takty + 7U) >> 3) - 32U));
    }
    if (takty <= 1008U) {                                   /* 111xxxxx: (32 + x) * 16 */
        return (uint8_t)(0xE0U | (((takty + 15U) >> 4) - 32U));
    }
    return 0xFF;                                            /* więcej się nie da */
}

/* Działanie odwrotne: ile taktów daje kod DTG */
static inline uint16_t takty_z_dtg(uint8_t dtg)
{
    if ((dtg & 0x80U) == 0) {
        return dtg;
    }
    if ((dtg & 0x40U) == 0) {
        return (uint16_t)((64U + (dtg & 0x3FU)) * 2U);
    }
    if ((dtg & 0x20U) == 0) {
        return (uint16_t)((32U + (dtg & 0x1FU)) * 8U);
    }
    return (uint16_t)((32U + (dtg & 0x1FU)) * 16U);
}

#endif
