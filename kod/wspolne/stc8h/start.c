/* Zestaw startowy – STC8H8K64U, zegar wewnętrzny 24 MHz.
   Diody: P2.0–P2.7.  UART1: TxD = P3.1.  Czas: Timer 0. */
#include "stc8h.h"
#include "start.h"

void start_init(void)
{
    P2M1 = 0x00;            /* port P2: osiem wyjść przeciwsobnych */
    P2M0 = 0xFF;
    P2 = 0x00;

    SCON = 0x50;            /* UART1: 8 bitów danych, zmienna prędkość */
    AUXR |= 0x40;           /* Timer 1 taktowany zegarem bez podziału przez 12 */
    AUXR &= ~0x01;          /* Timer 1 wyznacza prędkość UART1 */
    TMOD &= 0x0F;           /* Timer 1: 16 bitów z automatycznym przeładowaniem */
    TL1 = 0x8F;             /* 65536 - 24 000 000 / (4 * 9600) = 64911 = 0xFD8F */
    TH1 = 0xFD;
    TR1 = 1;

    TMOD &= 0xF0;           /* Timer 0: 16 bitów z automatycznym przeładowaniem */
    AUXR &= ~0x80;          /* Timer 0 taktowany zegarem / 12, czyli 2 MHz */
}

void pokaz_bajt(uint8_t b)
{
    P2 = b;
}

void wyslij_znak(char c)
{
    SBUF = c;
    while (!TI) {
    }
    TI = 0;
}

void wyslij_tekst(const char *s)
{
    while (*s) {
        wyslij_znak(*s++);
    }
}

void czekaj_ms(uint16_t ms)
{
    TL0 = 0x30;             /* 65536 - 2000 = 63536 = 0xF830: 2000 zliczeń = 1 ms */
    TH0 = 0xF8;
    TF0 = 0;
    TR0 = 1;
    while (ms--) {
        while (!TF0) {
        }
        TF0 = 0;
    }
    TR0 = 0;
}
