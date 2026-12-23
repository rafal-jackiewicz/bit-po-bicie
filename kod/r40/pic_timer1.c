/* Rozdział 40.8: Timer 1 PIC18F45K22 z oscylatorem pomocniczym (kwarc 32 768 Hz na SOSCO/SOSCI,
   czyli RC0/RC1). Przepełnienie co sekundę budzi procesor z uśpienia. Tylko kompilacja. */
#include <xc.h>
#include <stdint.h>

static volatile uint32_t sekundy;

void __interrupt() obsluga(void)
{
    if (PIR1bits.TMR1IF) {
        TMR1H |= 0x80;                  /* zostało 32 768 zliczeń do przepełnienia: 1 sekunda */
        PIR1bits.TMR1IF = 0;
        sekundy++;
    }
}

static void zegar_init(void)
{
    T1CON = 0x8C;                       /* TMR1CS = 10: oscylator pomocniczy; preskaler 1:1;
                                           T1SOSCEN = 1; T1SYNC = 1: bez synchronizacji
                                           z zegarem procesora, żeby timer liczył we śnie */
    T1GCON = 0;                         /* bez bramkowania */
    TMR1H = 0x80;
    TMR1L = 0x00;
    T1CONbits.TMR1ON = 1;
    while (TMR1L < 2U) {                /* dwa takty kwarcu od włączenia (errata, pozycja 11) */
    }
    PIR1bits.TMR1IF = 0;
    PIE1bits.TMR1IE = 1;
    INTCONbits.PEIE = 1;                /* przerwania układów peryferyjnych */
    INTCONbits.GIE = 1;
}

void main(void)
{
    ANSELD = 0;
    TRISD = 0;
    zegar_init();
    while (1) {
        LATD = (uint8_t)sekundy;        /* młodszy bajt licznika na diodach */
        SLEEP();
    }
}
