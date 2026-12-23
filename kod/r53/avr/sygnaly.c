/* Rozdział 53.5: trzy magistrale do obejrzenia analizatorem stanów. Tylko ATmega328P.
   Program w kółko nadaje programowo, bez układów peryferyjnych UART, SPI i TWI:
     UART  PD3            pytanie o pomiar z rozdziału 52: A5 52 02 02 00 88 6E; 9615 b/s, 8N1
     SPI   PB2 = CS, PB5 = SCK, PB3 = MOSI, PB4 = MISO      tryb 0: bajty D0 00 (odczyt 0xD0)
     I2C   PC4 = SDA, PC5 = SCL       zapis 0x25 do rejestru 0xF4 układu 0x76, potem to samo
                                      do układu 0x77, którego na magistrali nie ma
   Czas bitu UART odmierza Timer 0: 16 MHz / 8 / 208 = 9615 b/s (-> 33.3). */
#include <stdint.h>
#include <avr/io.h>
#include "suart.h"

#define PIN_B(maska, poziom) \
    do { if (poziom) PORTB |= (maska); else PORTB &= (uint8_t)~(maska); } while (0)
#define SPI_SCK(poziom)     PIN_B(0x20, poziom)
#define SPI_MOSI(poziom)    PIN_B(0x08, poziom)
#define SPI_MISO()          (PINB & 0x10)
#include "spi_prog.h"

/* Linie I2C: w rejestrze PORTC zostają zera; „0” to pin jako wyjście, „1” to pin jako wejście */
#define I2C_SDA(poziom)     do { if (poziom) DDRC &= (uint8_t)~0x10; else DDRC |= 0x10; } while (0)
#define I2C_SCL(poziom)     do { if (poziom) DDRC &= (uint8_t)~0x20; else DDRC |= 0x20; } while (0)
#define I2C_SDA_CZYTAJ()    (PINC & 0x10)
#define I2C_SCL_CZYTAJ()    (PINC & 0x20)
#define I2C_ZWLOKA()        zwloka()

static void zwloka(void)                /* około 2,5 us; razem z kodem daje zegar około 65 kHz */
{
    volatile uint8_t i;

    for (i = 0; i < 4; i++) {
    }
}
#include "i2c_prog.h"

static void czekaj_bit(void)            /* do końca bieżącego bitu UART */
{
    while ((TIFR0 & (1 << OCF0A)) == 0) {
    }
    TIFR0 = (1 << OCF0A);               /* flagę kasuje wpisanie jedynki (-> 15.7) */
}

static void uart_nadaj(uint8_t bajt)
{
    suart_nad_t n;
    uint8_t i;

    suart_nadaj(&n, bajt);
    for (i = 0; i < 10; i++) {
        czekaj_bit();
        if (suart_nad_krok(&n)) {
            PORTD |= 0x08;
        } else {
            PORTD &= (uint8_t)~0x08;
        }
    }
}

static uint8_t i2c_zapisz(uint8_t adres, uint8_t rejestr, uint8_t wartosc)
{
    uint8_t nack;

    i2c_start();
    nack = i2c_wyslij((uint8_t)(adres << 1));           /* bit 0 = 0: zapis */
    if (!nack) {
        nack = i2c_wyslij(rejestr);
    }
    if (!nack) {
        nack = i2c_wyslij(wartosc);
    }
    i2c_stop();
    return nack;
}

int main(void)
{
    static const uint8_t pytanie[7] = { 0xA5, 0x52, 0x02, 0x02, 0x00, 0x88, 0x6E };
    uint8_t i;

    PORTD |= 0x08;                      /* UART w spoczynku: stan wysoki */
    DDRD |= 0x08;
    PORTB |= 0x04;                      /* CS nieaktywne */
    DDRB |= 0x2C;                       /* CS, MOSI, SCK jako wyjścia */
    TCCR0A = (1 << WGM01);              /* Timer 0: tryb CTC */
    OCR0A = 207;
    TCCR0B = (1 << CS01);               /* preskaler 8 */
    while (1) {
        for (i = 0; i < 20; i++) {      /* dwa znaki ciszy przed ramką */
            czekaj_bit();
        }
        for (i = 0; i < 7; i++) {
            uart_nadaj(pytanie[i]);
        }
        czekaj_bit();

        spi_prog_spoczynek(0);
        PORTB &= (uint8_t)~0x04;        /* CS aktywne */
        (void)spi_prog_transfer(0, 0xD0);
        (void)spi_prog_transfer(0, 0x00);
        PORTB |= 0x04;

        (void)i2c_zapisz(0x76, 0xF4, 0x25);
        (void)i2c_zapisz(0x77, 0xF4, 0x25);
    }
}
