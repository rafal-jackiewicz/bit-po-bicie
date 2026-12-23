/* Rozdział 30.6–30.10: przerwanie okresowe o częstotliwości F_TYK na czterech rodzinach.
   Nastawy liczy kompilator ze wzoru T = P * N / f_clk; asercje pilnują, żeby N mieściło się
   w liczniku i żeby okres wychodził dokładnie. Program pisze funkcję okres_przerwanie(). */
#ifndef OKRES_H
#define OKRES_H
#include <stdint.h>
#include "nastawy.h"
#include "zalozenia.h"

#define F_TYK       1000UL              /* częstotliwość przerwań w hercach */

void okres_przerwanie(void);            /* pisze ją program; wykonuje się w przerwaniu */

#if defined(__SDCC)     /* ===== STC8H8K64U: Timer 0, tryb 0 (16 bitów z przeładowaniem) ===== */
#include "stc8h.h"

#define F_CLK       24000000UL          /* zegar systemowy */
#define T0_P        1UL                 /* 1 – taktowanie 1T, 12 – taktowanie 12T */
#define T0_N        TIMER_N(F_CLK, T0_P, F_TYK)             /* 24 000 zliczeń */
#define T0_START    (65536UL - T0_N)    /* licznik liczy w górę: od tej wartości do przepełnienia */

ZALOZENIE(T0_N >= 1UL && T0_N <= 65536UL, n_miesci_sie_w_liczniku);
ZALOZENIE(TIMER_DOKLADNY(F_CLK, T0_P, T0_N, F_TYK), okres_dokladny);

static void okres_init(void)
{
    TR0 = 0;                            /* zatrzymany: zapis trafia też do rejestru przeładowania */
    TMOD &= 0xF0;                       /* Timer 0: tryb 0, zegar wewnętrzny, bez bramkowania */
#if T0_P == 1UL
    AUXR |= 0x80;                       /* bit T0x12 = 1: zegar systemowy bez podziału (1T) */
#else
    AUXR &= ~0x80;                      /* bit T0x12 = 0: zegar systemowy / 12 (12T) */
#endif
    TL0 = (uint8_t)(T0_START & 0xFFU);
    TH0 = (uint8_t)(T0_START >> 8);
    TF0 = 0;
    ET0 = 1;                            /* maska źródła */
    TR0 = 1;                            /* start */
}

void okres_obsluga(void) __interrupt(1)     /* wektor 1; flagę TF0 kasuje sprzęt */
{
    okres_przerwanie();
}

#elif defined(__AVR__)  /* ===== ATmega328P: Timer 1, tryb CTC z OCR1A ========================= */
#include <avr/io.h>
#include <avr/interrupt.h>

#define F_CLK       16000000UL          /* zegar clk_I/O */
#define T1_P        1UL                 /* preskaler: 1, 8, 64, 256 albo 1024 */
#define T1_CS       (T1_P == 1UL ? 1 : T1_P == 8UL ? 2 : T1_P == 64UL ? 3 : T1_P == 256UL ? 4 : 5)
#define T1_N        TIMER_N(F_CLK, T1_P, F_TYK)             /* 16 000 zliczeń */

ZALOZENIE(T1_N >= 1UL && T1_N <= 65536UL, n_miesci_sie_w_liczniku);
ZALOZENIE(TIMER_DOKLADNY(F_CLK, T1_P, T1_N, F_TYK), okres_dokladny);

static void okres_init(void)
{
    TCCR1A = 0;                         /* WGM11:10 = 00, piny OC1A i OC1B odłączone */
    OCR1A = (uint16_t)(T1_N - 1UL);     /* licznik liczy 0..OCR1A, czyli OCR1A + 1 stanów */
    TCNT1 = 0;
    TIMSK1 = (1 << OCIE1A);             /* maska źródła: zgodność z OCR1A */
    TCCR1B = (1 << WGM12) | T1_CS;      /* tryb 4 (CTC) i wybór preskalera – to jest start */
}

ISR(TIMER1_COMPA_vect)                  /* flagę OCF1A kasuje sprzęt */
{
    okres_przerwanie();
}

#elif defined(__XC8)    /* ===== PIC18F45K22: Timer 2 z PR2, preskalerem i postskalerem ======= */
#include <xc.h>

#define F_CLK       4000000UL           /* zegar timera: Fosc / 4 */
#define T2_PRE      4UL                 /* preskaler: 1, 4 albo 16 */
#define T2_POST     4UL                 /* postskaler: 1..16 */
#define T2_N        TIMER_N(F_CLK, T2_PRE * T2_POST, F_TYK)     /* 250 zliczeń */

ZALOZENIE(T2_N >= 1UL && T2_N <= 256UL, n_miesci_sie_w_liczniku);
ZALOZENIE(T2_POST >= 1UL && T2_POST <= 16UL, postskaler_w_zakresie);
ZALOZENIE(TIMER_DOKLADNY(F_CLK, T2_PRE * T2_POST, T2_N, F_TYK), okres_dokladny);

#if T2_PRE == 1UL                       /* pole T2CKPS jest kodem, a nie liczbą */
#define T2_CKPS     0U
#elif T2_PRE == 4UL
#define T2_CKPS     1U
#else
#define T2_CKPS     2U
#endif

static void okres_init(void)
{
    PR2 = (uint8_t)(T2_N - 1UL);        /* licznik liczy 0..PR2, czyli PR2 + 1 stanów */
    TMR2 = 0;
    T2CON = (uint8_t)(((T2_POST - 1UL) << 3) | 0x04U | T2_CKPS);    /* T2OUTPS, TMR2ON, T2CKPS */
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 1;                /* maska źródła */
    INTCONbits.PEIE = 1;                /* zezwolenie dla układów peryferyjnych (-> 29.7) */
}

void __interrupt() okres_obsluga(void)
{
    if (PIR1bits.TMR2IF) {
        PIR1bits.TMR2IF = 0;            /* flagę kasuje program */
        okres_przerwanie();
    }
}

#else                   /* ===== Blue Pill: TIM2 z rejestrami PSC i ARR ======================= */
#include "stm32f103xb.h"

#define F_CLK       8000000UL           /* zegar timera: tu równy zegarowi magistrali APB1 */
#define TIM_P       8UL                 /* preskaler 1..65536: licznik dostaje 1 MHz */
#define TIM_N       TIMER_N(F_CLK, TIM_P, F_TYK)            /* 1000 zliczeń */

ZALOZENIE(TIM_N >= 1UL && TIM_N <= 65536UL, n_miesci_sie_w_liczniku);
ZALOZENIE(TIMER_DOKLADNY(F_CLK, TIM_P, TIM_N, F_TYK), okres_dokladny);

static void okres_init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN; /* włącz zegar timera (-> 26.8) */
    TIM2->PSC = TIM_P - 1UL;            /* podział przez PSC + 1 */
    TIM2->ARR = TIM_N - 1UL;            /* licznik liczy 0..ARR */
    TIM2->EGR = TIM_EGR_UG;             /* przepisz PSC do preskalera, wyzeruj licznik */
    TIM2->SR = 0;                       /* UG ustawiło flagę UIF: kasujemy ją */
    TIM2->DIER = TIM_DIER_UIE;          /* maska źródła: przerwanie od przepełnienia */
    NVIC_EnableIRQ(TIM2_IRQn);          /* maska w kontrolerze przerwań (-> 29.8) */
    TIM2->CR1 = TIM_CR1_CEN;            /* start */
}

void TIM2_IRQHandler(void)              /* nazwa z tablicy w wektory_irq.c */
{
    TIM2->SR = ~TIM_SR_UIF;             /* flagę kasuje program, zapisem zera (-> 29.9) */
    okres_przerwanie();
}

#endif
#endif
