/* Rozdział 32.11: sygnał serwomechanizmu – okres 20 ms, impuls 1000–2000 us.
   Trzy układy wytwarzają go sprzętowym PWM o 16-bitowym okresie. W PIC18 Timer 2 nie da
   tak długiego okresu, więc impuls powstaje w module CCP4 w trybie Compare (-> 31.10).

                 STC8H8K64U       ATmega328P      PIC18F45K22     Blue Pill
     wyjście     P2.0 (PWM1P)     PB1 (OC1A)      RD1 (CCP4)      PA0 (TIM2_CH1)
     licznik     1 MHz            2 MHz           1 MHz           1 MHz                  */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "wypelnienie.h"

#define OKRES_US    20000U              /* 50 impulsów na sekundę */

#ifndef POSTOJ_MS
#define POSTOJ_MS   1000
#endif

#if defined(__SDCC)     /* ===== STC8H8K64U: PWMA, kanał 1, licznik 1 MHz ===================== */
#include "stc8h.h"

static void serwo_ustaw(uint16_t us)
{
    PWMA_CCR1H = (uint8_t)(us >> 8);
    PWMA_CCR1L = (uint8_t)us;
}

static void serwo_init(void)
{
    P_SW2 |= EAXFR;
    PWMA_PS = 0x01;                     /* PWM1P na P2.0 */
    PWMA_PSCRH = 0;
    PWMA_PSCRL = 24 - 1;                /* 1 MHz: jedno zliczenie to 1 us */
    PWMA_ARRH = (uint8_t)((OKRES_US - 1U) >> 8);
    PWMA_ARRL = (uint8_t)(OKRES_US - 1U);
    PWMA_CCER1 = 0x00;
    PWMA_CCMR1 = 0x68;                  /* PWM w trybie 1, nastawa buforowana */
    PWMA_CCER1 = 0x01;
    serwo_ustaw(1500);
    PWMA_ENO = 0x01;
    PWMA_BKR = 0x80;
    PWMA_CR1 = 0x81;
}

#elif defined(__AVR__)  /* ===== ATmega328P: Timer 1, Fast PWM z ICR1 jako TOP ================ */
#include <avr/io.h>

static void serwo_ustaw(uint16_t us)
{
    OCR1A = (uint16_t)(2U * us - 1U);   /* licznik 2 MHz: dwa zliczenia na mikrosekundę */
}

static void serwo_init(void)
{
    DDRB |= (1 << DDB1);                /* PB1 (OC1A) jako wyjście */
    TCCR1A = (1 << COM1A1) | (1 << WGM11);              /* tryb 14: Fast PWM, TOP = ICR1 */
    TCCR1B = (1 << WGM13) | (1 << WGM12);               /* tryb wybrany, licznik jeszcze stoi */
    ICR1 = 2U * OKRES_US - 1U;          /* TOP = 39 999: okres 20 ms; zapis po wyborze trybu */
    serwo_ustaw(1500);
    TCCR1B |= (1 << CS11);              /* preskaler 8: 2 MHz, start */
}

#elif defined(__XC8)    /* ===== PIC18F45K22: Timer 1 (1 MHz) i CCP4 w trybie Compare ========= */
#include <xc.h>

static volatile uint16_t impuls = 1500; /* żądana szerokość w mikrosekundach */
static uint16_t trwa;                   /* szerokość impulsu, który właśnie trwa */

static void serwo_ustaw(uint16_t us)
{
    INTCONbits.GIE = 0;                 /* zmienna dwubajtowa wspólna z przerwaniem (-> 17.4) */
    impuls = us;
    INTCONbits.GIE = 1;
}

static void serwo_init(void)
{
    CCPTMRS1bits.C4TSEL = 0;            /* CCP4 w trybie Compare współpracuje z Timerem 1 */
    T1CON = 0x23;                       /* Fosc/4, preskaler 4: 1 MHz; odczyt 16-bitowy; start */
    CCPR4H = 0;
    CCPR4L = 100;                       /* pierwszy impuls zaczyna się po 100 us */
    CCP4CON = 0x08;                     /* Compare: ustaw pin przy zgodności */
    TRISDbits.TRISD1 = 0;
    PIR4bits.CCP4IF = 0;
    PIE4bits.CCP4IE = 1;
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
}

void __interrupt() obsluga(void)
{
    uint16_t prog;

    if (PIR4bits.CCP4IF) {
        prog = (uint16_t)(((uint16_t)CCPR4H << 8) | CCPR4L);
        if (CCP4CON == 0x08) {          /* zgodność właśnie ustawiła pin: początek impulsu */
            trwa = impuls;
            prog = (uint16_t)(prog + trwa);
            CCP4CON = 0x09;             /* następna zgodność wyzeruje pin */
        } else {                        /* koniec impulsu: do następnego reszta okresu */
            prog = (uint16_t)(prog + (OKRES_US - trwa));
            CCP4CON = 0x08;             /* następna zgodność ustawi pin */
        }
        CCPR4H = (uint8_t)(prog >> 8);
        CCPR4L = (uint8_t)prog;
        PIR4bits.CCP4IF = 0;
    }
}

#else                   /* ===== Blue Pill: TIM2, kanał 1, licznik 1 MHz ====================== */
#include "stm32f103xb.h"

static void serwo_ustaw(uint16_t us)
{
    TIM2->CCR1 = us;
}

static void serwo_init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    GPIOA->CRL = (GPIOA->CRL & ~0xFUL) | 0xAUL; /* PA0: wyjście funkcji alternatywnej */
    TIM2->PSC = 8 - 1;                          /* 1 MHz */
    TIM2->ARR = OKRES_US - 1U;                  /* 20 ms */
    TIM2->CCMR1 = (6UL << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE;
    serwo_ustaw(1500);
    TIM2->CCER = TIM_CCER_CC1E;
    TIM2->EGR = TIM_EGR_UG;
    TIM2->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
}

#endif

static const uint8_t KATY[] = { 0, 90, 180 };

int main(void)
{
    uint8_t i;
    uint16_t us;

    start_init();
    serwo_init();
    for (i = 0; i < sizeof(KATY); i++) {
        us = serwo_impuls_us(KATY[i]);
        serwo_ustaw(us);
        wyslij_liczbe(KATY[i]);
        wyslij_tekst(" stopni: impuls ");
        wyslij_liczbe(us);
        wyslij_tekst(" us\r\n");
        czekaj_ms(POSTOJ_MS);
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
