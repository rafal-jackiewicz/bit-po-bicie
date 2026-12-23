/* Rozdział 27: ten sam bit na cztery sposoby.
   Sześć operacji na bitach zapisanych tak samo w C dla czterech układów. Plik służy do obejrzenia
   kodu maszynowego (podrozdziały 27.1 i 27.2): po zbudowaniu porównujemy listingi.
   Na płytce program zapala diody 0 i 1 linijki i miga diodą 2. */
#include <stdint.h>
#include "start.h"

#if defined(__SDCC)                                     /* STC8H8K64U: diody na porcie P2 */
#include "stc8h.h"
#define OSOBNO
#define PORT_DIOD       P2
#define REJESTR_DALEKI  P2PU            /* rejestr rozszerzony w przestrzeni xdata (-> 22.7) */
#define PRZYGOTUJ()     (P_SW2 |= EAXFR)
#elif defined(__AVR__)                                  /* ATmega328P: diody 0 i 1 na porcie B */
#include <avr/io.h>
#define OSOBNO          __attribute__((noinline))
#define PORT_DIOD       PORTB
#define REJESTR_DALEKI  TCCR1B          /* adres 0x81: poza zasięgiem instrukcji sbi, in, out */
#define PRZYGOTUJ()     ((void)0)
#elif defined(__XC8)                                    /* PIC18F45K22: diody na porcie D */
#include <xc.h>
#define OSOBNO
#define PORT_DIOD       LATD
#define REJESTR_DALEKI  ANSELD          /* adres 0xF3B: poza bankiem dostępowym (-> 24.2) */
#define PRZYGOTUJ()     ((void)0)
#else                                                   /* Blue Pill: diody na porcie A */
#include "stm32f103xb.h"
#define OSOBNO          __attribute__((noinline))
#define PORT_DIOD       GPIOA->ODR
#define REJESTR_DALEKI  TIM2->CR1       /* w Cortex-M wszystkie rejestry są równie daleko */
#define PRZYGOTUJ()     (RCC->APB1ENR |= RCC_APB1ENR_TIM2EN)
#endif

static volatile uint8_t flagi;          /* zwykła zmienna w pamięci RAM */
static volatile uint8_t numer = 2;      /* numer bitu znany dopiero w czasie pracy programu */

static void ustaw_bit(void) OSOBNO;
static void ustaw_dwa_bity(void) OSOBNO;
static void przelacz_bit(void) OSOBNO;
static void ustaw_bit_o_numerze(void) OSOBNO;
static void ustaw_flage(void) OSOBNO;
static void ustaw_w_dalekim(void) OSOBNO;

static void ustaw_bit(void)             { PORT_DIOD |= 0x01; }
static void ustaw_dwa_bity(void)        { PORT_DIOD |= 0x03; }
static void przelacz_bit(void)          { PORT_DIOD ^= 0x04; }
static void ustaw_bit_o_numerze(void)   { PORT_DIOD |= (uint8_t)(1U << numer); }
static void ustaw_flage(void)           { flagi |= 0x02; }
static void ustaw_w_dalekim(void)       { REJESTR_DALEKI |= 0x01; }

int main(void)
{
    start_init();
    wyslij_tekst("bit: diody 0 i 1 swieca, dioda 2 miga\r\n");
    pokaz_bajt(0);
    PRZYGOTUJ();
    ustaw_bit();
    ustaw_dwa_bity();
    ustaw_bit_o_numerze();
    ustaw_flage();
    ustaw_w_dalekim();
    for (;;) {
        przelacz_bit();
        czekaj_ms(250);
    }
}
