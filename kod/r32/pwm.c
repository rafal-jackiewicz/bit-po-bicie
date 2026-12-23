/* Rozdział 32.7–32.10: sprzętowy PWM około 1 kHz na diodzie zestawu, cztery rodziny.
   Każda wersja udostępnia to samo: stałą PWM_OKRES (liczba zliczeń na okres),
   funkcję pwm_init() i funkcję pwm_ustaw(nastawa), gdzie nastawa = 0 .. PWM_OKRES.

                 STC8H8K64U        ATmega328P      PIC18F45K22     Blue Pill
     wyjście     P2.0 (PWM1P)      PD6 (OC0A)      RD1 (CCP4)      PA0 (TIM2_CH1)
     okres       1000 zliczeń      256 zliczeń     1000 zliczeń    1000 zliczeń          */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "wypelnienie.h"

#ifndef POSTOJ_MS
#define POSTOJ_MS   1000                /* czas świecenia z jednym wypełnieniem */
#endif

#if defined(__SDCC)     /* ===== STC8H8K64U: moduł PWMA, kanał 1 ============================== */
#include "stc8h.h"

#define PWM_OKRES   1000U

static void pwm_init(void)
{
    P_SW2 |= EAXFR;                     /* rejestry PWMA leżą w obszarze rozszerzonym */
    PWMA_PS = 0x01;                     /* C1PS = 01: wyjście PWM1P na pinie P2.0 */
    PWMA_PSCRH = 0;
    PWMA_PSCRL = 24 - 1;                /* 24 MHz / 24 = 1 MHz */
    PWMA_ARRH = (uint8_t)((PWM_OKRES - 1U) >> 8);       /* okres 1000 zliczeń: 1 kHz */
    PWMA_ARRL = (uint8_t)(PWM_OKRES - 1U);
    PWMA_CCER1 = 0x00;                  /* kanał wyłączony na czas zmiany trybu */
    PWMA_CCMR1 = 0x68;                  /* OC1M = 110: PWM w trybie 1; OC1PE: nastawa buforowana */
    PWMA_CCER1 = 0x01;                  /* CC1E: kanał 1 włączony, stan aktywny wysoki */
    PWMA_ENO = 0x01;                    /* ENO1P: podłącz wyjście do pinu */
    PWMA_BKR = 0x80;                    /* MOE: główne zezwolenie wyjść */
    PWMA_CR1 = 0x81;                    /* ARPE: okres buforowany; CEN: start */
}

static void pwm_ustaw(uint16_t nastawa)
{
    PWMA_CCR1H = (uint8_t)(nastawa >> 8);       /* najpierw starszy bajt */
    PWMA_CCR1L = (uint8_t)nastawa;
}

#elif defined(__AVR__)  /* ===== ATmega328P: Timer 0, Fast PWM, wyjście OC0A ================== */
#include <avr/io.h>

#define PWM_OKRES   256U

static void pwm_init(void)
{
    DDRD |= (1 << DDD6);                /* PD6 (OC0A) jako wyjście */
    PORTD &= (uint8_t)~(1 << PORTD6);   /* stan pinu, gdy timer go nie prowadzi: niski */
    TCCR0A = (1 << WGM01) | (1 << WGM00);       /* tryb 3: Fast PWM, TOP = 255 */
    TCCR0B = (1 << CS01) | (1 << CS00);         /* preskaler 64: 16 MHz / 64 / 256 = 977 Hz */
}

static void pwm_ustaw(uint16_t nastawa)
{
    if (nastawa == 0) {                 /* w trybie Fast PWM zero w OCR0A daje szpilkę, nie 0%: */
        TCCR0A &= (uint8_t)~(1 << COM0A1);      /* odłączamy pin od timera */
    } else {
        OCR0A = (uint8_t)(nastawa - 1U);        /* stan wysoki trwa OCR0A + 1 zliczeń */
        TCCR0A |= (1 << COM0A1);        /* COM0A = 10: wyzeruj przy zgodności, ustaw w zerze */
    }
}

#elif defined(__XC8)    /* ===== PIC18F45K22: moduł CCP4 z Timerem 2 ========================== */
#include <xc.h>

#define PWM_OKRES   1000U               /* 4 * (PR2 + 1) */

static void pwm_init(void)
{
    CCPTMRS1bits.C4TSEL = 0;            /* CCP4 w trybie PWM współpracuje z Timerem 2 */
    PR2 = 250 - 1;                      /* okres: 250 * 4 * 16 / 16 MHz = 1 ms */
    CCPR4L = 0;
    CCP4CON = 0x0C;                     /* CCP4M = 1100: PWM */
    T2CON = 0x06;                       /* preskaler 16, Timer 2 włączony */
    TRISDbits.TRISD1 = 0;               /* RD1 (CCP4) jako wyjście */
}

static void pwm_ustaw(uint16_t nastawa)
{
    CCP4CON = (uint8_t)(0x0CU | ((nastawa & 0x03U) << 4));      /* dwa młodsze bity: DC4B */
    CCPR4L = (uint8_t)(nastawa >> 2);                           /* osiem starszych bitów */
}

#else                   /* ===== Blue Pill: TIM2, kanał 1 ===================================== */
#include "stm32f103xb.h"

#define PWM_OKRES   1000U

static void pwm_init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    GPIOA->CRL = (GPIOA->CRL & ~0xFUL) | 0xAUL; /* PA0: wyjście funkcji alternatywnej, 2 MHz */
    TIM2->PSC = 8 - 1;                          /* 8 MHz / 8 = 1 MHz */
    TIM2->ARR = PWM_OKRES - 1U;                 /* okres 1000 zliczeń: 1 kHz */
    TIM2->CCR1 = 0;
    TIM2->CCMR1 = (6UL << TIM_CCMR1_OC1M_Pos)   /* OC1M = 110: PWM w trybie 1 */
                | TIM_CCMR1_OC1PE;              /* nastawa buforowana */
    TIM2->CCER = TIM_CCER_CC1E;                 /* podłącz kanał 1 do pinu */
    TIM2->EGR = TIM_EGR_UG;                     /* przepisz PSC i ARR do rejestrów roboczych */
    TIM2->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
}

static void pwm_ustaw(uint16_t nastawa)
{
    TIM2->CCR1 = nastawa;
}

#endif

static const uint8_t PROCENTY[] = { 0, 25, 50, 75, 100 };

int main(void)
{
    uint8_t i;
    uint16_t nastawa;

    start_init();
    pwm_init();
    for (i = 0; i < sizeof(PROCENTY); i++) {
        nastawa = pwm_z_procentow(PROCENTY[i], PWM_OKRES);
        pwm_ustaw(nastawa);
        wyslij_liczbe(PROCENTY[i]);
        wyslij_tekst("%: nastawa ");
        wyslij_liczbe(nastawa);
        wyslij_tekst(" z ");
        wyslij_liczbe(PWM_OKRES);
        wyslij_tekst("\r\n");
        czekaj_ms(POSTOJ_MS);
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
