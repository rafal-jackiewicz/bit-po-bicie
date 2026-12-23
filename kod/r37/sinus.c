/* Rozdział 37.6: generator sinusa – akumulator fazy i tablica w przerwaniu timera, wyjście PWM.
   Częstotliwość próbkowania jest równa częstotliwości PWM: nową próbkę wpisuje przerwanie
   końca każdego okresu. Za pinem potrzebny jest filtr RC (-> 37.2).

                 STC8H8K64U        ATmega328P      PIC18F45K22     Blue Pill
     wyjście     P2.0 (PWM1P)      PD6 (OC0A)      RD1 (CCP4)      PA0 (TIM2_CH1)
     f_s         23 437 Hz         62 500 Hz       15 625 Hz       31 250 Hz             */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "dac_rachunki.h"
#include "sinus_tab.h"

#define F_SYGNALU   440UL               /* Hz */

static volatile uint16_t faza;          /* akumulator fazy: 16 bitów = jeden okres */
static uint16_t krok;                   /* przyrost fazy na jedną próbkę */
static volatile uint8_t zapis[8];       /* pierwsze próbki, do sprawdzenia */
static volatile uint8_t ile;

/* Wspólna część obsługi przerwania: następna próbka sinusa */
#define NASTEPNA_PROBKA(probka)                         \
    do {                                                \
        faza = (uint16_t)(faza + krok);                 \
        (probka) = SINUS[faza >> 8];                    \
        if (ile < 8) {                                  \
            zapis[ile++] = (probka);                    \
        }                                               \
    } while (0)

#if defined(__SDCC)     /* ===== STC8H8K64U: PWMA, kanał 1, okres 256 zliczeń ================= */
#include "stc8h.h"
#define F_PROBEK    23437UL             /* 24 MHz / 4 / 256 */

static void generator_init(void)
{
    P_SW2 |= EAXFR;
    PWMA_PS = 0x01;                     /* wyjście PWM1P na pinie P2.0 */
    PWMA_PSCRH = 0;
    PWMA_PSCRL = 4 - 1;                 /* 24 MHz / 4 = 6 MHz */
    PWMA_ARRH = 0;
    PWMA_ARRL = 255;                    /* okres 256 zliczeń: 8 bitów rozdzielczości */
    PWMA_CCR1H = 0;
    PWMA_CCR1L = 128;
    PWMA_CCER1 = 0x00;
    PWMA_CCMR1 = 0x68;                  /* PWM w trybie 1, nastawa buforowana */
    PWMA_CCER1 = 0x01;
    PWMA_ENO = 0x01;
    PWMA_BKR = 0x80;
    PWMA_IER = 0x01;                    /* UIE: przerwanie końca okresu */
    PWMA_CR1 = 0x81;
    EA = 1;
}

void pwma_obsluga(void) __interrupt(26)
{
    uint8_t probka;

    PWMA_SR1 &= ~0x01;                  /* skasuj UIF */
    NASTEPNA_PROBKA(probka);
    PWMA_CCR1H = 0;
    PWMA_CCR1L = probka;
}

#elif defined(__AVR__)  /* ===== ATmega328P: Timer 0, Fast PWM, preskaler 1 =================== */
#include <avr/io.h>
#include <avr/interrupt.h>
#define F_PROBEK    62500UL             /* 16 MHz / 256 */

static void generator_init(void)
{
    DDRD |= (1 << DDD6);                /* PD6 (OC0A) jako wyjście */
    OCR0A = 128;
    TCCR0A = (1 << COM0A1) | (1 << WGM01) | (1 << WGM00);   /* Fast PWM, TOP = 255 */
    TCCR0B = (1 << CS00);               /* preskaler 1 */
    TIMSK0 = (1 << TOIE0);              /* przerwanie przepełnienia: raz na okres */
    sei();
}

ISR(TIMER0_OVF_vect)
{
    uint8_t probka;

    NASTEPNA_PROBKA(probka);
    OCR0A = probka;                     /* rejestr buforowany: zadziała od następnego okresu */
}

#elif defined(__XC8)    /* ===== PIC18F45K22: CCP4 z Timerem 2, PR2 = 255 ===================== */
#include <xc.h>
#define F_PROBEK    15625UL             /* 16 MHz / 4 / 256 */

static void generator_init(void)
{
    CCPTMRS1bits.C4TSEL = 0;            /* CCP4 współpracuje z Timerem 2 */
    PR2 = 255;                          /* okres 256 zliczeń; wypełnienie ma 10 bitów */
    CCPR4L = 128;
    CCP4CON = 0x0C;                     /* tryb PWM */
    T2CON = 0x04;                       /* preskaler 1, postskaler 1, Timer 2 włączony */
    TRISDbits.TRISD1 = 0;               /* RD1 (CCP4) jako wyjście */
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 1;                /* przerwanie końca okresu */
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
}

void __interrupt() obsluga(void)
{
    uint8_t probka;

    if (PIR1bits.TMR2IF) {
        PIR1bits.TMR2IF = 0;
        NASTEPNA_PROBKA(probka);
        CCPR4L = probka;                /* osiem starszych bitów wypełnienia */
    }
}

#else                   /* ===== Blue Pill: TIM2, kanał 1, okres 256 zliczeń ================== */
#include "stm32f103xb.h"
#define F_PROBEK    31250UL             /* 8 MHz / 256 */

static void generator_init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    GPIOA->CRL = (GPIOA->CRL & ~0xFUL) | 0xAUL;     /* PA0: wyjście funkcji alternatywnej */
    TIM2->PSC = 0;
    TIM2->ARR = 255;
    TIM2->CCR1 = 128;
    TIM2->CCMR1 = (6UL << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE;   /* PWM 1, nastawa buforowana */
    TIM2->CCER = TIM_CCER_CC1E;
    TIM2->DIER = TIM_DIER_UIE;          /* przerwanie końca okresu */
    NVIC_EnableIRQ(TIM2_IRQn);
    TIM2->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
}

void TIM2_IRQHandler(void)
{
    uint8_t probka;

    TIM2->SR = ~TIM_SR_UIF;             /* flaga kasowana zapisem zera (-> 15.7) */
    NASTEPNA_PROBKA(probka);
    TIM2->CCR1 = probka;
}
#endif

int main(void)
{
    uint8_t i;

    start_init();
    krok = DDS_KROK(F_SYGNALU, F_PROBEK);
    generator_init();
    while (ile < 8) {
    }
    wyslij_tekst("f_s = ");
    wyslij_liczbe(F_PROBEK);
    wyslij_tekst(", krok ");
    wyslij_liczbe(krok);
    wyslij_tekst(", probki");
    for (i = 0; i < 8; i++) {
        wyslij_znak(' ');
        wyslij_liczbe(zapis[i]);
    }
    wyslij_tekst("\r\nkoniec\r\n");
    while (1) {
    }
}
