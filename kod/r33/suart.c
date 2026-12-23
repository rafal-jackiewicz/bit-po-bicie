/* Rozdział 33.11: UART programowy 2400 b/s na przerwaniu timera, w pętli zwrotnej.
   Timer zgłasza przerwanie 7200 razy na sekundę, czyli trzy razy na bit. Nadajnik wystawia
   bity na pin, a odbiornik czyta ten sam pin, więc do próby nie trzeba nic łączyć.
   Odebrany tekst program wypisuje przez sprzętowy UART zestawu.

                 STC8H8K64U     ATmega328P     PIC18F45K22     Blue Pill
     pin         P2.0           PB0            RD0             PA0
     timer       Timer 0        Timer 2        Timer 2         TIM2                      */
#include <stdint.h>
#include "start.h"
#include "sekcja.h"
#include "predkosc.h"
#include "suart.h"

#define SUART_PREDKOSC  2400UL
#define F_PROBEK        (3UL * SUART_PREDKOSC)  /* 7200 przerwań na sekundę */

static volatile suart_nad_t nadajnik;
static suart_odb_t odbiornik;
static volatile uint8_t odebrany;       /* ostatni odebrany bajt */
static volatile uint8_t jest_bajt;      /* 1 = w 'odebrany' czeka nowy bajt */
static volatile uint8_t bledy_ramki;

static void pin_ustaw(uint8_t poziom);  /* część sprzętowa */
static uint8_t pin_czytaj(void);

static void suart_przerwanie(void)      /* wołana z procedury obsługi timera */
{
    static uint8_t faza;
    uint8_t bajt, wynik;

    wynik = suart_odb_krok(&odbiornik, pin_czytaj(), &bajt);    /* najpierw próbka, */
    if (wynik == SUART_BAJT) {
        odebrany = bajt;
        jest_bajt = 1;
    } else if (wynik == SUART_BLAD_RAMKI) {
        bledy_ramki++;
    }
    if (++faza == 3) {                                          /* potem, co trzeci raz, */
        faza = 0;                                               /* nowy bit nadajnika */
        pin_ustaw(suart_nad_krok((suart_nad_t *)&nadajnik));
    }
}

#if defined(__SDCC)     /* ===== STC8H8K64U: Timer 0, 16 bitów z przeładowaniem, 1T =========== */
#include "stc8h.h"

#define N_TIMERA    UART_PODZIAL(24000000UL, 1UL, F_PROBEK)     /* 3333 takty */
__sbit __at (0xA0) LINIA;               /* P2.0 */

static void pin_ustaw(uint8_t poziom)
{
    LINIA = poziom;
}

static uint8_t pin_czytaj(void)
{
    return LINIA;
}

static void suart_init(void)
{
    LINIA = 1;                          /* spoczynek: stan wysoki */
    TR0 = 0;
    TMOD &= 0xF0;                       /* Timer 0: tryb 0 */
    AUXR |= 0x80;                       /* taktowanie 1T */
    TL0 = (uint8_t)((65536UL - N_TIMERA) & 0xFFU);
    TH0 = (uint8_t)((65536UL - N_TIMERA) >> 8);
    ET0 = 1;
    TR0 = 1;
}

void timer0_obsluga(void) __interrupt(1)
{
    suart_przerwanie();
}

#elif defined(__AVR__)  /* ===== ATmega328P: Timer 2 w trybie CTC ============================= */
#include <avr/io.h>
#include <avr/interrupt.h>

#define N_TIMERA    UART_PODZIAL(16000000UL, 32UL, F_PROBEK)    /* preskaler 32: 69 zliczeń */

static void pin_ustaw(uint8_t poziom)
{
    if (poziom) {
        PORTB |= (1 << PORTB0);
    } else {
        PORTB &= (uint8_t)~(1 << PORTB0);
    }
}

static uint8_t pin_czytaj(void)
{
    return (uint8_t)((PINB >> PINB0) & 1U);
}

static void suart_init(void)
{
    PORTB |= (1 << PORTB0);
    DDRB |= (1 << DDB0);
    OCR2A = (uint8_t)(N_TIMERA - 1UL);
    TCCR2A = (1 << WGM21);              /* CTC */
    TIMSK2 = (1 << OCIE2A);
    TCCR2B = (1 << CS21) | (1 << CS20); /* preskaler 32 */
}

ISR(TIMER2_COMPA_vect)
{
    suart_przerwanie();
}

#elif defined(__XC8)    /* ===== PIC18F45K22: Timer 2 ========================================= */
#include <xc.h>

#define N_TIMERA    UART_PODZIAL(4000000UL, 4UL, F_PROBEK)      /* preskaler 4: 139 zliczeń */

static void pin_ustaw(uint8_t poziom)
{
    LATDbits.LATD0 = poziom;
}

static uint8_t pin_czytaj(void)
{
    return PORTDbits.RD0;
}

static void suart_init(void)
{
    LATDbits.LATD0 = 1;
    PR2 = (uint8_t)(N_TIMERA - 1UL);
    T2CON = 0x05;                       /* preskaler 4, postskaler 1, Timer 2 włączony */
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 1;
    INTCONbits.PEIE = 1;
}

void __interrupt() obsluga(void)
{
    if (PIR1bits.TMR2IF) {
        PIR1bits.TMR2IF = 0;
        suart_przerwanie();
    }
}

#else                   /* ===== Blue Pill: TIM2 ============================================== */
#include "stm32f103xb.h"

#define N_TIMERA    UART_PODZIAL(8000000UL, 1UL, F_PROBEK)      /* 1111 taktów */

static void pin_ustaw(uint8_t poziom)
{
    GPIOA->BSRR = poziom ? GPIO_BSRR_BS0 : GPIO_BSRR_BR0;
}

static uint8_t pin_czytaj(void)
{
    return (uint8_t)(GPIOA->IDR & 1U);
}

static void suart_init(void)
{
    GPIOA->BSRR = GPIO_BSRR_BS0;
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    TIM2->PSC = 0;
    TIM2->ARR = N_TIMERA - 1UL;
    TIM2->EGR = TIM_EGR_UG;
    TIM2->SR = 0;
    TIM2->DIER = TIM_DIER_UIE;
    NVIC_EnableIRQ(TIM2_IRQn);
    TIM2->CR1 = TIM_CR1_CEN;
}

void TIM2_IRQHandler(void)
{
    TIM2->SR = ~TIM_SR_UIF;
    suart_przerwanie();
}

#endif

static uint8_t nadajnik_wolny(void)
{
    sekcja_t s;
    uint8_t wolny;

    SEKCJA_START(s);
    wolny = (uint8_t)(nadajnik.ile == 0);
    SEKCJA_KONIEC(s);
    return wolny;
}

static const char TEKST[] = "UART 2400";

int main(void)
{
    uint8_t i;
    sekcja_t s;

    start_init();
    suart_init();
    PRZERWANIA_WLACZ();
    wyslij_tekst("odebrano: ");
    for (i = 0; TEKST[i] != 0; i++) {
        while (!nadajnik_wolny()) {
        }
        SEKCJA_START(s);                /* struktura wspólna z przerwaniem (-> 17.4) */
        suart_nadaj((suart_nad_t *)&nadajnik, (uint8_t)TEKST[i]);
        jest_bajt = 0;
        SEKCJA_KONIEC(s);
        while (!jest_bajt) {            /* odbiornik kończy ramkę w połowie bitu stopu */
        }
        wyslij_znak((char)odebrany);
    }
    wyslij_tekst("\r\nbledy ramki: ");
    wyslij_znak((char)('0' + bledy_ramki));
    wyslij_tekst("\r\nkoniec\r\n");
    while (1) {
    }
}
