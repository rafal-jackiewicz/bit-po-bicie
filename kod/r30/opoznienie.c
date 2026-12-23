/* Rozdział 30.11: opóźnienie programowe a sprzętowe pod obciążeniem przerwaniami.
   Mierzymy stoperem (Timer 1) dwa sposoby odczekania 10 ms:
     petla – czekaj_ms(10) z zestawu startowego, czyli pętla licząca takty procesora,
     timer – dziesięć przepełnień timera sprawdzanych przez flagę.
   Każdy sposób raz bez przerwań i raz z przerwaniem 10 kHz, którego obsługa trwa
   kilkadziesiąt taktów. Program tylko dla ATmega328P i PIC18F45K22. */
#include <stdint.h>
#include "start.h"

static volatile uint32_t praca;         /* zajęcie dla procedury obsługi przerwania */

#if defined(__AVR__)    /* ===== ATmega328P ==================================================== */
#include <avr/io.h>
#include <avr/interrupt.h>

#define US_NA_ZLICZENIE     4U          /* stoper: 16 MHz / 64 = 250 kHz */

ISR(TIMER2_COMPA_vect)                  /* przerwanie zakłócające: 16 MHz / 8 / 200 = 10 kHz */
{
    praca += 3;
}

static void zaklocenie(uint8_t wlacz)
{
    TCCR2A = (1 << WGM21);              /* Timer 2 w trybie CTC */
    OCR2A = 199;
    TIMSK2 = wlacz ? (1 << OCIE2A) : 0;
    TCCR2B = (1 << CS21);               /* preskaler 8 (w Timerze 2 kod 010) */
    sei();
}

static void czekaj_timerem_10ms(void)   /* Timer 0: 16 MHz / 64 / 250 = 1 kHz */
{
    uint8_t ms;

    TCCR0A = (1 << WGM01);
    OCR0A = 249;
    TCNT0 = 0;
    TIFR0 = (1 << OCF0A);               /* skasuj flagę zapisem jedynki (-> 29.9) */
    TCCR0B = (1 << CS01) | (1 << CS00); /* preskaler 64, start */
    for (ms = 0; ms < 10; ms++) {
        while (!(TIFR0 & (1 << OCF0A))) {
        }
        TIFR0 = (1 << OCF0A);
    }
    TCCR0B = 0;
}

static void stoper_start(void)
{
    TCCR1A = 0;
    TCNT1 = 0;
    TCCR1B = (1 << CS11) | (1 << CS10); /* preskaler 64 */
}

static uint16_t stoper_stop(void)
{
    uint16_t t = TCNT1;
    TCCR1B = 0;
    return t;
}

#elif defined(__XC8)    /* ===== PIC18F45K22 =================================================== */
#include <xc.h>

#define US_NA_ZLICZENIE     2U          /* stoper: 4 MHz / 8 = 500 kHz */

void __interrupt() obsluga(void)        /* przerwanie zakłócające: 4 MHz / 4 / 100 = 10 kHz */
{
    if (PIR1bits.TMR2IF) {
        PIR1bits.TMR2IF = 0;
        praca += 3;
    }
}

static void zaklocenie(uint8_t wlacz)
{
    PR2 = 99;
    T2CON = 0x05;                       /* preskaler 4, postskaler 1, start */
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = wlacz ? 1 : 0;
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
}

static void czekaj_timerem_10ms(void)   /* Timer 0, 16 bitów: 4 MHz / 4 = 1 MHz, 10 000 zliczeń */
{
    T0CON = 0x01;                       /* zatrzymany, 16 bitów, zegar Fosc/4, preskaler 4 */
    TMR0H = (uint8_t)((65536UL - 10000UL) >> 8);    /* najpierw starszy bajt: czeka w buforze */
    TMR0L = (uint8_t)((65536UL - 10000UL) & 0xFFU); /* zapis młodszego wpisuje oba naraz */
    INTCONbits.TMR0IF = 0;
    T0CONbits.TMR0ON = 1;
    while (!INTCONbits.TMR0IF) {
    }
    T0CONbits.TMR0ON = 0;
}

static void stoper_start(void)
{
    T1CON = 0x32;                       /* Timer 1: zegar Fosc/4, preskaler 8, tryb RD16 */
    TMR1H = 0;
    TMR1L = 0;
    T1CONbits.TMR1ON = 1;
}

static uint16_t stoper_stop(void)
{
    uint8_t mlodszy;

    T1CONbits.TMR1ON = 0;
    mlodszy = TMR1L;
    return (uint16_t)(((uint16_t)TMR1H << 8) | mlodszy);
}

#else
#error "opoznienie.c: tylko ATmega328P i PIC18F45K22"
#endif

static void wyslij_liczbe(uint16_t x)   /* liczba dziesiętnie, bez zer wiodących */
{
    char cyfry[5];
    uint8_t n = 0;

    do {
        cyfry[n++] = (char)('0' + (uint8_t)(x % 10U));
        x /= 10U;
    } while (x != 0);
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

static void wypisz(const char *nazwa, uint16_t zliczenia)
{
    wyslij_tekst(nazwa);
    wyslij_liczbe((uint16_t)(zliczenia * US_NA_ZLICZENIE));
    wyslij_tekst(" us\r\n");
}

int main(void)
{
    uint16_t t;
    uint8_t z;

    start_init();
    for (z = 0; z < 2; z++) {
        zaklocenie(z);
        wyslij_tekst(z ? "z przerwaniem 10 kHz\r\n" : "bez przerwan\r\n");

        stoper_start();
        czekaj_ms(10);
        t = stoper_stop();
        wypisz("  petla: ", t);

        stoper_start();
        czekaj_timerem_10ms();
        t = stoper_stop();
        wypisz("  timer: ", t);
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
