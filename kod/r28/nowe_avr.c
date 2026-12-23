/* Rozdział 28.10 (i 23.8): GPIO w nowych AVR – tinyAVR 0/1, megaAVR 0, AVR-Dx.
   Dioda na PB5, przycisk zwierający do masy na PB4. Budowanie: make nowe-avr
   (wymaga pakietów układów Microchipa, patrz Makefile). */
#include <avr/io.h>
#include <stdint.h>

#define OSOBNO  __attribute__((noinline))

static void OSOBNO dioda_ustaw(void)        { PORTB.OUTSET = PIN5_bm; }     /* zapis maski */
static void OSOBNO dioda_zeruj(void)        { PORTB.OUTCLR = PIN5_bm; }
static void OSOBNO dioda_odwroc(void)       { PORTB.OUTTGL = PIN5_bm; }
static void OSOBNO dioda_ustaw_stary(void)  { PORTB.OUT |= PIN5_bm; }       /* odczyt, zmiana, zapis */
static void OSOBNO dioda_ustaw_vport(void)  { VPORTB.OUT |= PIN5_bm; }      /* jedna instrukcja sbi */
static uint8_t OSOBNO przycisk(void)        { return (VPORTB.IN & PIN4_bm) == 0; }

int main(void)
{
    PORTB.DIRSET = PIN5_bm;                 /* PB5: wyjście */
    PORTB.PIN4CTRL = PORT_PULLUPEN_bm;      /* PB4: wejście z podciąganiem */

    dioda_ustaw();
    dioda_zeruj();
    dioda_ustaw_stary();
    dioda_ustaw_vport();
    for (;;) {
        if (przycisk()) {
            dioda_odwroc();
            while (przycisk()) {            /* czekaj na zwolnienie (bez filtru drgań) */
            }
        }
    }
}
