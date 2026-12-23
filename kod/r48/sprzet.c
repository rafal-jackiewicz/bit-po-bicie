/* Rozdział 48.7: prawdziwy wyświetlacz 16 x 2 ze sterownikiem HD44780 na czterech układach.
   Połączenia (nóżka R/W wyświetlacza do masy, D0...D3 wyświetlacza niepodłączone):
                    D4...D7        RS      E
     ATmega328P     PC0...PC3      PC4     PC5
     PIC18F45K22    RB0...RB3      RB4     RB5
     STC8H8K64U     P0.0...P0.3    P0.4    P0.5
   STC8H: port P0, bo STC8H8K64U nie ma pinu P1.2 (-> 28.4).
     Blue Pill      PB12...PB15    PB10    PB11
   Program wypisuje napis i licznik sekund. Ten plik jest tylko kompilowany: nie mamy symulatora
   wyświetlacza, a rachunki i przebieg rozruchu sprawdza program ekran.c na modelu sterownika. */
#include <stdint.h>
#include "start.h"
#include "tekst.h"

#if defined(__AVR__)        /* ===== ATmega328P, 16 MHz ======================================== */
#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>

#define LCD_RS(x)           (PORTC = (uint8_t)((PORTC & ~(1U << 4)) | ((x) ? (1U << 4) : 0U)))
#define LCD_E(x)            (PORTC = (uint8_t)((PORTC & ~(1U << 5)) | ((x) ? (1U << 5) : 0U)))
#define LCD_DANE(p)         (PORTC = (uint8_t)((PORTC & 0xF0U) | ((p) & 0x0FU)))
#define LCD_CZEKAJ_US(us)   _delay_us(us)

static void piny_init(void)
{
    DDRC |= 0x3F;                       /* PC0...PC5: wyjścia (-> 28.6) */
}

#elif defined(__XC8)        /* ===== PIC18F45K22, 16 MHz ======================================= */
#include <xc.h>
#define _XTAL_FREQ 16000000UL

#define LCD_RS(x)           (LATBbits.LATB4 = (x) ? 1 : 0)
#define LCD_E(x)            (LATBbits.LATB5 = (x) ? 1 : 0)
#define LCD_DANE(p)         (LATB = (uint8_t)((LATB & 0xF0U) | ((p) & 0x0FU)))
#define LCD_CZEKAJ_US(us)   __delay_us(us)

static void piny_init(void)
{
    ANSELB &= 0xC0;                     /* RB0...RB5 cyfrowe (-> 28.7) */
    LATB &= 0xC0;
    TRISB &= 0xC0;                      /* RB0...RB5: wyjścia */
}

#elif defined(__SDCC)       /* ===== STC8H8K64U, 24 MHz ======================================== */
#include "stc8h.h"

/* Pętla odmierza czas z grubsza: jeden obieg trwa co najmniej 1 us przy 24 MHz.
   Dłuższe czasy odmierza timer zestawu startowego, z zaokrągleniem w górę do 1 ms. */
static void czekaj_us(uint16_t us)
{
    volatile uint8_t i;

    if (us >= 1000U) {
        czekaj_ms((uint16_t)(us / 1000U + 1U));
        return;
    }
    while (us--) {
        for (i = 0; i < 2U; i++) {
        }
    }
}

#define LCD_RS(x)           (P0 = (uint8_t)((P0 & ~0x10U) | ((x) ? 0x10U : 0U)))
#define LCD_E(x)            (P0 = (uint8_t)((P0 & ~0x20U) | ((x) ? 0x20U : 0U)))
#define LCD_DANE(p)         (P0 = (uint8_t)((P0 & 0xF0U) | ((p) & 0x0FU)))
#define LCD_CZEKAJ_US(us)   czekaj_us(us)

static void piny_init(void)
{
    P0M1 &= 0xC0;                       /* P0.0...P0.5: wyjścia przeciwsobne (-> 28.5) */
    P0M0 |= 0x3F;
}

#else                       /* ===== Blue Pill, 8 MHz ========================================== */
#include "stm32f1xx.h"

/* Jeden obieg pętli ze zmienną volatile trwa co najmniej 8 taktów, czyli 1 us przy 8 MHz.
   Przy zegarze 72 MHz liczbę obiegów trzeba pomnożyć przez 9. */
static void czekaj_us(uint32_t us)
{
    volatile uint32_t i;

    for (i = us; i != 0; i--) {
    }
}

/* Rejestr BSRR: bity 0...15 ustawiają piny, bity 16...31 je zerują; jeden zapis, bez
   sekwencji odczyt-modyfikacja-zapis (-> 28.8). Gdy ustawione są oba bity pinu, wygrywa
   ustawienie, więc najpierw zerujemy całą czwórkę, a potem ustawiamy wybrane piny. */
#define LCD_RS(x)           (GPIOB->BSRR = (x) ? (1UL << 10) : (1UL << 26))
#define LCD_E(x)            (GPIOB->BSRR = (x) ? (1UL << 11) : (1UL << 27))
#define LCD_DANE(p)         (GPIOB->BSRR = (0xFUL << 28) | ((uint32_t)((p) & 0x0FU) << 12))
#define LCD_CZEKAJ_US(us)   czekaj_us(us)

static void piny_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    GPIOB->CRH = (GPIOB->CRH & 0x000000FFUL) | 0x22222200UL;    /* PB10...PB15: wyjścia 2 MHz */
}
#endif

#include "lcd.h"

static const uint8_t stopien[8] = { 0x06, 0x09, 0x09, 0x06, 0x00, 0x00, 0x00, 0x00 };

int main(void)
{
    char t[U16_ZNAKOW], pole[6];
    uint16_t sekundy = 0;
    uint8_t n;

    start_init();
    piny_init();
    lcd_init();
    lcd_wlasny_znak(1, stopien);
    lcd_pozycja(0, 0);
    lcd_tekst("Bez printf 21\001C");
    while (1) {
        n = u16_na_tekst(sekundy, t);
        do_prawej(t, n, pole, 5, ' ');
        lcd_pozycja(1, 0);
        lcd_tekst("czas:");
        lcd_tekst(pole);
        lcd_tekst(" s");
        czekaj_ms(1000);
        sekundy++;
    }
}
