/* Rozdział 51.5: warstwa sprzętowa miernika – ATmega328P, kwarc 16 MHz.
     sygnał:    PD4 (T0) i PB0 (ICP1), połączone
     Timer 0:   licznik zboczy – zegar z pinu T0, zbocze narastające; 8 bitów, starszy bajt
                dolicza przerwanie przepełnienia
     Timer 1:   licznik czasu 16 MHz / 8 = 2 MHz; zbocze na ICP1 zapisuje jego stan w ICR1
     Timer 2:   przerwanie 1 ms (16 MHz / 64 / 250)
     segmenty:  a–f na PC0–PC5, g i kropka na PD6 i PD7;  cyfry: PB1–PB4
     diody:     PD2 (kHz), PD3 (MHz)
   Piny T0 i ICP1 należą w zestawie startowym do linijki diod, dlatego wyświetlacz
   ma tu własny rozkład pinów. */
#include <avr/io.h>
#include <avr/interrupt.h>
#include "sprzet.h"

static volatile uint8_t t0_starszy;     /* przepełnienia Timera 0: starszy bajt licznika zboczy */

void sprzet_init(void)
{
    DDRC |= 0x3F;                       /* segmenty a–f */
    DDRD |= 0xCC;                       /* PD7, PD6: g i kropka; PD3, PD2: diody przedrostka */
    DDRB |= 0x1E;                       /* PB1–PB4: cyfry; PB0 (ICP1) zostaje wejściem */

    TCCR0A = 0;                         /* Timer 0: tryb zwykły, liczy 0...255 */
    TCCR0B = (1 << CS02) | (1 << CS01) | (1 << CS00);   /* zegar z pinu T0, zbocze narastające */
    TIMSK0 = (1 << TOIE0);

    TCCR1A = 0;                         /* Timer 1: tryb zwykły, liczy 0...65535 */
    TCCR1B = (1 << ICES1) | (1 << CS11);        /* przechwytuj zbocze narastające; preskaler 8 */

    TCCR2A = (1 << WGM21);              /* Timer 2: tryb CTC, 250 zliczeń po 4 us */
    OCR2A = 249;
    TIMSK2 = (1 << OCIE2A);
    TCCR2B = (1 << CS22);               /* preskaler 64: start */
#ifdef SYGNAL_PROBNY
    DDRB |= 0x01;                       /* próba bez generatora: oba piny sygnału są wyjściami, */
    DDRD |= 0x10;                       /* a przerwanie 1 ms je odwraca – sygnał 500 Hz */
#endif
}

ISR(TIMER2_COMPA_vect)                  /* co 1 ms */
{
#ifdef SYGNAL_PROBNY
    PINB = 0x01;                        /* zapis jedynki do PINx odwraca pin (-> 28.6) */
    PIND = 0x10;
#endif
    tyk_przerwanie();
}

ISR(TIMER0_OVF_vect)                    /* co 256 zboczy sygnału */
{
    t0_starszy++;
}

ISR(TIMER1_CAPT_vect)                   /* zbocze sygnału; flagę ICF1 kasuje sprzęt */
{
    miernik_zbocze(ICR1);
}

/* Wołana z przerwania 1 ms, czyli przy wyłączonych przerwaniach. Przepełnienie Timera 0 może
   wtedy czekać na obsługę: jeśli flaga TOV0 jest ustawiona, a odczytany stan mały, przepełnienie
   było przed odczytem i trzeba je doliczyć (-> 31.5). */
uint16_t sprzet_licznik_zboczy(void)
{
    uint8_t mlodszy = TCNT0;
    uint8_t starszy = t0_starszy;

    if ((TIFR0 & (1 << TOV0)) && mlodszy < 0x80U) {
        starszy++;
    }
    return (uint16_t)(((uint16_t)starszy << 8) | mlodszy);
}

uint16_t sprzet_licznik_czasu(void)
{
    return TCNT1;                       /* dwa bajty w jednej chwili: rejestr TEMP (-> 23.4) */
}

void sprzet_przechwyt(uint8_t wlacz)
{
    if (wlacz) {
        TIFR1 = (1 << ICF1);            /* stare zgłoszenie kasuje zapis jedynki */
        TIMSK1 |= (1 << ICIE1);
    } else {
        TIMSK1 &= (uint8_t)~(1 << ICIE1);
    }
}

void sprzet_segmenty(uint8_t kod)
{
    PORTC = (uint8_t)((PORTC & 0xC0U) | (kod & 0x3FU));
    PORTD = (uint8_t)((PORTD & 0x3FU) | (kod & 0xC0U));
}

void sprzet_cyfra(uint8_t maska)
{
    PORTB = (uint8_t)((PORTB & (uint8_t)~0x1EU) | (uint8_t)((maska & 0x0FU) << 1));
}

void sprzet_przedrostek(uint8_t p)
{
    uint8_t diody = 0;

    if (p == 1U) {
        diody = 0x04;                   /* PD2: kHz */
    } else if (p >= 2U) {
        diody = 0x08;                   /* PD3: MHz */
    }
    PORTD = (uint8_t)((PORTD & (uint8_t)~0x0CU) | diody);
}
