/* Rozdział 51.5: warstwa sprzętowa miernika – PIC18F45K22, generator wewnętrzny 16 MHz.
     sygnał:    RA4 (T0CKI) i RC2 (CCP1), połączone
     Timer 0:   licznik zboczy – 16 bitów, zegar z pinu T0CKI, zbocze narastające, bez preskalera
     Timer 1:   licznik czasu Fosc / 4 / 2 = 2 MHz; moduł CCP1 w trybie Capture zapisuje
                jego stan przy każdym zboczu narastającym
     Timer 2:   przerwanie 1 ms (16 MHz / 4 / 16 / 250)
     segmenty:  RD0–RD7 (linijka diod zestawu);  cyfry: RA0–RA3
     diody:     RB0 (kHz), RB1 (MHz)
   PIC18 ma jeden wektor przerwań (bez priorytetów), więc cała obsługa jest w jednej funkcji
   i ta warstwa nie korzysta z pliku tyk.c zestawu. */
#include <xc.h>
#include "sprzet.h"

void sprzet_init(void)
{
    ANSELA &= ~0x0F;                    /* RA0–RA3 cyfrowe; RA4 nie ma funkcji analogowej */
    LATA &= ~0x0F;
    TRISA = (uint8_t)((TRISA & ~0x0F) | 0x10);  /* RA0–RA3 wyjścia, RA4 wejście */
    ANSELB &= ~0x03;
    LATB &= ~0x03;
    TRISB &= ~0x03;                     /* RB0, RB1: diody przedrostka */
    ANSELCbits.ANSC2 = 0;               /* RC2 (CCP1) jako pin cyfrowy (-> 28.7) */
    TRISCbits.TRISC2 = 1;

    TMR0H = 0;                          /* najpierw starszy bajt: trafia do bufora (-> 30.9) */
    TMR0L = 0;
    T0CON = 0xA8;                       /* TMR0ON, 16 bitów, T0CS = 1 (pin), T0SE = 0, PSA = 1 */

    T1CON = 0x13;                       /* Timer 1: Fosc/4, preskaler 2, odczyt 16-bitowy, start */
    CCPTMRS0bits.C1TSEL = 0;            /* CCP1 współpracuje z Timerem 1 */
    CCP1CON = 0x05;                     /* Capture: każde zbocze narastające */

    PR2 = 249;                          /* Timer 2: 250 zliczeń po 4 us */
    T2CON = 0x06;                       /* preskaler 16, postskaler 1, start */
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 1;
    INTCONbits.PEIE = 1;                /* przerwania układów peryferyjnych */
#ifdef SYGNAL_PROBNY
    LATCbits.LATC2 = 0;                 /* próba bez generatora: oba piny sygnału są wyjściami, */
    LATAbits.LATA4 = 0;                 /* a przerwanie 1 ms je odwraca – sygnał 500 Hz */
    TRISCbits.TRISC2 = 0;
    TRISAbits.TRISA4 = 0;
#endif
}

void __interrupt() obsluga(void)
{
    if (PIE1bits.CCP1IE && PIR1bits.CCP1IF) {   /* zbocze sygnału */
        uint8_t mlodszy = CCPR1L;

        PIR1bits.CCP1IF = 0;            /* flagę kasuje program */
        miernik_zbocze((uint16_t)(((uint16_t)CCPR1H << 8) | mlodszy));
    }
    if (PIR1bits.TMR2IF) {              /* co 1 ms */
        PIR1bits.TMR2IF = 0;
#ifdef SYGNAL_PROBNY
        LATCbits.LATC2 ^= 1;
        LATAbits.LATA4 ^= 1;
#endif
        tyk_przerwanie();
    }
}

uint16_t sprzet_licznik_zboczy(void)
{
    uint8_t mlodszy = TMR0L;            /* odczyt TMR0L zatrzaskuje starszy bajt w TMR0H */

    return (uint16_t)(((uint16_t)TMR0H << 8) | mlodszy);
}

uint16_t sprzet_licznik_czasu(void)
{
    uint8_t mlodszy = TMR1L;            /* tryb RD16: odczyt TMR1L zatrzaskuje TMR1H */

    return (uint16_t)(((uint16_t)TMR1H << 8) | mlodszy);
}

void sprzet_przechwyt(uint8_t wlacz)
{
    if (wlacz) {
        PIR1bits.CCP1IF = 0;            /* stare zgłoszenie */
        PIE1bits.CCP1IE = 1;
    } else {
        PIE1bits.CCP1IE = 0;
    }
}

void sprzet_segmenty(uint8_t kod)
{
    LATD = kod;
}

void sprzet_cyfra(uint8_t maska)
{
    LATA = (uint8_t)((LATA & 0xF0U) | (maska & 0x0FU));
}

void sprzet_przedrostek(uint8_t p)
{
    uint8_t diody = 0;

    if (p == 1U) {
        diody = 0x01;                   /* RB0: kHz */
    } else if (p >= 2U) {
        diody = 0x02;                   /* RB1: MHz */
    }
    LATB = (uint8_t)((LATB & 0xFCU) | diody);
}
