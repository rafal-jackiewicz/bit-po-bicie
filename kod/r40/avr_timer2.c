/* Rozdział 40.7: Timer 2 ATmega328P taktowany kwarcem 32 768 Hz na wyprowadzeniach TOSC1/TOSC2.
   Przepełnienie co sekundę budzi procesor z trybu Power-save.
   Uwaga: TOSC1/TOSC2 to te same wyprowadzenia co XTAL1/XTAL2, więc procesor musi pracować
   z wewnętrznego generatora RC. Na płytce z kwarcem 16 MHz tego programu nie uruchomimy.
   Tylko kompilacja. */
#include <stdint.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>

static volatile uint32_t sekundy;

ISR(TIMER2_OVF_vect)                    /* 32 768 / 128 / 256 = 1 przerwanie na sekundę */
{
    sekundy++;
}

static void zegar_init(void)
{
    TIMSK2 = 0;                         /* 1. wyłącz przerwania Timera 2 */
    ASSR = (1 << AS2);                  /* 2. taktowanie z kwarcu zegarkowego */
    TCNT2 = 0;                          /* 3. wpisz rejestry na nowo */
    TCCR2A = 0;
    TCCR2B = (1 << CS22) | (1 << CS20); /*    preskaler 128 */
    while (ASSR & ((1 << TCN2UB) | (1 << TCR2AUB) | (1 << TCR2BUB))) {
    }                                   /* 4. czekaj, aż zapisy przejdą do drugiej domeny zegara */
    TIFR2 = (1 << TOV2);                /* 5. skasuj flagę (zapisem jedynki) */
    TIMSK2 = (1 << TOIE2);              /* 6. włącz przerwanie przepełnienia */
}

int main(void)
{
    DDRB |= (1 << PB0);
    zegar_init();
    set_sleep_mode(SLEEP_MODE_PWR_SAVE);    /* jedyny głęboki sen, w którym Timer 2 pracuje */
    sei();
    while (1) {
        PINB = (1 << PB0);              /* zmień stan diody co sekundę */
        OCR2A = 0;                      /* zapis do dowolnego rejestru Timera 2 ... */
        while (ASSR & (1 << OCR2AUB)) { /* ... i czekanie na jego koniec: co najmniej jeden */
        }                               /* takt kwarcu między pobudką a ponownym zaśnięciem */
        sleep_mode();
    }
}
