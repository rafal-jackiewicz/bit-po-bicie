/* Rozdział 53.1: dwa narzędzia pomiaru czasu dla czterech rodzin.
     stoper  – wolny timer sprzętowy, zerowany przed mierzonym odcinkiem i czytany po nim
               (ten sam co w rozdziale 27.7); wynik w jednostkach STOPER_JEDNOSTKA
     pin     – dioda 0 linijki (pin_diag.h): stan wysoki na czas mierzonego odcinka;
               szerokość impulsu mierzy oscyloskop, analizator stanów albo symulator
   Żadne z nich nie korzysta z przerwań. Zakres stopera:
     STC8H8K64U   Timer 0, zegar / 12        65 536 cykli po 0,5 us  = 32,8 ms  (przy 24 MHz)
     ATmega328P   Timer 1, bez preskalera    65 536 taktów           =  4,1 ms  (przy 16 MHz)
     PIC18F45K22  Timer 1, Fosc / 4          65 536 cykli po 0,25 us = 16,4 ms  (przy 16 MHz)
     Blue Pill    SysTick, 24 bity           16 777 216 taktów       =  2,1 s   (przy 8 MHz)  */
#ifndef STOPER_H
#define STOPER_H
#include <stdint.h>
#include "pin_diag.h"

#if defined(__SDCC)                                     /* STC8H8K64U */
#include "stc8h.h"
#define STOPER_JEDNOSTKA    "cykl maszynowy (12 taktow zegara)"
#define STOPER_START()      do { TR0 = 0; TH0 = 0; TL0 = 0; TR0 = 1; } while (0)
#define STOPER_STOP()       (TR0 = 0)

static void stoper_init(void)
{
    TMOD = (TMOD & 0xF0) | 0x01;        /* Timer 0: tryb 1, licznik 16-bitowy, zegar / 12 */
}

static uint32_t stoper_wynik(void)
{
    return ((uint16_t)TH0 << 8) | TL0;  /* timer stoi, więc bajty są spójne */
}

#elif defined(__AVR__)                                  /* ATmega328P */
#include <avr/io.h>
#define STOPER_JEDNOSTKA    "takt zegara"
#define STOPER_START()      do { TCNT1 = 0; TCCR1B = 0x01; } while (0)
#define STOPER_STOP()       do { stoper_t = TCNT1; TCCR1B = 0x00; } while (0)

static uint16_t stoper_t;               /* stan licznika zapisany w chwili zatrzymania */

static void stoper_init(void)
{
    TCCR1A = 0x00;                      /* Timer 1: tryb zwykły; zegar włącza STOPER_START */
    TCCR1B = 0x00;
}

static uint32_t stoper_wynik(void)
{
    return stoper_t;
}

#elif defined(__XC8)                                    /* PIC18F45K22 */
#include <xc.h>
#define STOPER_JEDNOSTKA    "cykl rozkazowy (4 takty zegara)"
#define STOPER_START()      do { T1CONbits.TMR1ON = 0; TMR1H = 0; TMR1L = 0; \
                                 T1CONbits.TMR1ON = 1; } while (0)
#define STOPER_STOP()       (T1CONbits.TMR1ON = 0)

static void stoper_init(void)
{
    T1CON = 0x02;                       /* Timer 1: zegar Fosc/4, dostęp 16-bitowy, zatrzymany */
}

static uint32_t stoper_wynik(void)
{
    uint8_t l = TMR1L;                  /* odczyt młodszego bajtu zatrzaskuje starszy */

    return ((uint16_t)TMR1H << 8) | l;
}

#else                                                   /* Blue Pill */
#include "stm32f103xb.h"
#define STOPER_JEDNOSTKA    "takt zegara"
#define STOPER_START()      (stoper_t0 = SysTick->VAL)
#define STOPER_STOP()       (stoper_t0 = (stoper_t0 - SysTick->VAL) & 0xFFFFFFUL)

static uint32_t stoper_t0;

static void stoper_init(void)
{
    SysTick->LOAD = 0xFFFFFF;           /* SysTick liczy w dół takty zegara rdzenia; okres 2^24 */
    SysTick->VAL = 0;                   /* po tej zmianie czekaj_ms() przestaje odmierzać 1 ms */
}

static uint32_t stoper_wynik(void)
{
    return stoper_t0;
}
#endif

#endif
