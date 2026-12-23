/* Rozdział 51.5: warstwa sprzętowa miernika – STC8H8K64U, zegar wewnętrzny 24 MHz.
     sygnał:    P0.4 (T3) i P1.0 (PWM1P), połączone
     Timer 3:   licznik zboczy – 16 bitów, zegar z pinu T3
     PWMA:      licznik czasu 24 MHz / 12 = 2 MHz; kanał 1 przechwytuje zbocza narastające
     Timer 0:   przerwanie 1 ms (plik tyk.c zestawu)
     segmenty:  P2.0–P2.7 (linijka diod zestawu);  cyfry: P0.0–P0.3
     diody:     P0.5 (kHz), P0.6 (MHz)
   Tylko do kompilacji i na płytkę: symulator s51 nie zna Timera 3 ani modułu PWMA. */
#include <stdint.h>
#include "stc8h.h"
#include "sprzet.h"
#include "tyk.h"

void sprzet_init(void)
{
    P0M1 = 0x10;                        /* P0.4: wejście o wysokiej impedancji (1, 0) */
    P0M0 = 0x6F;                        /* P0.0–P0.3, P0.5, P0.6: wyjścia przeciwsobne (0, 1) */
    P0 = 0x90;                          /* cyfry i diody zgaszone */
    P1M1 |= 0x01;                       /* P1.0: wejście o wysokiej impedancji */
    P1M0 &= ~0x01;

    T4T3M &= 0xF0;                      /* Timer 3 zatrzymany */
    T3L = 0;                            /* zapis przy zatrzymanym timerze trafia też do rejestru */
    T3H = 0;                            /* przeładowania: licznik biegnie przez cały zakres */
    T4T3M |= 0x0C;                      /* T3_C/T = 1: licz impulsy z pinu T3; T3R = 1: start */

    P_SW2 |= EAXFR;                     /* rejestry PWMA leżą w obszarze rozszerzonym */
    PWMA_PSCRH = 0;
    PWMA_PSCRL = 12 - 1;                /* 24 MHz / 12 = 2 MHz */
    PWMA_ARRH = 0xFF;                   /* licznik biegnie przez cały zakres */
    PWMA_ARRL = 0xFF;
    PWMA_CCMR1 = 0x01;                  /* CC1S = 01: kanał 1 jest wejściem z pinu PWM1P */
    PWMA_CCER1 = 0x01;                  /* CC1E = 1, CC1P = 0: przechwytuj zbocze narastające */
    PWMA_CR1 = 0x01;                    /* CEN: start */

    tyk_init();                         /* Timer 0: przerwanie 1 ms */
}

void pwma_obsluga(void) __interrupt(26)         /* wektor 26: zdarzenia PWMA; tu tylko zbocze */
{
    uint8_t starszy = PWMA_CCR1H;

    /* odczyt PWMA_CCR1L kasuje flagę CC1IF */
    miernik_zbocze((uint16_t)(((uint16_t)starszy << 8) | PWMA_CCR1L));
}

/* Liczniki biegną w czasie odczytu, a bajty czytamy osobno: jeśli starszy bajt zmienił się
   między dwoma odczytami, młodszy właśnie się przewinął i czytamy go jeszcze raz (-> 30.7). */
uint16_t sprzet_licznik_zboczy(void)
{
    uint8_t starszy = T3H;
    uint8_t mlodszy = T3L;

    if (T3H != starszy) {
        starszy = T3H;
        mlodszy = T3L;
    }
    return (uint16_t)(((uint16_t)starszy << 8) | mlodszy);
}

uint16_t sprzet_licznik_czasu(void)
{
    uint8_t starszy = PWMA_CNTRH;
    uint8_t mlodszy = PWMA_CNTRL;

    if (PWMA_CNTRH != starszy) {
        starszy = PWMA_CNTRH;
        mlodszy = PWMA_CNTRL;
    }
    return (uint16_t)(((uint16_t)starszy << 8) | mlodszy);
}

void sprzet_przechwyt(uint8_t wlacz)
{
    if (wlacz) {
        (void)PWMA_CCR1L;               /* stare zgłoszenie: flagę CC1IF kasuje odczyt */
        PWMA_IER = 0x02;                /* CC1IE */
    } else {
        PWMA_IER = 0x00;
    }
}

void sprzet_segmenty(uint8_t kod)
{
    P2 = kod;
}

void sprzet_cyfra(uint8_t maska)
{
    P0 = (uint8_t)((P0 & 0xF0U) | (maska & 0x0FU));
}

void sprzet_przedrostek(uint8_t p)
{
    uint8_t diody = 0;

    if (p == 1U) {
        diody = 0x20;                   /* P0.5: kHz */
    } else if (p >= 2U) {
        diody = 0x40;                   /* P0.6: MHz */
    }
    P0 = (uint8_t)((P0 & 0x9FU) | diody);
}
