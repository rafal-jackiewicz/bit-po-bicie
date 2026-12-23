/* Rozdział 32.5: para wyjść komplementarnych z czasem martwym, 20 kHz, wypełnienie 50%,
   czas martwy 1 us. Trzy układy mają do tego sprzęt; w ATmega328P czas martwy powstaje
   z dwóch różnych progów w trybie z poprawną fazą.

                 STC8H8K64U          ATmega328P        PIC18F45K22        Blue Pill
     wyjścia     P1.0, P1.1          PB1, PB2          RC2, RD5           PA8, PB13
                 (PWM1P, PWM1N)      (OC1A, OC1B)      (P1A, P1B)         (TIM1_CH1, CH1N)   */
#include <stdint.h>
#include "start.h"
#include "zalozenia.h"

#define F_PWM       20000UL
#define MARTWY_NS   1000UL              /* czas martwy w nanosekundach */

/* Kod pola DTG: do 127 taktów kod jest równy liczbie taktów; dłuższe czasy przelicza
   funkcja dtg_z_taktow z pliku martwy.h */
#define DTG(takty)  ((uint8_t)(takty))

#if defined(__SDCC)     /* ===== STC8H8K64U: PWMA, kanał 1 z wyjściem odwróconym ============== */
#include "stc8h.h"

#define F_CLK       24000000UL
#define OKRES       (F_CLK / F_PWM)                     /* 1200 zliczeń */
#define MARTWY      (F_CLK / 1000000UL * MARTWY_NS / 1000UL)    /* 24 takty */
ZALOZENIE(MARTWY <= 127UL, czas_martwy);

static void polmostek_init(void)
{
    P1M1 &= ~0x03;                      /* P1.0 i P1.1: wyjścia przeciwsobne */
    P1M0 |= 0x03;
    P_SW2 |= EAXFR;
    PWMA_PS = 0x00;                     /* PWM1P na P1.0, PWM1N na P1.1 */
    PWMA_PSCRH = 0;
    PWMA_PSCRL = 0;                     /* licznik taktowany 24 MHz */
    PWMA_ARRH = (uint8_t)((OKRES - 1UL) >> 8);
    PWMA_ARRL = (uint8_t)(OKRES - 1UL);
    PWMA_CCR1H = (uint8_t)((OKRES / 2UL) >> 8);
    PWMA_CCR1L = (uint8_t)(OKRES / 2UL);
    PWMA_CCER1 = 0x00;
    PWMA_CCMR1 = 0x68;                  /* PWM w trybie 1, nastawa buforowana */
    PWMA_CCER1 = 0x05;                  /* CC1E i CC1NE: wyjście proste i odwrócone */
    PWMA_DTR = DTG(MARTWY);
    PWMA_ENO = 0x03;                    /* ENO1P i ENO1N */
    PWMA_BKR = 0x80;                    /* MOE */
    PWMA_CR1 = 0x81;
}

#elif defined(__AVR__)  /* ===== ATmega328P: Timer 1, tryb z poprawną fazą, dwa progi ========= */
#include <avr/io.h>

#define F_CLK       16000000UL
#define TOP         (F_CLK / (2UL * F_PWM))             /* 400: licznik idzie w górę i w dół */
#define MARTWY      (F_CLK / 1000000UL * MARTWY_NS / 1000UL)    /* 16 taktów */
ZALOZENIE(MARTWY % 2UL == 0 && MARTWY < TOP, czas_martwy);

static void polmostek_init(void)
{
    DDRB |= (1 << DDB1) | (1 << DDB2);  /* PB1 (OC1A) i PB2 (OC1B) jako wyjścia */
    TCCR1A = (1 << COM1A1)                              /* OC1A: wyjście proste */
           | (1 << COM1B1) | (1 << COM1B0)              /* OC1B: wyjście odwrócone */
           | (1 << WGM11);                              /* tryb 10: poprawna faza, TOP = ICR1 */
    TCCR1B = (1 << WGM13);                              /* tryb wybrany, licznik jeszcze stoi */
    ICR1 = (uint16_t)TOP;                               /* zapis dopiero po wyborze trybu */
    OCR1A = (uint16_t)(TOP / 2UL - MARTWY / 2UL);       /* OC1A wysoki, gdy licznik < OCR1A */
    OCR1B = (uint16_t)(TOP / 2UL + MARTWY / 2UL);       /* OC1B wysoki, gdy licznik > OCR1B */
    TCCR1B |= (1 << CS10);                              /* bez preskalera, start */
}

#elif defined(__XC8)    /* ===== PIC18F45K22: ECCP1 w trybie półmostka ======================== */
#include <xc.h>

#define F_OSC       16000000UL
#define MARTWY      (F_OSC / 4UL / 1000000UL * MARTWY_NS / 1000UL)      /* 4 cykle Fosc/4 */

static void polmostek_init(void)
{
    CCPTMRS0bits.C1TSEL = 0;            /* ECCP1 współpracuje z Timerem 2 */
    PR2 = (uint8_t)(F_OSC / (4UL * F_PWM) - 1UL);       /* 199: okres 50 us */
    CCPR1L = (uint8_t)(F_OSC / (4UL * F_PWM) / 2UL);    /* 100 z 200: wypełnienie 50% */
    PWM1CON = (uint8_t)MARTWY;          /* P1DC: czas martwy w cyklach Fosc/4 */
    CCP1CON = 0x8C;                     /* P1M = 10: półmostek; CCP1M = 1100: oba aktywne wysoko */
    T2CON = 0x04;                       /* preskaler 1, Timer 2 włączony */
    ANSELCbits.ANSC2 = 0;
    TRISCbits.TRISC2 = 0;               /* RC2 (P1A) */
    TRISDbits.TRISD5 = 0;               /* RD5 (P1B) */
}

#else                   /* ===== Blue Pill: TIM1, kanał 1 i wyjście CH1N ====================== */
#include "stm32f103xb.h"

#define F_CLK       8000000UL
#define OKRES       (F_CLK / F_PWM)                     /* 400 zliczeń */
#define MARTWY      (F_CLK / 1000000UL * MARTWY_NS / 1000UL)    /* 8 taktów */
ZALOZENIE(MARTWY <= 127UL, czas_martwy);

static void polmostek_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_TIM1EN;
    GPIOA->CRH = (GPIOA->CRH & ~0x0000000FUL) | 0x0000000AUL;   /* PA8: wyjście funkcji */
    GPIOB->CRH = (GPIOB->CRH & ~0x00F00000UL) | 0x00A00000UL;   /* PB13: wyjście funkcji */
    TIM1->PSC = 0;
    TIM1->ARR = OKRES - 1UL;
    TIM1->CCR1 = OKRES / 2UL;
    TIM1->CCMR1 = (6UL << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE;
    TIM1->CCER = TIM_CCER_CC1E | TIM_CCER_CC1NE;        /* wyjście proste i odwrócone */
    TIM1->BDTR = TIM_BDTR_MOE                           /* główne zezwolenie wyjść */
               | DTG(MARTWY);                           /* pole DTG: czas martwy */
    TIM1->EGR = TIM_EGR_UG;
    TIM1->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
}

#endif

int main(void)
{
    start_init();
    polmostek_init();
    wyslij_tekst("polmostek 20 kHz\r\n");
    while (1) {
    }
}
