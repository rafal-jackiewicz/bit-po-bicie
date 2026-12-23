/* Rejestry STC8H8K64U używane w książce (uzupełnienie <8051.h> z SDCC). */
#ifndef STC8H_H
#define STC8H_H
#include <8051.h>

__sfr __at (0x8E) AUXR;   /* ustawienia pomocnicze: taktowanie timerów */
__sfr __at (0xD6) T2H;    /* Timer 2: 16 bitów z automatycznym przeładowaniem (rozdział 30.7) */
__sfr __at (0xD7) T2L;
__sfr __at (0xD1) T4T3M;  /* Timer 3 i 4: bit 3 T3R (start), bit 2 T3_C/T (1 – licz impulsy z pinu T3), bit 1 T3x12 */
__sfr __at (0xD4) T3H;    /* Timer 3: 16 bitów z automatycznym przeładowaniem (rozdział 51.5) */
__sfr __at (0xD5) T3L;
__sfr __at (0xAF) IE2;    /* maski dodatkowych źródeł przerwań */
#define ET2             0x04    /* IE2: zezwolenie na przerwanie Timera 2 */
__sfr __at (0xEF) AUXINTIF;     /* flagi dodatkowych źródeł przerwań */
#define T2IF            0x01    /* AUXINTIF: przepełnienie Timera 2 */
__sfr __at (0x8F) INTCLKO;      /* bit 0: T0CLKO – wyjście zegarowe Timera 0 na P3.5 (rozdział 31.2) */
__sfr __at (0xC1) WDT_CONTR;  /* watchdog; bit 7: WDT_FLAG – reset wywołał watchdog */
/* Uśpienie (rozdział 38): PCON bit 1 (PD) zatrzymuje zegar, bit 0 (IDL) zatrzymuje sam procesor.
   Licznik wybudzający: 15 bitów, takt 16 okresów generatora ok. 32 kHz; bit 7 WKTCH go włącza */
/* Pamięć EEPROM przez mechanizm IAP (rozdział 39): bajt danych, adres, polecenie, wyzwalanie */
__sfr __at (0xC2) IAP_DATA;
__sfr __at (0xC3) IAP_ADDRH;
__sfr __at (0xC4) IAP_ADDRL;
__sfr __at (0xC5) IAP_CMD;      /* 1: odczyt bajtu, 2: programowanie bajtu, 3: kasowanie sektora 512 B */
__sfr __at (0xC6) IAP_TRIG;     /* kolejno 0x5A i 0xA5 uruchamiają polecenie */
__sfr __at (0xC7) IAP_CONTR;    /* bit 7: IAPEN, bit 4: CMD_FAIL */
__sfr __at (0xF5) IAP_TPS;      /* częstotliwość zegara w MHz: z niej sprzęt odmierza czasy */
__sfr __at (0xAA) WKTCL;
__sfr __at (0xAB) WKTCH;

/* Tryb pinów portu n: para bitów (PnM1, PnM0)
   00 quasi-dwukierunkowy, 01 wyjście przeciwsobne,
   10 wejście o wysokiej impedancji (stan po resecie, poza P3.0 i P3.1), 11 otwarty dren */
__sfr __at (0x93) P0M1;  __sfr __at (0x94) P0M0;
__sfr __at (0x91) P1M1;  __sfr __at (0x92) P1M0;
__sfr __at (0x95) P2M1;  __sfr __at (0x96) P2M0;
__sfr __at (0xB1) P3M1;  __sfr __at (0xB2) P3M0;

/* Rejestry rozszerzone (XFR) leżą w przestrzeni xdata i wymagają bitu EAXFR (rozdział 22.7) */
__sfr __at (0xBA) P_SW2;  /* bit 7: EAXFR – zezwolenie na dostęp do rejestrów rozszerzonych */
#define EAXFR           0x80
#define XFR(adres)      (*(__xdata volatile unsigned char *)(adres))
#define CLKDIV          XFR(0xFE01)     /* dzielnik zegara systemowego */
#define TM2PS           XFR(0xFEA2)     /* preskaler Timera 2: podział przez TM2PS + 1 */
/* 16-bitowy moduł PWMA (rozdziały 31.8 i 32.7): licznik z preskalerem i cztery kanały */
#define PWMA_ENO        XFR(0xFEB1)     /* podłączenie wyjść do pinów: bit 0 ENO1P, bit 1 ENO1N, ... */
#define PWMA_PS         XFR(0xFEB2)     /* wybór pinów; bity 1..0 (C1PS): 00 – P1.0/P1.1, 01 – P2.0/P2.1 */
#define PWMA_CR1        XFR(0xFEC0)     /* bit 0: CEN – start licznika */
#define PWMA_IER        XFR(0xFEC4)     /* maski przerwań: bit 0 UIE, bit 1 CC1IE, bit 2 CC2IE */
#define PWMA_SR1        XFR(0xFEC5)     /* flagi: bit 0 UIF, bit 1 CC1IF, bit 2 CC2IF */
#define PWMA_CCMR1      XFR(0xFEC8)     /* tryb kanału 1; bity 1..0 (CC1S): 00 wyjście, 01 wejście */
#define PWMA_CCMR3      XFR(0xFECA)     /* tryb kanału 3: bity jak w PWMA_CCMR1 */
#define PWMA_CCER1      XFR(0xFECC)     /* bit 0: CC1E – włącz kanał 1; bit 1: CC1P – zbocze opadające */
#define PWMA_CCER2      XFR(0xFECD)     /* bit 0: CC3E – włącz kanał 3; bit 4: CC4E – kanał 4 */
#define PWMA_CNTRH      XFR(0xFECE)     /* bieżący stan licznika: starszy bajt */
#define PWMA_CNTRL      XFR(0xFECF)     /* i młodszy */
#define PWMA_PSCRH      XFR(0xFED0)     /* preskaler 16-bitowy: podział przez PSCR + 1 */
#define PWMA_PSCRL      XFR(0xFED1)
#define PWMA_ARRH       XFR(0xFED2)     /* największy stan licznika */
#define PWMA_ARRL       XFR(0xFED3)
#define PWMA_CCR1H      XFR(0xFED5)     /* rejestr porównania i przechwytywania kanału 1 */
#define PWMA_CCR1L      XFR(0xFED6)
#define PWMA_CCR3H      XFR(0xFED9)     /* rejestr porównania kanału 3 */
#define PWMA_CCR3L      XFR(0xFEDA)
#define PWMA_BKR        XFR(0xFEDD)     /* bit 7: MOE – główne zezwolenie wyjść */
#define PWMA_DTR        XFR(0xFEDE)     /* czas martwy wyjść komplementarnych (pole DTG) */
#define P1PU            XFR(0xFE11)     /* rezystory podciągające portu P1 */
#define P2PU            XFR(0xFE12)     /* rezystory podciągające portu P2 */

/* SPI (rozdział 34.6) */
__sfr __at (0xA2) P_SW1;  /* bity 3..2 (SPI_S): wybór pinów SPI; 00 – P5.4 SS (P1.2 w STC8H8K64U nie ma), P1.3 MOSI, P1.4 MISO, P1.5 SCLK */
__sfr __at (0xCD) SPSTAT; /* bit 7: SPIF – bajt przesłany; bit 6: WCOL; kasuje je wpisanie jedynki */
__sfr __at (0xCE) SPCTL;  /* SSIG SPEN DORD MSTR CPOL CPHA SPR1 SPR0 */
__sfr __at (0xCF) SPDAT;  /* rejestr danych */

/* I2C (rozdział 35.6); rejestry rozszerzone, wymagają EAXFR. Piny po resecie: P1.5 SCL, P1.4 SDA */
#define I2CCFG          XFR(0xFE80)     /* bit 7: ENI2C; bit 6: MSSL (1 – nadrzędny); bity 5..0: MSSPEED */
#define I2CMSCR         XFR(0xFE81)     /* bit 7: EMSI; bity 3..0: polecenie MSCMD */
#define I2CMSST         XFR(0xFE82)     /* bit 7: MSBUSY; bit 6: MSIF; bit 1: MSACKI; bit 0: MSACKO */
#define I2CTXD          XFR(0xFE86)     /* bajt do wysłania */
#define I2CRXD          XFR(0xFE87)     /* bajt odebrany */

/* ADC (rozdział 36.9) */
__sfr __at (0xBC) ADC_CONTR;    /* ADC_POWER ADC_START ADC_FLAG ADC_EPWMT, bity 3..0: kanał ADC_CHS */
__sfr __at (0xBD) ADC_RES;      /* wynik: starsza część */
__sfr __at (0xBE) ADC_RESL;     /* wynik: młodsza część */
__sfr __at (0xDE) ADCCFG;       /* bit 5: RESFMT (1 – wynik dosunięty do prawej); bity 3..0: SPEED */
#define ADCTIM          XFR(0xFEA8)     /* CSSETUP, CSHOLD[1:0], SMPDUTY[4:0]: czasy w taktach zegara ADC */

/* Komparator (rozdział 37.7); przerwanie: wektor 21 */
__sfr __at (0xE6) CMPCR1;       /* CMPEN CMPIF PIE NIE PIS NIS CMPOE CMPRES */
__sfr __at (0xE7) CMPCR2;       /* INVCMPO DISFLT, bity 5..0: LCDTY – filtr cyfrowy */

#endif
