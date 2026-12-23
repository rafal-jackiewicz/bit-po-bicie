/* Rozdział 23: fuse bity ATmega328P jako słowo konfiguracyjne (tabele 28-6, 28-8 i 28-9 noty).
   Bit zaprogramowany ma wartość 0, niezaprogramowany 1. */
#ifndef FUSE_H
#define FUSE_H
#include <stdint.h>

/* bajt młodszy (low) */
#define FUSE_CKSEL_Pos      0U
#define FUSE_CKSEL_Msk      (0x0FU << FUSE_CKSEL_Pos)   /* źródło zegara */
#define FUSE_SUT_Pos        4U
#define FUSE_SUT_Msk        (0x03U << FUSE_SUT_Pos)     /* czas startu */
#define FUSE_CKOUT_Msk      0x40U                       /* 0: zegar wyprowadzony na pin PB0 */
#define FUSE_CKDIV8_Msk     0x80U                       /* 0: zegar podzielony przez 8 */

/* bajt starszy (high) */
#define FUSE_BOOTRST_Msk    0x01U                       /* 0: start od bootloadera */
#define FUSE_BOOTSZ_Pos     1U
#define FUSE_BOOTSZ_Msk     (0x03U << FUSE_BOOTSZ_Pos)  /* rozmiar sekcji bootloadera */
#define FUSE_EESAVE_Msk     0x08U                       /* 0: kasowanie układu zachowuje EEPROM */
#define FUSE_WDTON_Msk      0x10U                       /* 0: watchdog zawsze włączony */
#define FUSE_SPIEN_Msk      0x20U                       /* 0: programowanie przez SPI dozwolone */
#define FUSE_DWEN_Msk       0x40U                       /* 0: debugWIRE włączony */
#define FUSE_RSTDISBL_Msk   0x80U                       /* 0: pin RESET staje się zwykłym pinem */

/* bajt rozszerzony (extended) */
#define FUSE_BODLEVEL_Msk   0x07U                       /* próg detektora spadku napięcia */

/* Rozmiar sekcji bootloadera w bajtach: pole 11 -> 512, 10 -> 1024, 01 -> 2048, 00 -> 4096 */
static inline uint16_t fuse_bootloader_B(uint8_t hfuse)
{
    uint8_t bootsz = (uint8_t)((hfuse & FUSE_BOOTSZ_Msk) >> FUSE_BOOTSZ_Pos);
    return (uint16_t)(4096U >> bootsz);
}

/* Podział zegara wynikający z bitu CKDIV8: 8 albo 1 */
static inline uint8_t fuse_podzial_zegara(uint8_t lfuse)
{
    return (lfuse & FUSE_CKDIV8_Msk) ? 1U : 8U;
}

/* 1, jeśli po resecie startuje bootloader */
static inline uint8_t fuse_start_od_bootloadera(uint8_t hfuse)
{
    return (hfuse & FUSE_BOOTRST_Msk) ? 0U : 1U;
}

/* 1, jeśli ustawienie odcina zwykłe programowanie przez SPI (RSTDISBL lub DWEN zaprogramowany,
   albo SPIEN niezaprogramowany) */
static inline uint8_t fuse_blokuje_isp(uint8_t hfuse)
{
    return ((hfuse & FUSE_RSTDISBL_Msk) == 0U || (hfuse & FUSE_DWEN_Msk) == 0U
            || (hfuse & FUSE_SPIEN_Msk) != 0U) ? 1U : 0U;
}

#endif
