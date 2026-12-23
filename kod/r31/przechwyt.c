/* Rozdział 31.7–31.11: pomiar okresu przez przechwytywanie na czterech rodzinach.
   Licznik 16-bitowy biegnie swobodnie z częstotliwością 2 MHz. Każde zbocze narastające
   przechwytuje jego stan; procedura obsługi liczy różnicę dwóch kolejnych stanów,
   a pętla główna przelicza ją na częstotliwość.

                     STC8H8K64U      ATmega328P     PIC18F45K22    Blue Pill
     wejście         P1.0 (PWM1P)    PB0 (ICP1)     RC2 (CCP1)     PB6 (TIM4_CH1)
     sygnał próbny   P3.5 (T0CLKO)   ten sam pin    ten sam pin    PB7 (TIM4_CH2)

   Sygnał próbny ma 1 kHz. Na ATmega i PIC18 program wytwarza go na pinie wejścia, który
   ustawia jako wyjście: zapis do portu wyzwala przechwycenie i nie trzeba nic łączyć.
   Na STC8H i Blue Pill trzeba połączyć przewodem pin sygnału próbnego z wejściem. */
#include <stdint.h>
#include "start.h"
#include "sekcja.h"
#include "pomiar.h"

#define F_LICZNIKA  2000000UL           /* licznik przechwytywania: 0,5 us na zliczenie */
#define ILE         6                   /* tyle pomiarów wypisujemy */

static volatile uint16_t poprzedni;     /* stan licznika przy poprzednim zboczu */
static volatile uint16_t okres;         /* ostatni zmierzony okres w zliczeniach */
static volatile uint8_t zbocza;         /* liczba zboczy od startu */

static void zbocze(uint16_t stan)       /* wywoływana z procedury obsługi przechwycenia */
{
    okres = odstep16(stan, poprzedni);
    poprzedni = stan;
    zbocza++;
}

#if defined(__SDCC)     /* ===== STC8H8K64U: kanał 1 modułu PWMA ============================== */
#include "stc8h.h"

static void przechwyt_init(void)
{
    P_SW2 |= EAXFR;                     /* rejestry PWMA leżą w obszarze rozszerzonym */
    P1M1 |= 0x01;                       /* P1.0: wejście o wysokiej impedancji */
    P1M0 &= ~0x01;
    PWMA_PSCRH = 0;
    PWMA_PSCRL = 12 - 1;                /* 24 MHz / 12 = 2 MHz */
    PWMA_ARRH = 0xFF;                   /* licznik biegnie przez cały zakres */
    PWMA_ARRL = 0xFF;
    PWMA_CCMR1 = 0x01;                  /* CC1S = 01: kanał 1 jest wejściem z pinu PWM1P */
    PWMA_CCER1 = 0x01;                  /* CC1E = 1, CC1P = 0: przechwytuj zbocze narastające */
    PWMA_IER = 0x02;                    /* CC1IE: przerwanie od przechwycenia */
    PWMA_CR1 = 0x01;                    /* CEN: start */

    P3M1 &= ~0x20;                      /* sygnał próbny: wyjście zegarowe Timera 0 na P3.5 */
    P3M0 |= 0x20;
    TR0 = 0;
    TMOD &= 0xF0;
    AUXR |= 0x80;                       /* 1T: 24 MHz / 12 000 = 2 kHz; pin zmienia się 2000 razy */
    TL0 = (uint8_t)((65536UL - 12000UL) & 0xFFU);       /* na sekundę, czyli daje 1 kHz */
    TH0 = (uint8_t)((65536UL - 12000UL) >> 8);
    INTCLKO |= 0x01;
    TR0 = 1;
}

void pwma_obsluga(void) __interrupt(26)         /* wektor 26: wszystkie zdarzenia PWMA */
{
    if (PWMA_SR1 & 0x02) {              /* CC1IF */
        uint8_t starszy = PWMA_CCR1H;
        zbocze((uint16_t)(((uint16_t)starszy << 8) | PWMA_CCR1L));
        PWMA_SR1 &= ~0x02;              /* tak kasuje flagę przykład producenta */
    }
}

#elif defined(__AVR__)  /* ===== ATmega328P: Input Capture Timera 1 =========================== */
#include <avr/io.h>
#include <avr/interrupt.h>

static void przechwyt_init(void)
{
    TCCR1A = 0;                         /* tryb zwykły: licznik biegnie 0..65535 */
    TCCR1B = (1 << ICES1) | (1 << CS11);        /* zbocze narastające; preskaler 8: 2 MHz */
    TIFR1 = (1 << ICF1);                /* skasuj flagę zapisem jedynki */
    TIMSK1 = (1 << ICIE1);              /* przerwanie od przechwycenia */

    DDRB |= (1 << DDB0);                /* sygnał próbny: PB0 jako wyjście, a Timer 0 */
    OCR0A = 124;                        /* zgłasza przerwanie 2 kHz (16 MHz / 64 / 125) */
    TCCR0A = (1 << WGM01);
    TIMSK0 = (1 << OCIE0A);
    TCCR0B = (1 << CS01) | (1 << CS00);
}

ISR(TIMER0_COMPA_vect)
{
    PINB = (1 << PINB0);                /* zapis jedynki do PINB odwraca pin (-> 28.6) */
}

ISR(TIMER1_CAPT_vect)                   /* flagę ICF1 kasuje sprzęt */
{
    zbocze(ICR1);
}

#elif defined(__XC8)    /* ===== PIC18F45K22: moduł CCP1 w trybie Capture, Timer 1 ============ */
#include <xc.h>

static void przechwyt_init(void)
{
    ANSELCbits.ANSC2 = 0;               /* RC2 (CCP1) jako pin cyfrowy (-> 28.7) */
    T1CON = 0x13;                       /* Timer 1: Fosc/4, preskaler 2 (2 MHz), tryb RD16 */
    CCPTMRS0bits.C1TSEL = 0;            /* CCP1 współpracuje z Timerem 1 */
    CCP1CON = 0x05;                     /* tryb Capture: każde zbocze narastające */
    PIR1bits.CCP1IF = 0;
    PIE1bits.CCP1IE = 1;

    LATCbits.LATC2 = 0;                 /* sygnał próbny: RC2 jako wyjście, a Timer 2 */
    TRISCbits.TRISC2 = 0;               /* zgłasza przerwanie 2 kHz (4 MHz / 4 / 125 / 4) */
    PR2 = 124;
    T2CON = 0x1D;                       /* postskaler 4, start, preskaler 4 */
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 1;
    INTCONbits.PEIE = 1;
}

void __interrupt() obsluga(void)
{
    if (PIR1bits.CCP1IF) {
        uint8_t mlodszy = CCPR1L;
        zbocze((uint16_t)(((uint16_t)CCPR1H << 8) | mlodszy));
        PIR1bits.CCP1IF = 0;            /* flagę kasuje program */
    }
    if (PIR1bits.TMR2IF) {
        PIR1bits.TMR2IF = 0;
        LATCbits.LATC2 ^= 1;
    }
}

#else                   /* ===== Blue Pill: TIM4, kanał 1 przechwytuje, kanał 2 generuje ====== */
#include "stm32f103xb.h"

#define POL_OKRESU  1000U               /* 1000 zliczeń po 0,5 us = 500 us */

static void przechwyt_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;
    GPIOB->CRL = (GPIOB->CRL & ~0xFF000000UL) | 0xA4000000UL;   /* PB7: wyjście funkcji, */
                                                                /* PB6: wejście pływające */
    TIM4->PSC = 4 - 1;                  /* 8 MHz / 4 = 2 MHz */
    TIM4->ARR = 0xFFFF;                 /* licznik biegnie przez cały zakres */
    TIM4->CCMR1 = (1UL << TIM_CCMR1_CC1S_Pos)           /* CC1S = 01: kanał 1 wejściem z TI1 */
                | (3UL << TIM_CCMR1_OC2M_Pos);          /* kanał 2: odwracaj wyjście */
    TIM4->CCR2 = POL_OKRESU;
    TIM4->CCER = TIM_CCER_CC1E | TIM_CCER_CC2E;         /* CC1P = 0: zbocze narastające */
    TIM4->EGR = TIM_EGR_UG;
    TIM4->SR = 0;
    TIM4->DIER = TIM_DIER_CC1IE | TIM_DIER_CC2IE;
    NVIC_EnableIRQ(TIM4_IRQn);
    TIM4->CR1 = TIM_CR1_CEN;
}

void TIM4_IRQHandler(void)
{
    uint32_t flagi = TIM4->SR;

    if (flagi & TIM_SR_CC1IF) {
        zbocze((uint16_t)TIM4->CCR1);   /* odczyt CCR1 kasuje flagę CC1IF */
    }
    if (flagi & TIM_SR_CC2IF) {
        TIM4->SR = ~TIM_SR_CC2IF;
        TIM4->CCR2 = (uint16_t)(TIM4->CCR2 + POL_OKRESU);   /* następna zmiana za pół okresu */
    }
}

#endif

static void wyslij_liczbe(uint32_t x)   /* liczba dziesiętnie, bez zer wiodących */
{
    char cyfry[10];
    uint8_t n = 0;

    do {
        cyfry[n++] = (char)('0' + (uint8_t)(x % 10UL));
        x /= 10UL;
    } while (x != 0);
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

int main(void)
{
    uint8_t widziane, teraz, wypisane = 0;
    uint16_t t;
    uint32_t f;
    sekcja_t s;

    start_init();
    przechwyt_init();
    PRZERWANIA_WLACZ();

    widziane = 0;
    while (wypisane < ILE) {
        SEKCJA_START(s);                /* okres ma dwa bajty (-> 17.4) */
        teraz = zbocza;
        t = okres;
        SEKCJA_KONIEC(s);
        if ((uint8_t)(teraz - widziane) >= 100) {       /* co setne zbocze */
            widziane = teraz;
            f = czestotliwosc_x10(F_LICZNIKA, t, 1);
            wyslij_liczbe(t);
            wyslij_tekst(" zliczen, ");
            wyslij_liczbe(f / 10UL);
            wyslij_znak(',');
            wyslij_znak((char)('0' + (uint8_t)(f % 10UL)));
            wyslij_tekst(" Hz\r\n");
            wypisane++;
        }
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
