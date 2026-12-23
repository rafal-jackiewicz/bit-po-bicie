/* Sekcja krytyczna dla czterech rodzin (rozdział 17.6).
   SEKCJA_START zapamiętuje, czy przerwania były włączone, i wyłącza je.
   SEKCJA_KONIEC przywraca stan zapamiętany, a nie włącza przerwań bezwarunkowo:
   dzięki temu sekcje można zagnieżdżać i wywoływać z kodu, w którym przerwania są wyłączone.

       sekcja_t s;
       SEKCJA_START(s);
       ... krótki fragment, którego przerwanie nie może przedzielić ...
       SEKCJA_KONIEC(s);                                                                      */
#ifndef SEKCJA_H
#define SEKCJA_H
#include <stdint.h>

#if defined(__SDCC)                                 /* --- 8051: bit EA w rejestrze IE --- */
#include <8051.h>
typedef uint8_t sekcja_t;
#define SEKCJA_START(s)         do { (s) = EA; EA = 0; } while (0)
#define SEKCJA_KONIEC(s)        do { EA = (s); } while (0)
#define PRZERWANIA_WLACZ()      (EA = 1)
#define PRZERWANIA_WYLACZ()     (EA = 0)

#elif defined(__AVR__)                              /* --- AVR: bit I w rejestrze SREG --- */
#include <avr/io.h>
#include <avr/interrupt.h>
typedef uint8_t sekcja_t;
#define SEKCJA_START(s)         do { (s) = SREG; cli(); } while (0)
#define SEKCJA_KONIEC(s)        do { SREG = (s); } while (0)
#define PRZERWANIA_WLACZ()      sei()
#define PRZERWANIA_WYLACZ()     cli()

#elif defined(__XC8)                                /* --- PIC18: bit GIE w rejestrze INTCON --- */
#include <xc.h>
typedef uint8_t sekcja_t;
#define SEKCJA_START(s)         do { (s) = INTCONbits.GIE; INTCONbits.GIE = 0; } while (0)
#define SEKCJA_KONIEC(s)        do { if (s) { INTCONbits.GIE = 1; } } while (0)
#define PRZERWANIA_WLACZ()      (INTCONbits.GIE = 1)
#define PRZERWANIA_WYLACZ()     (INTCONbits.GIE = 0)

#else                                               /* --- Cortex-M: rejestr PRIMASK --- */
#include "stm32f103xb.h"
typedef uint32_t sekcja_t;
#define SEKCJA_START(s)         do { (s) = __get_PRIMASK(); __disable_irq(); } while (0)
#define SEKCJA_KONIEC(s)        do { __set_PRIMASK(s); } while (0)
#define PRZERWANIA_WLACZ()      __enable_irq()
#define PRZERWANIA_WYLACZ()     __disable_irq()
#endif

#endif
