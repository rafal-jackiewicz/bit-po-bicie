/* Rozdział 34.2, 34.6: SPI programowe, układ nadrzędny, najstarszy bit pierwszy.
   Przed dołączeniem pliku program definiuje trzy makra dostępu do linii:
       SPI_SCK(poziom)     ustaw linię zegara
       SPI_MOSI(poziom)    ustaw linię danych wychodzących
       SPI_MISO()          odczytaj linię danych przychodzących (0 albo nie 0)
   Numer trybu: bit 1 = CPOL, bit 0 = CPHA. */
#ifndef SPI_PROG_H
#define SPI_PROG_H
#include <stdint.h>

#define SPI_CPOL(tryb)  ((uint8_t)(((tryb) >> 1) & 1U))     /* poziom zegara w spoczynku */
#define SPI_CPHA(tryb)  ((uint8_t)((tryb) & 1U))            /* 0: próbka na pierwszym zboczu */

/* Ustaw zegar w stanie spoczynku; wołać przed uaktywnieniem linii wyboru */
static void spi_prog_spoczynek(uint8_t tryb)
{
    SPI_SCK(SPI_CPOL(tryb));
}

/* Prześlij bajt i zwróć bajt odebrany w tym samym czasie */
static uint8_t spi_prog_transfer(uint8_t tryb, uint8_t bajt)
{
    uint8_t spoczynek = SPI_CPOL(tryb);
    uint8_t czynny = (uint8_t)(spoczynek ^ 1U);
    uint8_t i;

    for (i = 0; i < 8; i++) {
        if (SPI_CPHA(tryb) == 0) {
            SPI_MOSI(bajt & 0x80U);     /* bit wystawiony przed pierwszym zboczem */
            bajt <<= 1;
            SPI_SCK(czynny);            /* pierwsze zbocze: obie strony próbkują */
            if (SPI_MISO()) {
                bajt |= 1U;
            }
            SPI_SCK(spoczynek);         /* drugie zbocze: układ podrzędny zmienia bit */
        } else {
            SPI_SCK(czynny);            /* pierwsze zbocze: obie strony zmieniają bit */
            SPI_MOSI(bajt & 0x80U);
            bajt <<= 1;
            SPI_SCK(spoczynek);         /* drugie zbocze: obie strony próbkują */
            if (SPI_MISO()) {
                bajt |= 1U;
            }
        }
    }
    return bajt;
}

#endif
