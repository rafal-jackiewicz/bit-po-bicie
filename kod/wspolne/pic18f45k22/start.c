/* Zestaw startowy – PIC18F45K22, generator wewnętrzny 16 MHz.
   Diody: RD0–RD7.  UART1: TX = RC6.  Czas: opóźnienia wyliczane przez kompilator. */
#include <xc.h>
#include "start.h"

#pragma config FOSC = INTIO67   /* generator wewnętrzny, RA6 i RA7 jako zwykłe piny */
#ifdef START_WATCHDOG           /* rozdział 38: watchdog włączany programowo, okres 4 ms * 256 */
#pragma config WDTEN = SWON
#pragma config WDTPS = 256
#else
#pragma config WDTEN = OFF      /* watchdog wyłączony */
#endif
#pragma config PWRTEN = ON      /* krótkie opóźnienie startu po włączeniu zasilania */
#pragma config LVP = OFF        /* bez programowania niskim napięciem */

#define _XTAL_FREQ 16000000UL   /* częstotliwość zegara dla makra __delay_ms */

void start_init(void)
{
    OSCCON = 0x70;          /* generator wewnętrzny: 16 MHz */

    ANSELD = 0x00;          /* port D: piny cyfrowe */
    LATD = 0x00;
    TRISD = 0x00;           /* port D: osiem wyjść */

    ANSELC &= ~0xC0;        /* RC6, RC7: piny cyfrowe */
    TRISC |= 0xC0;          /* RC6, RC7 oddane modułowi UART */
    BAUDCON1 = 0x08;        /* 16-bitowy dzielnik prędkości */
    SPBRGH1 = 0x01;         /* 16 000 000 / (4 * 9600) - 1 = 416 = 0x01A0 */
    SPBRG1 = 0xA0;
    TXSTA1 = 0x24;          /* włącz nadajnik, tryb szybki */
    RCSTA1 = 0x80;          /* włącz port szeregowy */
}

void pokaz_bajt(uint8_t b)
{
    LATD = b;
}

void wyslij_znak(char c)
{
    while (!PIR1bits.TX1IF) {               /* czekaj na wolny bufor nadajnika */
    }
    TXREG1 = c;
}

void wyslij_tekst(const char *s)
{
    while (*s) {
        wyslij_znak(*s++);
    }
}

void czekaj_ms(uint16_t ms)
{
    while (ms--) {
        __delay_ms(1);
    }
}
