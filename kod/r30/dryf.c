/* Rozdział 30.5: przeładowanie ręczne a automatyczne – pomiar okresu przerwań.
   Badany timer ma dawać przerwanie co 200 taktów (bez preskalera, 200 zliczeń). Drugi timer
   też biegnie bez preskalera i służy za stoper: procedura obsługi zapisuje jego stan,
   a różnice kolejnych zapisów to okresy. Trzy sposoby:
     przypisanie – w przerwaniu wpisujemy do licznika wartość początkową,
     dodawanie   – w przerwaniu dodajemy ją do bieżącego stanu licznika,
     automat     – licznik przeładowuje sprzęt.
   Program tylko dla ATmega328P i PIC18F45K22: ich symulatory liczą czas co do taktu. */
#include <stdint.h>
#include "start.h"

#define ILE         7                   /* tyle znaczników czasu = 6 okresów */
#define N_ZLICZEN   200U
#define OD_ILU      (256U - N_ZLICZEN)  /* licznik 8-bitowy liczy w górę: 56..255 */

#define PRZYPISANIE 0
#define DODAWANIE   1
#define AUTOMAT     2

static volatile uint16_t znacznik[ILE];
static volatile uint8_t ile;
static volatile uint8_t sposob;

#if defined(__AVR__)    /* ===== ATmega328P: badany Timer 0, stoper Timer 1 =================== */
#include <avr/io.h>
#include <avr/interrupt.h>

static void zapisz(void)
{
    if (ile < ILE) {
        znacznik[ile++] = TCNT1;
    }
}

ISR(TIMER0_OVF_vect)                    /* przepełnienie: tryb zwykły, przeładowanie ręczne */
{
    if (sposob == PRZYPISANIE) {
        TCNT0 = OD_ILU;
    } else {
        TCNT0 += OD_ILU;
    }
    zapisz();
}

ISR(TIMER0_COMPA_vect)                  /* zgodność z OCR0A: tryb CTC, nic nie przeładowujemy */
{
    zapisz();
}

static void uruchom(uint8_t s)
{
    TCCR0B = 0;                         /* zatrzymaj badany timer */
    sposob = s;
    ile = 0;
    TIFR0 = (1 << OCF0A) | (1 << TOV0); /* skasuj flagi pozostałe po poprzedniej próbie */
    if (s == AUTOMAT) {
        TCCR0A = (1 << WGM01);          /* tryb CTC */
        OCR0A = N_ZLICZEN - 1U;
        TCNT0 = 0;
        TIMSK0 = (1 << OCIE0A);
    } else {
        TCCR0A = 0;                     /* tryb zwykły: liczy do 255 i przepełnia się */
        TCNT0 = OD_ILU;
        TIMSK0 = (1 << TOIE0);
    }
    TCCR0B = (1 << CS00);               /* bez preskalera, start */
}

static void stoper_start(void)
{
    TCCR1A = 0;
    TCCR1B = (1 << CS10);               /* Timer 1 bez preskalera: 1 zliczenie = 1 takt */
}

#define WLACZ_PRZERWANIA()      sei()
#define ZATRZYMAJ()             (TCCR0B = 0)

#elif defined(__XC8)    /* ===== PIC18F45K22: badany Timer 0 (i Timer 2), stoper Timer 1 ====== */
#include <xc.h>

static void zapisz(void)
{
    if (ile < ILE) {
        uint8_t mlodszy = TMR1L;        /* odczyt TMR1L zatrzaskuje starszy bajt w TMR1H */
        znacznik[ile++] = (uint16_t)(((uint16_t)TMR1H << 8) | mlodszy);
    }
}

void __interrupt() obsluga(void)
{
    if (INTCONbits.TMR0IE && INTCONbits.TMR0IF) {
        INTCONbits.TMR0IF = 0;
        if (sposob == PRZYPISANIE) {
            TMR0L = OD_ILU;
        } else {
            TMR0L += OD_ILU;
        }
        zapisz();
    }
    if (PIE1bits.TMR2IE && PIR1bits.TMR2IF) {
        PIR1bits.TMR2IF = 0;
        zapisz();
    }
}

static void uruchom(uint8_t s)
{
    T0CONbits.TMR0ON = 0;               /* zatrzymaj oba badane timery */
    T2CONbits.TMR2ON = 0;
    INTCONbits.TMR0IE = 0;
    PIE1bits.TMR2IE = 0;
    sposob = s;
    ile = 0;
    if (s == AUTOMAT) {
        PR2 = N_ZLICZEN - 1U;           /* Timer 2: bez preskalera, 200 zliczeń */
        TMR2 = 0;
        PIR1bits.TMR2IF = 0;
        PIE1bits.TMR2IE = 1;
        T2CON = 0x04;                   /* preskaler 1, postskaler 1, start */
    } else {
        T0CON = 0x48;                   /* Timer 0: 8 bitów, zegar Fosc/4, bez preskalera */
        TMR0L = OD_ILU;
        INTCONbits.TMR0IF = 0;
        INTCONbits.TMR0IE = 1;
        T0CONbits.TMR0ON = 1;
    }
}

static void stoper_start(void)
{
    T1CON = 0x03;                       /* Timer 1: zegar Fosc/4, preskaler 1, tryb RD16, start */
    INTCONbits.PEIE = 1;
}

#define WLACZ_PRZERWANIA()      (INTCONbits.GIE = 1)
#define ZATRZYMAJ()             do { T0CONbits.TMR0ON = 0; T2CONbits.TMR2ON = 0; } while (0)

#else
#error "dryf.c: tylko ATmega328P i PIC18F45K22"
#endif

static void wyslij_liczbe(uint16_t x)   /* liczba dziesiętnie, bez zer wiodących */
{
    char cyfry[5];
    uint8_t n = 0;

    do {
        cyfry[n++] = (char)('0' + (uint8_t)(x % 10U));
        x /= 10U;
    } while (x != 0);
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

static void proba(const char *nazwa, uint8_t s)
{
    uint8_t i;

    uruchom(s);
    while (ile < ILE) {                 /* czekamy na komplet znaczników */
    }
    ZATRZYMAJ();
    wyslij_tekst(nazwa);
    for (i = 1; i < ILE; i++) {
        wyslij_znak(' ');
        wyslij_liczbe((uint16_t)(znacznik[i] - znacznik[i - 1]));   /* różnica modulo 2^16 */
    }
    wyslij_tekst("\r\n");
}

int main(void)
{
    start_init();
    stoper_start();
    WLACZ_PRZERWANIA();
    proba("przypisanie:", PRZYPISANIE);
    proba("dodawanie:  ", DODAWANIE);
    proba("automat:    ", AUTOMAT);
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
