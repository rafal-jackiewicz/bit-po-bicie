/* Rozdział 28: piny elementów dołączonych do zestawu startowego, osobno dla każdego układu.
     przycisk       zwiera pin do masy; pin jest wejściem z podciąganiem wbudowanym
     linie wyboru   cztery piny W0–W3: wiersze klawiatury (otwarty dren) albo cyfry wyświetlacza
     kolumny        cztery wejścia K0–K3 z podciąganiem wbudowanym
   Segmenty wyświetlacza są dołączone do linijki diod zestawu (funkcja pokaz_bajt).

                   STC8H8K64U   ATmega328P   PIC18F45K22   Blue Pill
     przycisk      P3.2         PC4          RB4           PB0
     linie wyboru  P0.0–P0.3    PB2–PB5      RA0–RA3       PB12–PB15
     kolumny       P0.4–P0.7    PC0–PC3      RB0–RB3       PB8–PB11

   Wszystkie makra przyjmują i zwracają maski 4-bitowe: bit n odpowiada linii Wn albo Kn. */
#ifndef PLYTKA_H
#define PLYTKA_H
#include <stdint.h>

#if defined(__SDCC)                 /* ---------------- STC8H8K64U ---------------- */
#include "stc8h.h"

/* P3.2: tryb quasi-dwukierunkowy (M1 = 0, M0 = 0) i jedynka w zatrzasku */
#define PRZYCISK_INIT()         do { P3M1 &= ~0x04; P3M0 &= ~0x04; P3 |= 0x04; } while (0)
#define PRZYCISK_WCISNIETY()    ((P3 & 0x04) == 0)

/* wiersze P0.0–P0.3: otwarty dren (1, 1); kolumny P0.4–P0.7: quasi-dwukierunkowe (0, 0) */
#define KLAWIATURA_INIT()       do { P0M1 = 0x0F; P0M0 = 0x0F; P0 = 0xFF; } while (0)
#define WIERSZE_AKTYWNE(m)      (P0 = 0xF0 | (uint8_t)(~(m) & 0x0F))    /* kolumny zawsze 1 */
#define KOLUMNY_WCISNIETE()     ((uint8_t)(~P0) >> 4)

/* cyfry P0.0–P0.3: wyjścia przeciwsobne (0, 1) */
#define CYFRY_INIT()            do { P0M1 = 0x00; P0M0 = 0x0F; P0 = 0xF0; } while (0)
#define CYFRY_WLACZ(m)          (P0 = 0xF0 | (m))

#elif defined(__AVR__)              /* ---------------- ATmega328P ---------------- */
#include <avr/io.h>

/* PC4: wejście (DDR = 0) z podciąganiem (PORT = 1) */
#define PRZYCISK_INIT()         do { DDRC &= ~0x10; PORTC |= 0x10; } while (0)
#define PRZYCISK_WCISNIETY()    ((PINC & 0x10) == 0)

/* wiersze PB2–PB5: w PORTB stale zera, linię uaktywnia jedynka w DDRB (wyjście w stanie 0),
   zero w DDRB zostawia ją w stanie wysokiej impedancji; kolumny PC0–PC3: wejścia z podciąganiem */
#define KLAWIATURA_INIT()       do { PORTB &= ~0x3C; DDRB &= ~0x3C; \
                                     DDRC &= ~0x0F; PORTC |= 0x0F; } while (0)
#define WIERSZE_AKTYWNE(m)      (DDRB = (DDRB & ~0x3C) | (uint8_t)((m) << 2))
#define KOLUMNY_WCISNIETE()     ((uint8_t)(~PINC) & 0x0F)

/* cyfry PB2–PB5: zwykłe wyjścia */
#define CYFRY_INIT()            do { PORTB &= ~0x3C; DDRB |= 0x3C; } while (0)
#define CYFRY_WLACZ(m)          (PORTB = (PORTB & ~0x3C) | (uint8_t)((m) << 2))

#elif defined(__XC8)                /* ---------------- PIC18F45K22 ---------------- */
#include <xc.h>

/* RB4: pin cyfrowy, wejście, podciąganie (bit w WPUB i wspólne zezwolenie RBPU = 0) */
#define PRZYCISK_INIT()         do { ANSELB &= ~0x10; TRISB |= 0x10; WPUB |= 0x10; \
                                     INTCON2bits.RBPU = 0; } while (0)
#define PRZYCISK_WCISNIETY()    ((PORTB & 0x10) == 0)

/* wiersze RA0–RA3: w LATA stale zera, linię uaktywnia zero w TRISA (wyjście w stanie 0),
   jedynka w TRISA zostawia ją w stanie wysokiej impedancji; kolumny RB0–RB3 z podciąganiem */
#define KLAWIATURA_INIT()       do { ANSELA &= ~0x0F; LATA &= ~0x0F; TRISA |= 0x0F; \
                                     ANSELB &= ~0x0F; TRISB |= 0x0F; WPUB |= 0x0F; \
                                     INTCON2bits.RBPU = 0; } while (0)
#define WIERSZE_AKTYWNE(m)      (TRISA = (TRISA | 0x0F) & (uint8_t)~(m))
#define KOLUMNY_WCISNIETE()     ((uint8_t)(~PORTB) & 0x0F)

/* cyfry RA0–RA3: zwykłe wyjścia */
#define CYFRY_INIT()            do { ANSELA &= ~0x0F; LATA &= ~0x0F; TRISA &= ~0x0F; } while (0)
#define CYFRY_WLACZ(m)          (LATA = (LATA & 0xF0) | (m))

#else                               /* ---------------- Blue Pill ---------------- */
#include "stm32f103xb.h"

/* PB0: pole 1000 w CRL (wejście z rezystorem), jedynka w ODR wybiera podciąganie do zasilania */
#define PRZYCISK_INIT()         do { RCC->APB2ENR |= RCC_APB2ENR_IOPBEN; \
                                     GPIOB->CRL = (GPIOB->CRL & ~0xFUL) | 0x8; \
                                     GPIOB->BSRR = 0x0001; } while (0)
#define PRZYCISK_WCISNIETY()    ((GPIOB->IDR & 0x0001) == 0)

/* wiersze PB12–PB15: pole 0110 (wyjście 2 MHz, otwarty dren);
   kolumny PB8–PB11: pole 1000 (wejście z rezystorem) i jedynki w ODR */
#define KLAWIATURA_INIT()       do { RCC->APB2ENR |= RCC_APB2ENR_IOPBEN; \
                                     GPIOB->CRH = 0x66668888; \
                                     GPIOB->BSRR = 0xFF00; } while (0)
#define WIERSZE_AKTYWNE(m)      (GPIOB->BSRR = ((uint32_t)(m) << 28) | \
                                               ((~(uint32_t)(m) & 0xF) << 12))
#define KOLUMNY_WCISNIETE()     ((uint8_t)((~GPIOB->IDR >> 8) & 0x0F))

/* cyfry PB12–PB15: pole 0010 (wyjście 2 MHz, przeciwsobne) */
#define CYFRY_INIT()            do { RCC->APB2ENR |= RCC_APB2ENR_IOPBEN; \
                                     GPIOB->CRH = (GPIOB->CRH & 0x0000FFFFUL) | 0x22220000UL; \
                                     GPIOB->BRR = 0xF000; } while (0)
#define CYFRY_WLACZ(m)          (GPIOB->BSRR = 0xF0000000UL | ((uint32_t)(m) << 12))
#endif

#endif
