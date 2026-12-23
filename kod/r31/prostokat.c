/* Rozdział 31.2: przebieg prostokątny 1 kHz generowany sprzętowo – wyjście timera zmienia
   stan przy każdym zdarzeniu porównania, a program po uruchomieniu timera nie robi nic.
   f = f_clk / (2 * P * N), gdzie N to liczba zliczeń między zdarzeniami.

                 STC8H8K64U     ATmega328P     PIC18F45K22     Blue Pill
     wyjście     P3.5 (T0CLKO)  PD6 (OC0A)     RC1 (CCP2)      PB7 (TIM4_CH2)        */
#include <stdint.h>
#include "start.h"
#include "zalozenia.h"

#define F_WY        1000UL              /* częstotliwość przebiegu w hercach */

#if defined(__SDCC)     /* ===== STC8H8K64U: wyjście zegarowe Timera 0 ======================== */
#include "stc8h.h"

#define F_CLK       24000000UL
#define N           (F_CLK / (2UL * F_WY))          /* 12 000 zliczeń na pół okresu, 1T */
ZALOZENIE(N <= 65536UL && 2UL * N * F_WY == F_CLK, nastawa_dokladna);

static void prostokat_init(void)
{
    P3M1 &= ~0x20;                      /* P3.5: wyjście przeciwsobne (M1 = 0, M0 = 1) */
    P3M0 |= 0x20;
    TR0 = 0;
    TMOD &= 0xF0;                       /* Timer 0: tryb 0, 16 bitów z przeładowaniem */
    AUXR |= 0x80;                       /* taktowanie 1T */
    TL0 = (uint8_t)((65536UL - N) & 0xFFU);
    TH0 = (uint8_t)((65536UL - N) >> 8);
    INTCLKO |= 0x01;                    /* T0CLKO: każde przepełnienie Timera 0 odwraca P3.5 */
    TR0 = 1;
}

#elif defined(__AVR__)  /* ===== ATmega328P: Timer 0 w trybie CTC, wyjście OC0A ================ */
#include <avr/io.h>

#define F_CLK       16000000UL
#define P           64UL
#define N           (F_CLK / (2UL * P * F_WY))      /* 125 zliczeń na pół okresu */
ZALOZENIE(N <= 256UL && 2UL * P * N * F_WY == F_CLK, nastawa_dokladna);

static void prostokat_init(void)
{
    DDRD |= (1 << DDD6);                /* PD6 (OC0A) jako wyjście: bez tego pin milczy */
    OCR0A = (uint8_t)(N - 1UL);
    TCCR0A = (1 << COM0A0) | (1 << WGM01);      /* COM0A = 01: odwracaj OC0A przy zgodności; CTC */
    TCCR0B = (1 << CS01) | (1 << CS00);         /* preskaler 64, start */
}

#elif defined(__XC8)    /* ===== PIC18F45K22: moduł CCP2 w trybie Compare, Timer 1 ============ */
#include <xc.h>

#define F_CLK       4000000UL           /* Fosc / 4 */
#define N           (F_CLK / (2UL * F_WY))          /* 2000 zliczeń na pół okresu */
ZALOZENIE(N <= 65536UL && 2UL * N * F_WY == F_CLK, nastawa_dokladna);

static void prostokat_init(void)
{
    TRISCbits.TRISC1 = 0;               /* RC1 (CCP2) jako wyjście */
    CCPTMRS0bits.C2TSEL = 0;            /* CCP2 współpracuje z Timerem 1 */
    T1CON = 0x03;                       /* Timer 1: Fosc/4, preskaler 1, biegnie swobodnie */
    CCPR2H = (uint8_t)(N >> 8);         /* pierwsze zdarzenie po N zliczeniach */
    CCPR2L = (uint8_t)(N & 0xFFU);
    CCP2CON = 0x02;                     /* tryb Compare: odwróć pin przy zgodności */
    PIR2bits.CCP2IF = 0;
    PIE2bits.CCP2IE = 1;
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
}

void __interrupt() obsluga(void)
{
    if (PIR2bits.CCP2IF) {              /* Timer 1 liczy dalej; przesuwamy próg o N do przodu */
        uint16_t prog = (uint16_t)(((uint16_t)CCPR2H << 8) | CCPR2L) + (uint16_t)N;
        CCPR2H = (uint8_t)(prog >> 8);
        CCPR2L = (uint8_t)prog;
        PIR2bits.CCP2IF = 0;
    }
}

#else                   /* ===== Blue Pill: TIM4, kanał 2 w trybie odwracania wyjścia ========= */
#include "stm32f103xb.h"

#define F_CLK       8000000UL
#define P           8UL                 /* licznik dostaje 1 MHz */
#define N           (F_CLK / (2UL * P * F_WY))      /* 500 zliczeń na pół okresu */
ZALOZENIE(N <= 65536UL && 2UL * P * N * F_WY == F_CLK, nastawa_dokladna);

static void prostokat_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;
    GPIOB->CRL = (GPIOB->CRL & ~0xF0000000UL) | 0xA0000000UL;   /* PB7: wyjście funkcji 2 MHz */
    TIM4->PSC = P - 1UL;
    TIM4->ARR = N - 1UL;
    TIM4->CCR2 = 0;                     /* zgodność raz na obieg licznika */
    TIM4->CCMR1 = 3UL << TIM_CCMR1_OC2M_Pos;    /* OC2M = 011: odwracaj wyjście przy zgodności */
    TIM4->CCER = TIM_CCER_CC2E;         /* podłącz kanał 2 do pinu */
    TIM4->EGR = TIM_EGR_UG;
    TIM4->CR1 = TIM_CR1_CEN;
}

#endif

int main(void)
{
    start_init();
    prostokat_init();
    wyslij_tekst("prostokat 1 kHz\r\n");
    while (1) {                         /* przebieg powstaje bez udziału programu */
    }
}
