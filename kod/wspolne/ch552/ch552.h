/* Rejestry CH552 używane w książce (uzupełnienie <8051.h> z SDCC). */
#ifndef CH552_H
#define CH552_H
#include <8051.h>

/* Tryb pinów portu n: para bitów (Pn_MOD_OC, Pn_DIR_PU)
   00 wejście o wysokiej impedancji, 01 wyjście przeciwsobne,
   10 otwarty dren, 11 quasi-dwukierunkowy (stan po resecie) */
__sfr __at (0x92) P1_MOD_OC;  __sfr __at (0x93) P1_DIR_PU;
__sfr __at (0x96) P3_MOD_OC;  __sfr __at (0x97) P3_DIR_PU;

/* Zegar (rozdział 26): CLOCK_CFG wolno zapisać tylko w trybie bezpiecznym,
   który otwierają dwa kolejne zapisy do SAFE_MOD: 0x55 i 0xAA */
__sfr __at (0xA1) SAFE_MOD;
__sfr __at (0xB9) CLOCK_CFG;  /* bit 7: generator wewnętrzny, bit 6: kwarc, bity 2..0: dzielnik */

/* Watchdog i uśpienie (rozdział 38). GLOBAL_CFG i WAKE_CTRL: zapis tylko w trybie bezpiecznym */
__sfr __at (0xB1) GLOBAL_CFG;
#define bWDOG_EN        0x01    /* przepełnienie licznika watchdoga resetuje układ */
#define bDATA_WE        0x04    /* GLOBAL_CFG: zezwolenie na zapis pamięci DataFlash */
/* DataFlash (rozdział 39): 128 bajtów pod parzystymi adresami 0xC000..0xC0FE */
__sfr __at (0x84) ROM_ADDR_L;
__sfr __at (0x85) ROM_ADDR_H;
__sfr __at (0x8E) ROM_DATA_L;
__sfr __at (0x86) ROM_CTRL;     /* zapis: 0x9A – programuj bajt, 0x8E – czytaj bajt */
#define ROM_STATUS      ROM_CTRL    /* odczyt tego samego adresu: stan ostatniej operacji */
#define bROM_ADDR_OK    0x40
#define bROM_CMD_ERR    0x02
__sfr __at (0xFF) WDOG_COUNT;   /* licznik watchdoga: liczy w górę, takt f_sys / 65536 */
__sfr __at (0xA9) WAKE_CTRL;
#define bWAK_RXD0_LO    0x01    /* wybudzenie stanem niskim na wejściu RXD0 */

/* Timer 2 (rozdział 30.7): 16 bitów z przeładowaniem z rejestru RCAP2 */
__sfr __at (0xC8) T2CON;
__sbit __at (0xCF) TF2;         /* flaga przepełnienia; kasuje ją program */
__sbit __at (0xCE) EXF2;        /* flaga zbocza na pinie T2EX (P1.1); kasuje ją program */
__sbit __at (0xCB) EXEN2;       /* zezwolenie na reakcję na pin T2EX */
__sbit __at (0xC8) CP_RL2;      /* 1 – zbocze na T2EX przechwytuje licznik do RCAP2 */
__sbit __at (0xCA) TR2;         /* start Timera 2 */
__sfr __at (0xC9) T2MOD;        /* wybór taktowania timerów */
#define bTMR_CLK        0x80    /* szybkie taktowanie: 1 – Fsys, 0 – Fsys / 4 */
#define bT2_CLK         0x40    /* Timer 2: 1 – taktowanie szybkie, 0 – Fsys / 12 */
#define bT1_CLK         0x20    /* to samo dla Timera 1 */
#define bT0_CLK         0x10    /* to samo dla Timera 0 */
#define bT2_CAP_M1      0x08    /* zbocze przechwytywania: x0 – opadające, 01 – oba, 11 – narastające */
#define bT2_CAP_M0      0x04
__sfr __at (0xCA) RCAP2L;       /* wartość przeładowania */
__sfr __at (0xCB) RCAP2H;
__sfr __at (0xCC) TL2;
__sfr __at (0xCD) TH2;
__sbit __at (0xAD) ET2;         /* IE.5: zezwolenie na przerwanie Timera 2 */

/* Dwa 8-bitowe kanały PWM (rozdział 32.7): wypełnienie = PWM_DATAx / 256 */
__sfr __at (0x9B) PWM_DATA2;    /* wypełnienie kanału 2 (pin P3.4) */
__sfr __at (0x9C) PWM_DATA1;    /* wypełnienie kanału 1 (pin P1.5) */
__sfr __at (0x9D) PWM_CTRL;
__sfr __at (0x9E) PWM_CK_SE;    /* dzielnik zegara PWM */
#define bPWM2_OUT_EN    0x08    /* podłącz kanał 2 do pinu */
#define bPWM1_OUT_EN    0x04    /* podłącz kanał 1 do pinu */
#define bPWM_CLR_ALL    0x02    /* 1 po resecie: liczniki PWM wyzerowane i zatrzymane */

/* SPI0 (rozdział 34.6): piny P1.4 SCS, P1.5 MOSI, P1.6 MISO, P1.7 SCK */
__sfr __at (0xF8) SPI0_STAT;    /* bit 3: S0_FREE – nic się nie przesuwa */
__sfr __at (0xF9) SPI0_DATA;    /* zapis rozpoczyna przesłanie bajtu */
__sfr __at (0xFA) SPI0_CTRL;
__sfr __at (0xFB) SPI0_CK_SE;   /* dzielnik zegara: f_SCK = Fsys / SPI0_CK_SE */
__sfr __at (0xFC) SPI0_SETUP;   /* bit 7: tryb podrzędny; bit 3 (bS0_BIT_ORDER): 1 – LSB pierwszy */
__sbit __at (0xFB) S0_FREE;
#define bS0_MISO_OE     0x80    /* wyjście MISO (tylko układ podrzędny) */
#define bS0_MOSI_OE     0x40    /* wyjście MOSI */
#define bS0_SCK_OE      0x20    /* wyjście SCK */
#define bS0_MST_CLK     0x08    /* 0 – tryb 0, 1 – tryb 3 */
#define bS0_CLR_ALL     0x02    /* 1 po resecie: flagi i FIFO wyzerowane */
#define bS0_BIT_ORDER   0x08    /* w SPI0_SETUP */

/* ADC (rozdział 36.9): 8 bitów, 4 kanały – AIN0 P1.1, AIN1 P1.4, AIN2 P1.5, AIN3 P3.2 */
__sfr __at (0x80) ADC_CTRL;     /* bit 5: ADC_IF; bit 4: ADC_START; bity 1..0: kanał */
__sfr __at (0x9A) ADC_CFG;      /* bit 3: ADC_EN; bit 0: ADC_CLK (1 – szybki zegar, 96 taktów na pomiar) */
__sfr __at (0x9F) ADC_DATA;     /* wynik */
__sbit __at (0x84) ADC_START;
#define bADC_EN         0x08
#define bADC_CLK        0x01

/* Komparator (rozdział 37.7) dzieli rejestry z ADC: ADC_CTRL bit 7 CMPO (wynik), bit 6 CMP_IF,
   bit 3 CMP_CHAN (wejście odwracające: 0 – AIN1, 1 – AIN3); ADC_CFG bit 2 CMP_EN */
#define bCMPO           0x80
#define bCMP_IF         0x40
#define bCMP_CHAN       0x08
#define bCMP_EN         0x04

#endif
