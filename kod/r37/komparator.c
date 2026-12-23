/* Rozdział 37.5 i 37.7–37.10: komparator z przerwaniem – program liczy przejścia napięcia przez próg.

                 STC8H8K64U          ATmega328P            PIC18F45K22        Blue Pill
     wejście     P3.7 (CMP+)         PC0 (ADC0)            RA0 (C12IN0-)      PB0 (kanał 8 ADC)
     próg        1,19 V (wewn.)      1,1 V (wewn.)         DAC: 16/32 VDD     okno ADC, programowo
   Blue Pill nie ma komparatora: zastępuje go nadzór analogowy przetwornika ADC.
   stan = 1 oznacza w każdej rodzinie „napięcie wejściowe powyżej progu”. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"

static volatile uint16_t zmiany;        /* liczba przejść przez próg */
static volatile uint8_t stan;           /* 1 – napięcie powyżej progu */

#if defined(__SDCC)     /* ===== STC8H8K64U ==================================================== */
#include "stc8h.h"

static void komparator_init(void)
{
    P3M1 |= 0x80;                       /* P3.7: wejście o wysokiej impedancji */
    P3M0 &= ~0x80;
    CMPCR2 = 16;                        /* filtr cyfrowy: zmiana musi trwać 18 taktów zegara */
    CMPCR1 = 0xB0;                      /* CMPEN, PIE, NIE; PIS = 0: P3.7; NIS = 0: 1,19 V */
    EA = 1;
}

void komparator_obsluga(void) __interrupt(21)
{
    CMPCR1 &= ~0x40;                    /* skasuj CMPIF */
    stan = CMPCR1 & 0x01;               /* CMPRES: 1, gdy wejście + jest wyżej */
    zmiany++;
}

#elif defined(__AVR__)  /* ===== ATmega328P ==================================================== */
#include <avr/io.h>
#include <avr/interrupt.h>

static void komparator_init(void)
{
    ADCSRA &= (uint8_t)~(1 << ADEN);    /* przetwornik ADC wyłączony: oddaje multiplekser */
    ADMUX = 0;                          /* kanał 0: pin PC0; przed ACME (errata 2.4.1) */
    ADCSRB |= (1 << ACME);              /* wejście odwracające z multipleksera ADC */
    DIDR0 = (1 << ADC0D);               /* PC0 bez bufora cyfrowego */
    ACSR = (1 << ACBG);                 /* wejście nieodwracające: wewnętrzne 1,1 V */
    czekaj_ms(1);                       /* źródło wzorcowe potrzebuje czasu na start */
    /* skasuj flagę (wpisaniem jedynki) i włącz przerwanie przy każdej zmianie wyniku */
    ACSR = (1 << ACBG) | (1 << ACI) | (1 << ACIE);
    sei();
}

ISR(ANALOG_COMP_vect)
{
    stan = (ACSR & (1 << ACO)) ? 0 : 1; /* ACO = 1, gdy 1,1 V jest wyżej niż pin: odwracamy */
    zmiany++;
}

#elif defined(__XC8)    /* ===== PIC18F45K22: komparator C1, próg z 5-bitowego DAC ============= */
#include <xc.h>

#define PROG_DAC    16U                 /* 16/32 VDD: połowa zasilania */

static void komparator_init(void)
{
    ANSELAbits.ANSA0 = 1;               /* RA0: pin analogowy, wejście */
    TRISAbits.TRISA0 = 1;
    VREFCON1 = 0x80;                    /* DACEN; zakres od VSS do VDD; bez wyjścia na pin */
    VREFCON2 = PROG_DAC;                /* DACR: U = VDD * 16 / 32 */
    CM2CON1 = 0x08;                     /* C1RSEL = 0: odniesieniem jest DAC; C1HYS: histereza */
    CM1CON0 = 0x8C;                     /* C1ON, C1SP (szybki), C1R: wejście + z odniesienia,
                                           C1CH = 00: wejście - z pinu C12IN0- (RA0) */
    czekaj_ms(1);
    (void)CM1CON0;                      /* odczyt: zapamiętaj stan początkowy */
    PIR2bits.C1IF = 0;
    PIE2bits.C1IE = 1;
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
}

void __interrupt() obsluga(void)
{
    if (PIR2bits.C1IF) {
        stan = CM1CON0bits.C1OUT ? 0 : 1;   /* C1OUT = 1, gdy DAC jest wyżej niż pin; odczyt
                                               zapamiętuje stan, od którego liczy się zmiana */
        PIR2bits.C1IF = 0;
        zmiany++;
    }
}

#else                   /* ===== Blue Pill: nadzór analogowy ADC1 na kanale 8 (PB0) ============ */
#include "stm32f103xb.h"

#define PROG        2048U               /* połowa zakresu 12-bitowego */
#define HISTEREZA   40U                 /* około 1% zakresu */

static void komparator_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN | RCC_APB2ENR_ADC1EN;
    GPIOB->CRL &= ~0x0000000FU;         /* PB0: wejście analogowe */
    ADC1->SMPR2 = 7UL << (3 * 8);       /* najdłuższe próbkowanie */
    ADC1->SQR3 = 8;                     /* mierzony kanał */
    ADC1->HTR = PROG + HISTEREZA;       /* czekamy na przekroczenie progu w górę */
    ADC1->LTR = 0;
    /* nadzór jednego kanału regularnego z przerwaniem: AWDEN, AWDSGL, AWDIE, numer kanału */
    ADC1->CR1 = ADC_CR1_AWDEN | ADC_CR1_AWDSGL | ADC_CR1_AWDIE | 8U;
    ADC1->CR2 = ADC_CR2_ADON | ADC_CR2_CONT;    /* pomiar ciągły */
    czekaj_ms(1);
    NVIC_EnableIRQ(ADC1_2_IRQn);
    ADC1->CR2 |= ADC_CR2_ADON;          /* drugie ustawienie ADON rozpoczyna pomiary */
}

void ADC1_2_IRQHandler(void)
{
    if (stan == 0) {                    /* napięcie wyszło ponad próg górny */
        stan = 1;
        ADC1->HTR = 0x0FFF;             /* teraz czekamy na spadek poniżej progu dolnego */
        ADC1->LTR = PROG - HISTEREZA;
    } else {
        stan = 0;
        ADC1->HTR = PROG + HISTEREZA;
        ADC1->LTR = 0;
    }
    ADC1->SR = ~ADC_SR_AWD;             /* skasuj flagę nadzoru */
    zmiany++;
}
#endif

int main(void)
{
    uint16_t pokazane = 0, teraz;

    start_init();
    komparator_init();
    wyslij_tekst("start\r\n");
    while (1) {
        teraz = zmiany;                 /* 16 bitów zmienianych w przerwaniu: patrz 17.4 */
        if (teraz != zmiany) {
            teraz = zmiany;
        }
        if (teraz != pokazane) {
            pokazane = teraz;
            wyslij_tekst("zmian ");
            wyslij_liczbe(teraz);
            wyslij_tekst(stan ? ", powyzej progu\r\n" : ", ponizej progu\r\n");
        }
    }
}
