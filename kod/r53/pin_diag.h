/* Rozdział 53.1: pin diagnostyczny – dioda 0 linijki zestawu startowego.
   Jedna instrukcja ustawia pin, jedna go zeruje; start_init() ustawił go już jako wyjście. */
#ifndef PIN_DIAG_H
#define PIN_DIAG_H

#if defined(__SDCC)                                     /* STC8H8K64U: P2.0 */
#include "stc8h.h"
#define PIN_DIAG_1()        (P2_0 = 1)
#define PIN_DIAG_0()        (P2_0 = 0)
#elif defined(__AVR__)                                  /* ATmega328P: PB0 */
#include <avr/io.h>
#define PIN_DIAG_1()        (PORTB |= 0x01)
#define PIN_DIAG_0()        (PORTB &= (uint8_t)~0x01)
#elif defined(__XC8)                                    /* PIC18F45K22: RD0 */
#include <xc.h>
#define PIN_DIAG_1()        (LATDbits.LATD0 = 1)
#define PIN_DIAG_0()        (LATDbits.LATD0 = 0)
#else                                                   /* Blue Pill: PA0 */
#include "stm32f103xb.h"
#define PIN_DIAG_1()        (GPIOA->BSRR = 0x00000001UL)
#define PIN_DIAG_0()        (GPIOA->BSRR = 0x00010000UL)
#endif

#endif
