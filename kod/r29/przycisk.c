/* Rozdział 29.5–29.8: przerwanie od przycisku z rozdziału 28 (zwiera pin do masy).
   Procedura obsługi tylko ustawia flagę; pętla główna liczy naciśnięcia i pokazuje je na diodach.
   Przycisk: STC8H P3.2 (INT0), ATmega328P PC4 (PCINT12), PIC18F45K22 RB4 (zmiana stanu),
   Blue Pill PB0 (EXTI0).
   Uwaga: styki drgają (-> 28.11), więc jedno naciśnięcie może dać kilka przerwań. */
#include <stdint.h>
#include "start.h"
#include "sekcja.h"

static volatile uint8_t nacisniecie;    /* flaga dla pętli głównej */

#if defined(__SDCC)                     /* ---------------- STC8H8K64U ---------------- */
#include "stc8h.h"

static void przycisk_init(void)
{
    P3M1 &= ~0x04;                      /* P3.2 quasi-dwukierunkowy: wewnętrzne podciąganie */
    P3M0 &= ~0x04;
    P3_2 = 1;
    IT0 = 1;                            /* INT0 reaguje na zbocze opadające */
    IE0 = 0;                            /* skasuj zgłoszenie sprzed konfiguracji */
    EX0 = 1;                            /* maska źródła */
}

void przycisk_obsluga(void) __interrupt(0)  /* flagę IE0 sprzęt kasuje sam */
{
    nacisniecie = 1;
}

#elif defined(__AVR__)                  /* ---------------- ATmega328P ---------------- */
#include <avr/io.h>
#include <avr/interrupt.h>

static void przycisk_init(void)
{
    DDRC &= ~0x10;                      /* PC4 wejściem z podciąganiem */
    PORTC |= 0x10;
    PCMSK1 = 0x10;                      /* z grupy PCINT8–14 zgłasza się tylko PCINT12 (PC4) */
    PCIFR = 0x02;                       /* skasuj flagę grupy 1: zapis jedynki */
    PCICR = 0x02;                       /* maska źródła: grupa 1 */
}

ISR(PCINT1_vect)                        /* flagę PCIF1 sprzęt kasuje sam */
{
    if (!(PINC & 0x10)) {               /* przerwanie jest od każdej zmiany: wybierz naciśnięcie */
        nacisniecie = 1;
    }
}

#elif defined(__XC8)                    /* ---------------- PIC18F45K22 ---------------- */
#include <xc.h>

static void przycisk_init(void)
{
    ANSELBbits.ANSB4 = 0;               /* RB4 wejściem cyfrowym z podciąganiem */
    TRISBbits.TRISB4 = 1;
    WPUB = 0x10;
    INTCON2bits.RBPU = 0;
    IOCB = 0x10;                        /* z pinów RB4–RB7 zgłasza się tylko RB4 */
    (void)PORTB;                        /* odczyt portu zapamiętuje stan odniesienia */
    NOP();                              /* nota: co najmniej jedna instrukcja przed kasowaniem */
    INTCONbits.RBIF = 0;
    INTCONbits.RBIE = 1;                /* maska źródła */
}

void __interrupt() przycisk_obsluga(void)
{
    if (INTCONbits.RBIF && INTCONbits.RBIE) {
        if (!PORTBbits.RB4) {           /* odczyt portu kończy stan niezgodności */
            nacisniecie = 1;
        }
        INTCONbits.RBIF = 0;            /* flagę kasuje program, po odczycie portu */
    }
}

#else                                   /* ---------------- Blue Pill ---------------- */
#include "stm32f103xb.h"

static void przycisk_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN | RCC_APB2ENR_AFIOEN;
    GPIOB->CRL = (GPIOB->CRL & ~0xFUL) | 0x8;       /* PB0: wejście z rezystorem ... */
    GPIOB->BSRR = 0x0001;                           /* ... podciągającym */
    AFIO->EXTICR[0] = (AFIO->EXTICR[0] & ~0xFUL) | 0x1;     /* linia 0 należy do portu B */
    EXTI->FTSR |= 0x0001;               /* zbocze opadające */
    EXTI->PR = 0x0001;                  /* skasuj flagę: zapis jedynki */
    EXTI->IMR |= 0x0001;                /* maska źródła w EXTI */
    NVIC_SetPriority(EXTI0_IRQn, 3);
    NVIC_EnableIRQ(EXTI0_IRQn);         /* maska źródła w NVIC */
}

void EXTI0_IRQHandler(void)
{
    EXTI->PR = 0x0001;                  /* flagę kasuje program */
    nacisniecie = 1;
}
#endif

int main(void)
{
    uint8_t licznik = 0;

    start_init();
    wyslij_tekst("przycisk\r\n");
    przycisk_init();
    PRZERWANIA_WLACZ();                 /* zezwolenie globalne na końcu */
    for (;;) {
        if (nacisniecie) {
            nacisniecie = 0;            /* jeden bajt, jedna flaga: zapis jest atomowy */
            licznik++;
            pokaz_bajt(licznik);
        }
        czekaj_ms(1);
    }
}
