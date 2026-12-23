/* Rozdział 29: dwa źródła przerwań do prób, takie same w każdej rodzinie.
   Oba są przerwaniami zewnętrznymi i oba można zgłosić programowo, bez dotykania pinów.
   Źródło 2 ma wyższy priorytet niż źródło 1 (w ATmega: niższy numer wektora).

                 STC8H8K64U     ATmega328P     PIC18F45K22     Blue Pill
     źródło 1    INT0 (P3.2)    INT1 (PD3)     INT1 (RB1)      EXTI0 (PB0)
     źródło 2    INT1 (P3.3)    INT0 (PD2)     INT0 (RB0)      EXTI1 (PB1)

   ZRODLA_INIT()            ustawia zbocze opadające, priorytety i zezwolenia obu źródeł;
                            zezwolenie globalne włącza osobno PRZERWANIA_WLACZ() z sekcja.h
   WYZWOL_1(), WYZWOL_2()   zgłaszają przerwanie programowo
   KASUJ_1(), KASUJ_2()     kasują flagę tam, gdzie sprzęt nie robi tego sam
   OBSLUGA_1, OBSLUGA_2     nagłówki procedur obsługi; program dopisuje do nich ciało
   Plik włączamy w jednym pliku .c programu, bo dla PIC zawiera definicje funkcji. */
#ifndef ZRODLA_H
#define ZRODLA_H
#include "sekcja.h"

#if defined(__SDCC)                 /* ---------------- STC8H8K64U ---------------- */
#include "stc8h.h"
/* IT0, IT1 = 1: zbocze opadające; PX1 = 1: INT1 ma wyższy priorytet; EX0, EX1: zezwolenia */
#define ZRODLA_INIT()       do { IT0 = 1; IT1 = 1; PX1 = 1; EX0 = 1; EX1 = 1; } while (0)
#define WYZWOL_1()          (IE0 = 1)               /* flagę zgłoszenia można ustawić programowo */
#define WYZWOL_2()          (IE1 = 1)
#define KASUJ_1()           ((void)0)               /* sprzęt kasuje IE0 przy wejściu do obsługi */
#define KASUJ_2()           ((void)0)
#define ZABLOKUJ_1()        (EX0 = 0)
#define OBSLUGA_1           void obsluga_1(void) __interrupt(0)     /* wektor 0: INT0 */
#define OBSLUGA_2           void obsluga_2(void) __interrupt(2)     /* wektor 2: INT1 */
OBSLUGA_1;
OBSLUGA_2;

#elif defined(__AVR__)              /* ---------------- ATmega328P ---------------- */
#include <avr/io.h>
#include <avr/interrupt.h>
/* EICRA = 1010: oba zboczem opadającym; EIFR = 11: skasuj stare zgłoszenia; EIMSK: zezwolenia.
   PD2 i PD3 są wyjściami linijki diod. Przerwanie INTx działa także na pinie wyjściowym,
   więc zbocze opadające wytwarza sam program. */
#define ZRODLA_INIT()       do { EICRA = 0x0A; EIFR = 0x03; EIMSK = 0x03; } while (0)
#define WYZWOL_1()          do { PORTD |= 0x08; PORTD &= ~0x08; } while (0)
#define WYZWOL_2()          do { PORTD |= 0x04; PORTD &= ~0x04; } while (0)
#define KASUJ_1()           ((void)0)               /* sprzęt kasuje INTF1 przy wejściu */
#define KASUJ_2()           ((void)0)
#define ZABLOKUJ_1()        (EIMSK &= ~0x02)
#define OBSLUGA_1           ISR(INT1_vect)
#define OBSLUGA_2           ISR(INT0_vect)

#elif defined(__XC8)                /* ---------------- PIC18F45K22 ---------------- */
#include <xc.h>
/* IPEN = 1: dwa poziomy priorytetu; INT1IP = 0: INT1 na niskim (INT0 jest zawsze na wysokim);
   GIEL = 1: zezwolenie na cały poziom niski */
#define ZRODLA_INIT()       do { ANSELB &= ~0x03; TRISB |= 0x03; \
                                 INTCON2bits.INTEDG0 = 0; INTCON2bits.INTEDG1 = 0; \
                                 RCONbits.IPEN = 1; INTCON3bits.INT1IP = 0; \
                                 INTCONbits.INT0IF = 0; INTCON3bits.INT1IF = 0; \
                                 INTCONbits.INT0IE = 1; INTCON3bits.INT1IE = 1; \
                                 INTCONbits.GIEL = 1; } while (0)
#define WYZWOL_1()          (INTCON3bits.INT1IF = 1)
#define WYZWOL_2()          (INTCONbits.INT0IF = 1)
#define KASUJ_1()           (INTCON3bits.INT1IF = 0)    /* flagi kasuje program */
#define KASUJ_2()           (INTCONbits.INT0IF = 0)
#define ZABLOKUJ_1()        (INTCON3bits.INT1IE = 0)
#define OBSLUGA_1           static void obsluga_1(void)
#define OBSLUGA_2           static void obsluga_2(void)
OBSLUGA_1;
OBSLUGA_2;

/* PIC18 ma dwa wektory, po jednym na poziom priorytetu. Procedura sama sprawdza,
   które źródło zgłosiło przerwanie: flaga ustawiona i zezwolenie włączone. */
void __interrupt(high_priority) przerwania_wysokie(void)
{
    if (INTCONbits.INT0IF && INTCONbits.INT0IE) {
        obsluga_2();
    }
}

void __interrupt(low_priority) przerwania_niskie(void)
{
    if (INTCON3bits.INT1IF && INTCON3bits.INT1IE) {
        obsluga_1();
    }
}

#else                               /* ---------------- Blue Pill ---------------- */
#include "stm32f103xb.h"
/* linie EXTI0 i EXTI1 przypisane do portu B, zbocze opadające, zezwolenia w EXTI i w NVIC;
   priorytet: mniejsza liczba = ważniejsze */
#define ZRODLA_INIT()       do { RCC->APB2ENR |= RCC_APB2ENR_IOPBEN | RCC_APB2ENR_AFIOEN; \
                                 AFIO->EXTICR[0] = (AFIO->EXTICR[0] & ~0xFFUL) | 0x11; \
                                 EXTI->FTSR |= 0x03; EXTI->PR = 0x03; EXTI->IMR |= 0x03; \
                                 NVIC_SetPriority(EXTI0_IRQn, 2); \
                                 NVIC_SetPriority(EXTI1_IRQn, 1); \
                                 NVIC_EnableIRQ(EXTI0_IRQn); NVIC_EnableIRQ(EXTI1_IRQn); } while (0)
#define WYZWOL_1()          (EXTI->SWIER = 0x01)    /* rejestr programowego zgłoszenia */
#define WYZWOL_2()          (EXTI->SWIER = 0x02)
#define KASUJ_1()           (EXTI->PR = 0x01)       /* flagę kasuje zapis jedynki (-> 15.7) */
#define KASUJ_2()           (EXTI->PR = 0x02)
#define ZABLOKUJ_1()        (EXTI->IMR &= ~0x01UL)
#define OBSLUGA_1           void EXTI0_IRQHandler(void)
#define OBSLUGA_2           void EXTI1_IRQHandler(void)
#endif

#endif
