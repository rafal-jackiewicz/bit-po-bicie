/* Rozdział 20: test wzorów z pliku timer.h na komputerze PC.
   Sprawdza ustawienia użyte w zestawie startowym i kilka przypadków z tabel dokumentacji. */
#include <assert.h>
#include <stdio.h>
#include "../timer.h"

int main(void)
{
    /* ustawienia z plików tyk.c czterech układów: wszędzie 1 kHz */
    assert(avr_t0_hz(16000000UL, 0x03, 249) == 1000);
    assert(pic_t2_hz(16000000UL, 0x06, 249) == 1000);
    assert(systick_hz(8000000UL, 0x07, 7999) == 1000);
    assert(stc_t0_hz(24000000UL, 0x01, 0xF830) == 1000);

    /* ATmega328P: wszystkie preskalery przy OCR0A = 249 */
    assert(avr_t0_hz(16000000UL, 0x00, 249) == 0);          /* zatrzymany */
    assert(avr_t0_hz(16000000UL, 0x01, 249) == 64000);
    assert(avr_t0_hz(16000000UL, 0x02, 249) == 8000);
    assert(avr_t0_hz(16000000UL, 0x04, 249) == 250);
    assert(avr_t0_hz(16000000UL, 0x05, 249) == 62);          /* 62,5 Hz obcięte */
    assert(avr_t0_hz(16000000UL, 0x0B, 249) == 1000);        /* bit WGM02 nie zmienia zegara */

    /* PIC18F45K22: preskaler 1, 4, 16, 16 i postskaler */
    assert(pic_t2_hz(16000000UL, 0x04, 249) == 16000);
    assert(pic_t2_hz(16000000UL, 0x05, 249) == 4000);
    assert(pic_t2_hz(16000000UL, 0x07, 249) == 1000);        /* pole 11 to także 16 */
    assert(pic_t2_hz(16000000UL, 0x4E, 249) == 100);         /* postskaler 1:10 */
    assert(pic_t2_hz(16000000UL, 0x02, 249) == 0);           /* TMR2ON = 0 */

    /* SysTick: zegar rdzenia i zegar podzielony przez 8 */
    assert(systick_hz(8000000UL, 0x03, 999) == 1000);
    assert(systick_hz(72000000UL, 0x07, 71999) == 1000);
    assert(systick_hz(8000000UL, 0x06, 7999) == 0);

    /* STC8H: tryb 1T i 12T */
    assert(stc_t0_hz(24000000UL, 0x81, (uint16_t)(65536UL - 24000UL)) == 1000);
    assert(stc_t0_hz(11059200UL, 0x00, (uint16_t)(65536UL - 9216UL)) == 100);

    printf("rozdzial 20: wzory timerow zgodne z ustawieniami zestawu startowego\n");
    return 0;
}
