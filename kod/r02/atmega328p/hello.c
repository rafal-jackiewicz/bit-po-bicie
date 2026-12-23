/* hello, LED – ATmega328P, dioda na pinie PB5 (Arduino: pin 13) */
#include <avr/io.h>

int main(void)
{
    volatile unsigned long i;

    DDRB |= 0x20;               /* pin PB5: wyjście */

    while (1) {
        PORTB ^= 0x20;          /* zmień stan diody na przeciwny */
        for (i = 0; i < 100000UL; i++) {
        }                       /* odczekaj */
    }
}
