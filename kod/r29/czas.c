/* Rozdział 29.3: ile kosztuje przerwanie.
   Stoper (timer liczący takty) mierzy trzy odcinki:
     pusty    – samo uruchomienie i zatrzymanie stopera,
     wejscie  – od zgłoszenia do pierwszej instrukcji procedury obsługi,
     calosc   – od zgłoszenia do powrotu do kodu głównego (obsługa tylko odczytuje stoper).
   Jednostka: takty zegara (ATmega328P, Blue Pill), cykle rozkazowe (PIC18F45K22),
   takty zegara albo cykle maszynowe w symulatorze s51 (STC8H). */
#include <stdint.h>
#include "start.h"
#include "zrodla.h"

#if defined(__SDCC)                                     /* STC8H8K64U: Timer 0 */
#define STOPER_INIT()       do { TMOD = (TMOD & 0xF0) | 0x01; AUXR |= 0x80; } while (0)
#define STOPER_START()      do { TH0 = 0; TL0 = 0; TR0 = 1; } while (0)
#define STOPER_TERAZ()      (TL0)                       /* mierzone czasy mieszczą się w bajcie */
#define STOPER_STOP()       (TR0 = 0)
#elif defined(__AVR__)                                  /* ATmega328P: Timer 1 */
#define STOPER_INIT()       (TCCR1A = 0x00)
#define STOPER_START()      do { TCNT1 = 0; TCCR1B = 0x01; } while (0)
#define STOPER_TERAZ()      (TCNT1)
#define STOPER_STOP()       (TCCR1B = 0x00)
#elif defined(__XC8)                                    /* PIC18F45K22: Timer 1 */
#define STOPER_INIT()       (T1CON = 0x00)
#define STOPER_START()      do { TMR1H = 0; TMR1L = 0; T1CONbits.TMR1ON = 1; } while (0)
#define STOPER_TERAZ()      (TMR1L)
#define STOPER_STOP()       (T1CONbits.TMR1ON = 0)
#else                                                   /* Blue Pill: SysTick liczy w dół */
#define STOPER_INIT()       do { SysTick->LOAD = 0xFFFFFF; SysTick->CTRL = 5; } while (0)
#define STOPER_START()      (SysTick->VAL = 0)
#define STOPER_TERAZ()      ((0x1000000UL - SysTick->VAL) & 0xFFFFFFUL)
#define STOPER_STOP()       ((void)0)
#endif

static volatile uint16_t t_wejscie;
static volatile uint8_t obsluzone;

OBSLUGA_1
{
    t_wejscie = (uint16_t)STOPER_TERAZ();   /* pierwsza instrukcja obsługi */
    KASUJ_1();
    obsluzone = 1;
}

OBSLUGA_2
{
    KASUJ_2();
}

static void wyslij_liczbe(uint16_t x)    /* liczba dziesiętnie, bez zer wiodących */
{
    char cyfry[5];
    uint8_t ile = 0;

    do {
        cyfry[ile++] = (char)('0' + (uint8_t)(x % 10U));
        x /= 10U;
    } while (x != 0);
    while (ile > 0) {
        wyslij_znak(cyfry[--ile]);
    }
}

static void wypisz(const char *opis, uint16_t t)
{
    wyslij_tekst(opis);
    wyslij_liczbe(t);
    wyslij_tekst("\r\n");
}

int main(void)
{
    uint16_t pusty, calosc;

    start_init();
    ZRODLA_INIT();
    STOPER_INIT();
    PRZERWANIA_WLACZ();

    STOPER_START();
    pusty = (uint16_t)STOPER_TERAZ();
    STOPER_STOP();

    obsluzone = 0;
    STOPER_START();
    WYZWOL_1();
    while (!obsluzone) {
    }
    calosc = (uint16_t)STOPER_TERAZ();
    STOPER_STOP();

    wypisz("pusty   ", pusty);
    wypisz("wejscie ", t_wejscie);
    wypisz("calosc  ", calosc);
    for (;;) {
    }
}
