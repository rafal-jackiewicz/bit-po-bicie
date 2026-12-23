/* Rozdział 51.5: warstwa sprzętowa miernika częstotliwości. Jeden interfejs, pięć implementacji:
       sprzet/stc8h.c, sprzet/atmega328p.c, sprzet/pic18f45k22.c, sprzet/bluepill.c
       sprzet/model.c  – generator sygnału i oba liczniki zamiast sprzętu (próby w symulatorach)
   Mierzony sygnał wchodzi na dwa połączone piny: wejście zegarowe licznika zboczy i wejście
   przechwytywania licznika czasu. Oba liczniki są 16-bitowe i biegną bez przerwy; do 32 bitów
   rozszerza je program (miernik.h), który odczytuje je co 1 ms. */
#ifndef SPRZET_H
#define SPRZET_H
#include <stdint.h>

void sprzet_init(void);                 /* liczniki, wyświetlacz, przerwanie 1 ms */
uint16_t sprzet_licznik_zboczy(void);   /* stan licznika zboczy sygnału */
uint16_t sprzet_licznik_czasu(void);    /* stan licznika czasu (2 MHz) */
void sprzet_przechwyt(uint8_t wlacz);   /* przerwanie przy każdym zboczu: włącz albo wyłącz */
void sprzet_segmenty(uint8_t kod);      /* bit 0 = segment a, ..., bit 6 = g, bit 7 = kropka */
void sprzet_cyfra(uint8_t maska);       /* bit n włącza cyfrę n; 0 gasi wszystkie */
void sprzet_przedrostek(uint8_t p);     /* diody: 0 – Hz, 1 – kHz, 2 – MHz */

/* Te dwie funkcje pisze program, a wywołuje warstwa sprzętowa z procedur obsługi przerwań: */
void tyk_przerwanie(void);              /* co 1 ms */
void miernik_zbocze(uint16_t przechwyt);        /* stan licznika czasu w chwili zbocza */

#if defined(__SDCC) && !defined(SPRZET_MODEL)
/* SDCC wymaga, żeby deklaracje procedur obsługi przerwań widział plik z funkcją main() */
#include "tyk.h"                        /* przerwanie 1 ms: Timer 0, wektor 1 */
void pwma_obsluga(void) __interrupt(26);
#endif

#endif
