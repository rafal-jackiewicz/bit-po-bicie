/* Rozdział 28.4–28.9: cztery operacje na pinach w czterech rodzinach.
   Program ustawia przycisk (plytka.h), zapisuje bajt na linijkę diod, zmienia w nim pole
   trzech bitów, odczytuje stan pinów i wysyła rejestry konfiguracyjne przez UART.
   Na płytce: dioda 7 świeci, dopóki przycisk jest wciśnięty. */
#include <stdint.h>
#include "start.h"
#include "plytka.h"

#if defined(__SDCC)                 /* STC8H8K64U: diody na P2 */
#define DIODY_WYJSCIE()         P2                  /* odczyt P2 daje stan pinów */
#define DIODY_PINY()            P2
#define GRUPA_ZAPISZ(m, v)      (P2 = (P2 & ~(m)) | (v))
#define DIODA7_USTAW()          (P2_7 = 1)
#define DIODA7_ZERUJ()          (P2_7 = 0)
#elif defined(__AVR__)              /* ATmega328P: diody 2–7 na PD2–PD7, diody 0–1 na PB0–PB1 */
#define DIODY_WYJSCIE()         ((PORTD & 0xFC) | (PORTB & 0x03))
#define DIODY_PINY()            ((PIND & 0xFC) | (PINB & 0x03))
#define GRUPA_ZAPISZ(m, v)      (PORTD = (PORTD & ~(m)) | (v))
#define DIODA7_USTAW()          (PORTD |= 0x80)
#define DIODA7_ZERUJ()          (PORTD &= ~0x80)
#elif defined(__XC8)                /* PIC18F45K22: diody na porcie D */
#define DIODY_WYJSCIE()         LATD
#define DIODY_PINY()            PORTD
#define GRUPA_ZAPISZ(m, v)      (LATD = (LATD & ~(m)) | (v))
#define DIODA7_USTAW()          (LATDbits.LATD7 = 1)
#define DIODA7_ZERUJ()          (LATDbits.LATD7 = 0)
#else                               /* Blue Pill: diody na PA0–PA7 */
#include "gpio_stm32.h"
#define DIODY_WYJSCIE()         ((uint8_t)GPIOA->ODR)
#define DIODY_PINY()            ((uint8_t)GPIOA->IDR)
#define GRUPA_ZAPISZ(m, v)      (GPIOA->BSRR = ((uint32_t)(m) << 16) | (v))    /* jeden zapis */
#define DIODA7_USTAW()          (GPIOA->BSRR = 0x0080)
#define DIODA7_ZERUJ()          (GPIOA->BRR = 0x0080)
#endif

static void hex8(const char *opis, uint8_t x)
{
    uint8_t c = x >> 4;

    wyslij_tekst(opis);
    wyslij_znak((char)(c < 10 ? '0' + c : 'A' + c - 10));
    c = x & 0x0F;
    wyslij_znak((char)(c < 10 ? '0' + c : 'A' + c - 10));
}

#if !defined(__SDCC) && !defined(__AVR__) && !defined(__XC8)
static void hex32(const char *opis, uint32_t x)
{
    hex8(opis, (uint8_t)(x >> 24));
    hex8("", (uint8_t)(x >> 16));
    hex8("", (uint8_t)(x >> 8));
    hex8("", (uint8_t)x);
}

/* Kopie rejestrów w pamięci RAM: na nich sprawdzamy rachunek pozycji pól bez udziału sprzętu. */
static GPIO_TypeDef model_f1 = { 0x44444444, 0x44444444 };  /* CRL i CRH w stanie po resecie */
static gpio_f4_t model_f4;                                  /* port F411: wszystko wyzerowane */
#endif

int main(void)
{
    start_init();
    PRZYCISK_INIT();
    czekaj_ms(1);                                   /* podciąganie ładuje pojemność linii */

    pokaz_bajt(0xA5);
    hex8("zapis 0xA5: wyjscie 0x", DIODY_WYJSCIE());
    hex8(", piny 0x", DIODY_PINY());
    GRUPA_ZAPISZ(0x70, 0x30);                       /* pole bitów 6–4 := 011 */
    hex8("\r\npole 6-4 := 3: wyjscie 0x", DIODY_WYJSCIE());
    hex8(", piny 0x", DIODY_PINY());
    wyslij_tekst("\r\nprzycisk: ");
    wyslij_tekst(PRZYCISK_WCISNIETY() ? "wcisniety\r\n" : "zwolniony\r\n");

#if defined(__SDCC)
    hex8("P2M1 0x", P2M1);
    hex8(", P2M0 0x", P2M0);
    hex8(", P3M1 0x", P3M1);
    hex8(", P3M0 0x", P3M0);
#elif defined(__AVR__)
    hex8("DDRD 0x", DDRD);
    hex8(", DDRB 0x", DDRB);
    hex8(", DDRC 0x", DDRC);
    hex8(", PORTC 0x", PORTC);
#elif defined(__XC8)
    hex8("TRISD 0x", TRISD);
    hex8(", ANSELD 0x", ANSELD);
    hex8(", TRISB 0x", TRISB);
    hex8(", ANSELB 0x", ANSELB);
    hex8(", WPUB 0x", WPUB);
    hex8(", INTCON2 0x", INTCON2);
#else
    hex32("GPIOA->CRL 0x", GPIOA->CRL);
    hex32(", GPIOB->CRL 0x", GPIOB->CRL);
    f1_pin_tryb(&model_f1, 5, F1_WYJSCIE_OD);               /* pin 5: otwarty dren */
    f1_pin_tryb(&model_f1, 13, F1_WEJSCIE_REZYSTOR);        /* pin 13: wejście z rezystorem */
    hex32("\r\nmodel F103: CRL 0x", model_f1.CRL);
    hex32(", CRH 0x", model_f1.CRH);

    f4_pin_tryb(&model_f4, 5, F4_WYJSCIE, 1, F4_BEZ_REZYSTORA);     /* te same dwa piny w F411 */
    f4_pin_tryb(&model_f4, 13, F4_WEJSCIE, 0, F4_PODCIAGANIE);
    f4_pin_tryb(&model_f4, 9, F4_FUNKCJA, 0, F4_BEZ_REZYSTORA);     /* pin 9: funkcja numer 7 */
    f4_pin_funkcja(&model_f4, 9, 7);
    hex32("\r\nmodel F411: MODER 0x", model_f4.MODER);
    hex32(", OTYPER 0x", model_f4.OTYPER);
    hex32(", PUPDR 0x", model_f4.PUPDR);
    hex32(", AFR[1] 0x", model_f4.AFR[1]);
#endif
    wyslij_tekst("\r\n");

    for (;;) {
        if (PRZYCISK_WCISNIETY()) {
            DIODA7_USTAW();
        } else {
            DIODA7_ZERUJ();
        }
    }
}
