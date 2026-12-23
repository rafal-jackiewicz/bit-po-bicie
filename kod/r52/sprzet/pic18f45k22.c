/* Rozdział 52.6: warstwa sprzętowa węzła – PIC18F45K22, generator wewnętrzny 16 MHz.
     EUSART1:   RC6 (TX), RC7 (RX), 9600 b/s
     Timer 2:   przerwanie 1 ms (16 MHz / 4 / 16 / 250)
   PIC18 ma jeden wektor przerwań (bez priorytetów), więc odbiornik, nadajnik i timer
   obsługuje jedna funkcja i ta warstwa nie korzysta z plików uart.h ani tyk.c. */
#include <xc.h>
#include <stdint.h>
#define BUFOR_ROZMIAR   32U
#include "bufor.h"
#include "sprzet.h"

#define F_OSC           16000000UL
#define UART_N          (F_OSC / (4UL * 9600UL))        /* BRG16 = 1, BRGH = 1 (-> 33.8) */

static bufor_t odebrane, do_wyslania;
static volatile uint8_t tyki;

void sprzet_init(void)
{
    bufor_init(&odebrane);
    bufor_init(&do_wyslania);
    ANSELCbits.ANSC6 = 0;               /* piny UART jako cyfrowe (-> 28.7) */
    ANSELCbits.ANSC7 = 0;
    TRISCbits.TRISC6 = 1;               /* moduł EUSART sam steruje kierunkiem */
    TRISCbits.TRISC7 = 1;
    BAUDCON1 = 0x08;                    /* BRG16: 16-bitowy generator prędkości */
    SPBRGH1 = (uint8_t)((UART_N - 1UL) >> 8);
    SPBRG1 = (uint8_t)(UART_N - 1UL);
    TXSTA1 = 0x24;                      /* TXEN: nadajnik; BRGH: tryb szybki */
    RCSTA1 = 0x90;                      /* SPEN: port szeregowy; CREN: odbiór ciągły */
    PIE1bits.RC1IE = 1;                 /* przerwanie odbiornika */

    PR2 = 249;                          /* Timer 2: 250 zliczeń po 4 us */
    T2CON = 0x06;                       /* preskaler 16, postskaler 1, start */
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 1;
    INTCONbits.PEIE = 1;                /* przerwania układów peryferyjnych */
}

void __interrupt() obsluga(void)
{
    uint8_t stan, bajt;

    if (PIR1bits.TMR2IF) {
        PIR1bits.TMR2IF = 0;            /* flagę trzeba skasować programowo */
        tyki++;
    }
    if (PIR1bits.RC1IF) {
        stan = RCSTA1;                  /* FERR dotyczy bajtu, który zaraz odczytamy */
        bajt = RCREG1;                  /* odczyt kasuje RC1IF */
        if (stan & 0x02) {              /* OERR: odbiornik stanął; rusza po wyzerowaniu CREN */
            RCSTA1bits.CREN = 0;
            RCSTA1bits.CREN = 1;
        }
        if ((stan & 0x04) == 0) {       /* bajt z błędem ramki (FERR) pomijamy */
            (void)bufor_wstaw(&odebrane, bajt);
        }
    }
    if (PIE1bits.TX1IE && PIR1bits.TX1IF) {
        if (bufor_pobierz(&do_wyslania, &bajt)) {
            TXREG1 = bajt;
        } else {
            PIE1bits.TX1IE = 0;         /* nic do wysłania: wyłącz to przerwanie */
        }
    }
}

uint8_t sprzet_odbierz(uint8_t *bajt)
{
    return bufor_pobierz(&odebrane, bajt);
}

void sprzet_nadaj(uint8_t bajt)
{
    while (!bufor_wstaw(&do_wyslania, bajt)) {
    }
    PIE1bits.TX1IE = 1;                 /* TX1IF jest ustawiona zawsze, gdy TXREG1 jest pusty */
}

uint8_t sprzet_tyki(void)
{
    return tyki;
}
