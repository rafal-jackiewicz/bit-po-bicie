/* Dodatek B: czytanie asemblera czterech rdzeni.
   Dwanaście krótkich funkcji zapisanych tak samo w C dla czterech układów. Program nie robi
   nic pożytecznego: służy do obejrzenia listingów (make listingi). Każda funkcja pokazuje
   jeden temat dodatku: dostęp do pamięci, dodawanie z przeniesieniem, test bitu, porównanie
   ze skokiem, pętlę, wywołanie funkcji i wycinanie pola bitowego. */
#include <stdint.h>
#include "start.h"

#if defined(__SDCC)                                     /* STC8H8K64U */
#include "stc8h.h"
#define OSOBNO
#define PORT_DIOD       P2
#define PORT_WEJ        P3
#elif defined(__AVR__)                                  /* ATmega328P */
#include <avr/io.h>
#define OSOBNO          __attribute__((noinline))
#define PORT_DIOD       PORTB
#define PORT_WEJ        PINC
#elif defined(__XC8)                                    /* PIC18F45K22 */
#include <xc.h>
#define OSOBNO
#define PORT_DIOD       LATD
#define PORT_WEJ        PORTB
#else                                                   /* Blue Pill */
#include "stm32f103xb.h"
#define OSOBNO          __attribute__((noinline))
#define PORT_DIOD       GPIOA->ODR
#define PORT_WEJ        GPIOB->IDR
#endif

volatile uint8_t  licznik8;             /* zmienne w pamięci RAM */
volatile uint16_t licznik16;
volatile uint8_t  wynik;

struct konfiguracja {                   /* trzy pola w jednym słowie (-> 13.8) */
    unsigned int tryb     : 4;
    unsigned int dzielnik : 6;
    unsigned int reszta   : 6;
};
volatile struct konfiguracja konfig;

uint8_t  dodaj8(uint8_t a, uint8_t b) OSOBNO;
uint16_t dodaj16(uint16_t a, uint16_t b) OSOBNO;
void     zwieksz(void) OSOBNO;
void     ustaw_i_wyzeruj(void) OSOBNO;
void     czekaj_na_przycisk(void) OSOBNO;
uint8_t  wiekszy(uint8_t a, uint8_t b) OSOBNO;
uint8_t  suma(const uint8_t *t, uint8_t n) OSOBNO;
uint16_t wolaj(uint8_t x) OSOBNO;
uint8_t  pole(uint16_t r) OSOBNO;
uint16_t wstaw(uint16_t r, uint8_t v) OSOBNO;
void     wpisz_dzielnik(uint8_t v) OSOBNO;
int16_t  przez_cztery(int16_t x) OSOBNO;

uint8_t  dodaj8(uint8_t a, uint8_t b)       { return (uint8_t)(a + b); }
uint16_t dodaj16(uint16_t a, uint16_t b)    { return (uint16_t)(a + b); }
void     zwieksz(void)                      { licznik8++; licznik16++; }
void     ustaw_i_wyzeruj(void)              { PORT_DIOD |= 0x01; PORT_DIOD &= (uint8_t)~0x02; }
void     czekaj_na_przycisk(void)           { while (PORT_WEJ & 0x10) { } }
uint8_t  wiekszy(uint8_t a, uint8_t b)      { if (a > b) { return a; } return b; }

uint8_t suma(const uint8_t *t, uint8_t n)
{
    uint8_t s = 0;
    while (n--) {
        s = (uint8_t)(s + *t++);
    }
    return s;
}

uint16_t wolaj(uint8_t x)                   { return (uint16_t)(dodaj16(x, 1000) + licznik16); }
uint8_t  pole(uint16_t r)                   { return (uint8_t)((r >> 4) & 0x3F); }
uint16_t wstaw(uint16_t r, uint8_t v)       { return (uint16_t)((r & ~(0x3FU << 4)) | ((v & 0x3FU) << 4)); }
void     wpisz_dzielnik(uint8_t v)          { konfig.dzielnik = v; }
int16_t  przez_cztery(int16_t x)            { return (int16_t)(x >> 2); }

static const uint8_t dane[4] = { 1, 2, 3, 4 };

int main(void)
{
    start_init();
    wynik = dodaj8(licznik8, 3);
    licznik16 = dodaj16(licznik16, 0x1234);
    zwieksz();
    ustaw_i_wyzeruj();
    czekaj_na_przycisk();
    wynik = wiekszy(licznik8, 7);
    wynik = suma(dane, 4);
    licznik16 = wolaj(licznik8);
    wynik = pole(licznik16);
    licznik16 = wstaw(licznik16, wynik);
    wpisz_dzielnik(wynik);
    licznik16 = (uint16_t)przez_cztery((int16_t)licznik16);
    pokaz_bajt(wynik);
    for (;;) {
    }
}
