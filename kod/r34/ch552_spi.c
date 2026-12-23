/* Rozdział 34.6: sprzętowe SPI0 układu CH552 jako układ nadrzędny. Fsys = 6 MHz.
   Piny: P1.4 – linia wyboru, P1.5 – MOSI, P1.6 – MISO, P1.7 – SCK.
   Układ zna tylko tryby 0 i 3. Tylko do kompilacji. */
#include <stdint.h>
#include "ch552.h"
#include "zalozenia.h"

#define F_SYS       6000000UL
#define SPI_F_MAX   1000000UL
#define DZIELNIK    ((F_SYS + SPI_F_MAX - 1UL) / SPI_F_MAX)     /* w górę: 6 */
ZALOZENIE(DZIELNIK >= 2UL && DZIELNIK <= 255UL, dzielnik_spi);

static void spi_init(void)
{
    P1_4 = 1;                           /* linia wyboru nieaktywna */
    P1_MOD_OC &= ~0xB0;                 /* P1.4, P1.5, P1.7: wyjścia przeciwsobne */
    P1_DIR_PU |= 0xB0;
    SPI0_CK_SE = (uint8_t)DZIELNIK;     /* f_SCK = Fsys / 6 = 1 MHz */
    SPI0_SETUP = 0x00;                  /* układ nadrzędny, najstarszy bit pierwszy */
    SPI0_CTRL = bS0_MOSI_OE | bS0_SCK_OE;   /* tryb 0; zapis zeruje też bS0_CLR_ALL */
}

static uint8_t spi_transfer(uint8_t bajt)
{
    SPI0_DATA = bajt;                   /* zapis rozpoczyna przesłanie */
    while (!S0_FREE) {                  /* S0_FREE: przesuwanie zakończone */
    }
    return SPI0_DATA;
}

int main(void)
{
    uint8_t wzor = 0x01;
    uint16_t i;

    spi_init();
    while (1) {
        P1_4 = 0;                       /* 74HC595: RCLK */
        spi_transfer(wzor);
        P1_4 = 1;
        wzor = (uint8_t)((wzor << 1) | (wzor >> 7));
        for (i = 0; i < 30000U; i++) {
        }
    }
}
