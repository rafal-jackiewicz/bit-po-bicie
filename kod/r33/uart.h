/* Rozdział 33.5–33.10: UART na przerwaniach z dwoma buforami kołowymi, cztery rodziny.
   Wspólna część: bufory, liczniki błędów i funkcje dla pętli głównej.
   Część sprzętowa każdej rodziny dostarcza: uart_init(), uart_nadawaj() i procedury obsługi.
   Ramka 8N1, prędkość UART_PREDKOSC. Linie: te same, których używa zestaw (rozdział 2.9). */
#ifndef UART_H
#define UART_H
#include <stdint.h>
#include "bufor.h"
#include "sekcja.h"
#include "predkosc.h"
#include "zalozenia.h"

#ifndef UART_PREDKOSC
#define UART_PREDKOSC   9600UL
#endif

static bufor_t uart_odebrane;           /* wstawia przerwanie odbiornika, pobiera pętla główna */
static bufor_t uart_do_wyslania;        /* wstawia pętla główna, pobiera przerwanie nadajnika */

static volatile uint8_t uart_bledy_ramki;       /* bit stopu miał stan niski */
static volatile uint8_t uart_bledy_przepelnienia;   /* sprzęt zgubił bajt: nie odczytano na czas */
static volatile uint8_t uart_zgubione;          /* bufor programu był pełny */

static void uart_nadawaj(void);         /* część sprzętowa: uruchom nadawanie z bufora */

/* Pobierz odebrany bajt: 1 = jest, 0 = nic nie czeka. Funkcje bufora wołamy w sekcji
   krytycznej, bo na 8051 funkcja wywołana naraz z przerwania i z pętli głównej
   pomyliłaby swoje argumenty (-> 29.10). */
static uint8_t uart_odbierz(uint8_t *bajt)
{
    sekcja_t s;
    uint8_t jest;

    SEKCJA_START(s);
    jest = bufor_pobierz(&uart_odebrane, bajt);
    SEKCJA_KONIEC(s);
    return jest;
}

/* Wstaw bajt do wysłania: 1 = przyjęty, 0 = bufor pełny. Nie czeka. */
static uint8_t uart_wyslij(uint8_t bajt)
{
    sekcja_t s;
    uint8_t przyjety;

    SEKCJA_START(s);
    przyjety = bufor_wstaw(&uart_do_wyslania, bajt);
    if (przyjety) {
        uart_nadawaj();
    }
    SEKCJA_KONIEC(s);
    return przyjety;
}

static void uart_tekst(const char *s)   /* wersja czekająca na miejsce w buforze */
{
    while (*s) {
        if (uart_wyslij((uint8_t)*s)) {
            s++;
        }
    }
}

#if defined(__SDCC)     /* ===== STC8H8K64U: UART1, prędkość z Timera 1 ======================= */
#include "stc8h.h"

#define F_CLK           24000000UL
#define UART_N          UART_PODZIAL(F_CLK, 4UL, UART_PREDKOSC)     /* B = f_clk / (4 * n) */
ZALOZENIE(UART_N >= 1UL && UART_N <= 65536UL, podzial_uart);

static volatile uint8_t uart_nadaje;    /* 1 = trwa nadawanie, przerwanie TI samo weźmie następny */

static void uart_init(void)
{
    bufor_init(&uart_odebrane);
    bufor_init(&uart_do_wyslania);
    SCON = 0x50;                        /* tryb 1: 8 bitów, zmienna prędkość; REN: odbiornik */
    PCON |= 0x40;                       /* SMOD0: bit SM0 pokazuje odtąd błąd ramki (FE) */
    AUXR |= 0x40;                       /* Timer 1 taktowany bez podziału przez 12 */
    AUXR &= ~0x01;                      /* prędkość UART1 wyznacza Timer 1 */
    TMOD &= 0x0F;                       /* Timer 1: 16 bitów z automatycznym przeładowaniem */
    TL1 = (uint8_t)((65536UL - UART_N) & 0xFFU);
    TH1 = (uint8_t)((65536UL - UART_N) >> 8);
    TR1 = 1;
    ES = 1;                             /* przerwanie UART1 */
}

static void uart_nadawaj(void)
{
    if (!uart_nadaje) {                 /* 8051 zgłasza TI dopiero po wysłaniu bajtu, */
        uart_nadaje = 1;                /* więc pierwsze przerwanie wywołujemy sami */
        TI = 1;
    }
}

void uart_obsluga(void) __interrupt(4)  /* jeden wektor dla odbioru i nadawania */
{
    uint8_t bajt;

    if (RI) {
        RI = 0;                         /* flagi kasuje program */
        bajt = SBUF;
        if (SM0) {                      /* FE: zły bit stopu */
            SM0 = 0;
            uart_bledy_ramki++;
        } else if (!bufor_wstaw(&uart_odebrane, bajt)) {
            uart_zgubione++;
        }
    }
    if (TI) {
        TI = 0;
        if (bufor_pobierz(&uart_do_wyslania, &bajt)) {
            SBUF = bajt;
        } else {
            uart_nadaje = 0;
        }
    }
}

#elif defined(__AVR__)  /* ===== ATmega328P: USART0 =========================================== */
#include <avr/io.h>
#include <avr/interrupt.h>

#define F_CLK           16000000UL
#define UART_N          UART_PODZIAL(F_CLK, 16UL, UART_PREDKOSC)    /* B = f_clk / (16 * n) */
ZALOZENIE(UART_N >= 1UL && UART_N <= 4096UL, podzial_uart);

static void uart_init(void)
{
    bufor_init(&uart_odebrane);
    bufor_init(&uart_do_wyslania);
    UBRR0 = (uint16_t)(UART_N - 1UL);
    UCSR0A = 0;                                 /* U2X0 = 0: nadpróbkowanie x16 */
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);     /* 8 bitów danych, bez parzystości, 1 bit stopu */
    UCSR0B = (1 << RXCIE0) | (1 << RXEN0) | (1 << TXEN0);
}

static void uart_nadawaj(void)
{
    UCSR0B |= (1 << UDRIE0);            /* przerwanie „rejestr nadajnika pusty” */
}

ISR(USART_RX_vect)
{
    uint8_t stan = UCSR0A;              /* flagi błędów trzeba odczytać przed UDR0 */
    uint8_t bajt = UDR0;                /* odczyt kasuje RXC0 i flagi tego bajtu */

    if (stan & (1 << DOR0)) {
        uart_bledy_przepelnienia++;
    }
    if (stan & (1 << FE0)) {
        uart_bledy_ramki++;
    } else if (!bufor_wstaw(&uart_odebrane, bajt)) {
        uart_zgubione++;
    }
}

ISR(USART_UDRE_vect)
{
    uint8_t bajt;

    if (bufor_pobierz(&uart_do_wyslania, &bajt)) {
        UDR0 = bajt;
    } else {
        UCSR0B &= (uint8_t)~(1 << UDRIE0);      /* nic do wysłania: wyłącz to przerwanie */
    }
}

#elif defined(__XC8)    /* ===== PIC18F45K22: EUSART1 ========================================= */
#include <xc.h>

#define F_OSC           16000000UL
#define UART_N          UART_PODZIAL(F_OSC, 4UL, UART_PREDKOSC)     /* BRG16 = 1, BRGH = 1 */
ZALOZENIE(UART_N >= 1UL && UART_N <= 65536UL, podzial_uart);

static void uart_init(void)
{
    bufor_init(&uart_odebrane);
    bufor_init(&uart_do_wyslania);
    BAUDCON1 = 0x08;                    /* BRG16: 16-bitowy generator prędkości */
    SPBRGH1 = (uint8_t)((UART_N - 1UL) >> 8);
    SPBRG1 = (uint8_t)(UART_N - 1UL);
    TXSTA1 = 0x24;                      /* TXEN: nadajnik; BRGH: tryb szybki */
    RCSTA1 = 0x90;                      /* SPEN: port szeregowy; CREN: odbiór ciągły */
    PIE1bits.RC1IE = 1;                 /* przerwanie odbiornika */
    INTCONbits.PEIE = 1;
}

static void uart_nadawaj(void)
{
    PIE1bits.TX1IE = 1;                 /* TX1IF jest ustawiona zawsze, gdy TXREG1 jest pusty */
}

void __interrupt() obsluga(void)
{
    uint8_t stan, bajt;

    if (PIR1bits.RC1IF) {
        stan = RCSTA1;                  /* FERR dotyczy bajtu, który zaraz odczytamy */
        bajt = RCREG1;                  /* odczyt kasuje RC1IF */
        if (stan & 0x02) {              /* OERR: odbiornik stanął; rusza po wyzerowaniu CREN */
            RCSTA1bits.CREN = 0;
            RCSTA1bits.CREN = 1;
            uart_bledy_przepelnienia++;
        }
        if (stan & 0x04) {              /* FERR */
            uart_bledy_ramki++;
        } else if (!bufor_wstaw(&uart_odebrane, bajt)) {
            uart_zgubione++;
        }
    }
    if (PIE1bits.TX1IE && PIR1bits.TX1IF) {
        if (bufor_pobierz(&uart_do_wyslania, &bajt)) {
            TXREG1 = bajt;
        } else {
            PIE1bits.TX1IE = 0;
        }
    }
}

#else                   /* ===== Blue Pill: USART1 ============================================ */
#include "stm32f103xb.h"

#define F_CLK           8000000UL
#define UART_N          UART_PODZIAL(F_CLK, 1UL, UART_PREDKOSC)     /* BRR = f_clk / B */
ZALOZENIE(UART_N >= 16UL && UART_N <= 65535UL, podzial_uart);

static void uart_init(void)
{
    bufor_init(&uart_odebrane);
    bufor_init(&uart_do_wyslania);
    USART1->BRR = UART_N;               /* 12 bitów części całkowitej, 4 bity szesnastych */
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;
    NVIC_EnableIRQ(USART1_IRQn);        /* PA10 (RX) jest po resecie wejściem pływającym */
}

static void uart_nadawaj(void)
{
    USART1->CR1 |= USART_CR1_TXEIE;     /* przerwanie „rejestr nadajnika pusty” */
}

void USART1_IRQHandler(void)
{
    uint32_t stan = USART1->SR;
    uint8_t bajt;

    if (stan & (USART_SR_RXNE | USART_SR_ORE | USART_SR_FE)) {
        bajt = (uint8_t)USART1->DR;     /* odczyt SR, a potem DR kasuje flagi odbiornika */
        if (stan & USART_SR_ORE) {
            uart_bledy_przepelnienia++;
        }
        if (stan & USART_SR_FE) {
            uart_bledy_ramki++;
        } else if ((stan & USART_SR_RXNE) && !bufor_wstaw(&uart_odebrane, bajt)) {
            uart_zgubione++;
        }
    }
    if ((USART1->CR1 & USART_CR1_TXEIE) && (stan & USART_SR_TXE)) {
        if (bufor_pobierz(&uart_do_wyslania, &bajt)) {
            USART1->DR = bajt;
        } else {
            USART1->CR1 &= ~USART_CR1_TXEIE;
        }
    }
}

#endif
#endif
