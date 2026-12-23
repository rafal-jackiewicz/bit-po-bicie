/* Rozdział 33.6: UART klasycznego 8051 (np. AT89S52) z kwarcem 11,0592 MHz.
   Prędkość wyznacza Timer 1 w trybie 2: B = f_osc / (12 * 32 * (256 - TH1)), a z bitem
   SMOD dwa razy więcej. Używa tylko rejestrów klasycznego 8051. */
#include <stdint.h>
#include <8052.h>
#include "predkosc.h"
#include "zalozenia.h"

#define F_OSC       11059200UL
#define PREDKOSC    9600UL
#define N           UART_PODZIAL(F_OSC, 384UL, PREDKOSC)    /* 12 * 32 = 384; wychodzi 3 */
ZALOZENIE(N >= 1UL && N <= 256UL, podzial_miesci_sie_w_TH1);
ZALOZENIE(N * 384UL * PREDKOSC == F_OSC, predkosc_dokladna);

static void uart_init(void)
{
    SCON = 0x50;                        /* SM0 SM1 = 01: tryb 1; REN = 1: odbiornik włączony */
    PCON &= 0x7F;                       /* SMOD = 0 */
    TMOD = (TMOD & 0x0F) | 0x20;        /* Timer 1: tryb 2, 8 bitów z przeładowaniem */
    TH1 = (uint8_t)(256UL - N);         /* 0xFD */
    TL1 = (uint8_t)(256UL - N);
    TR1 = 1;
}

static void wyslij(uint8_t bajt)
{
    SBUF = bajt;                        /* zapis do SBUF rozpoczyna nadawanie */
    while (!TI) {                       /* TI: ramka wysłana */
    }
    TI = 0;                             /* flagę kasuje program */
}

static uint8_t odbierz(void)
{
    while (!RI) {                       /* RI: ramka odebrana */
    }
    RI = 0;
    return SBUF;
}

int main(void)
{
    uart_init();
    while (1) {
        wyslij(odbierz());              /* echo */
    }
}
