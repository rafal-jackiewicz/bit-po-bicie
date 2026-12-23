/* Rozdział 32.7: PWM programowy na przerwaniu timera – dla 8051 bez sprzętowego PWM.
   Używa tylko rejestrów klasycznego 8051: Timer 0 w trybie 2 zgłasza przerwanie 10 000 razy
   na sekundę, a procedura obsługi liczy kroki 0..99 i porównuje je z nastawą.
   Okres PWM to 100 przerwań, czyli 100 Hz; rozdzielczość 1%. Wyjście: P2.0. */
#include <stdint.h>
#include "stc8h.h"
#include "start.h"
#include "liczby.h"

#define KROKI       100U                /* liczba kroków na okres PWM */

__sbit __at (0xA0) WYJSCIE;             /* P2.0 */

static volatile uint8_t nastawa;        /* 0..100: tyle kroków w okresie pin jest wysoki */
static volatile uint8_t okresy;         /* liczba zakończonych okresów */
static volatile uint8_t zmierzone;      /* do sprawdzenia: kroki wysokie w ostatnim okresie */

void timer0_obsluga(void) __interrupt(1)
{
    static uint8_t krok, biezaca, wysokie;

    if (krok == 0) {
        biezaca = nastawa;              /* nową nastawę przyjmujemy tylko na początku okresu */
    }
    if (krok < biezaca) {
        WYJSCIE = 1;
        wysokie++;
    } else {
        WYJSCIE = 0;
    }
    if (++krok == KROKI) {
        krok = 0;
        zmierzone = wysokie;
        wysokie = 0;
        okresy++;
    }
}

static void pwm_init(void)
{
    TR0 = 0;
    TMOD = (TMOD & 0xF0) | 0x02;        /* Timer 0: tryb 2, 8 bitów z przeładowaniem */
    TH0 = (uint8_t)(256U - 200U);       /* 2 MHz / 200 = 10 kHz (zegar 24 MHz, 12T) */
    TL0 = (uint8_t)(256U - 200U);
    ET0 = 1;
    TR0 = 1;
    EA = 1;
}

static const uint8_t NASTAWY[] = { 0, 1, 25, 50, 99, 100 };

int main(void)
{
    uint8_t i, start;

    start_init();
    pwm_init();
    for (i = 0; i < sizeof(NASTAWY); i++) {
        nastawa = NASTAWY[i];           /* jeden bajt: zapis jest niepodzielny (-> 17.3) */
        start = okresy;
        while ((uint8_t)(okresy - start) < 2U) {        /* drugi okres ma już nową nastawę */
        }
        wyslij_liczbe(NASTAWY[i]);
        wyslij_tekst(": wysoki przez ");
        wyslij_liczbe(zmierzone);
        wyslij_tekst(" ze 100 krokow\r\n");
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
