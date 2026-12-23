/* Rozdział 34.6: SPI programowe na pinach portu klasycznego 8051 (np. AT89S52),
   który sprzętowego SPI nie ma. Steruje rejestrem 74HC595. Tylko rejestry klasyczne. */
#include <stdint.h>
#include <8052.h>

#define SPI_SCK(poziom)     (P1_5 = (poziom))
#define SPI_MOSI(poziom)    (P1_3 = ((poziom) != 0))
#define SPI_MISO()          (P1_4)
#include "spi_prog.h"

#define TRYB    0

static void hc595_zapisz(uint8_t bajt)
{
    P1_2 = 0;                           /* RCLK */
    spi_prog_transfer(TRYB, bajt);
    P1_2 = 1;                           /* zbocze narastające: bity na wyjścia */
}

int main(void)
{
    uint8_t wzor = 0x01;
    uint16_t i;

    P1_4 = 1;                           /* jedynka w zatrzasku: pin może być wejściem (-> 28.5) */
    P1_2 = 1;
    spi_prog_spoczynek(TRYB);
    while (1) {
        hc595_zapisz(wzor);
        wzor = (uint8_t)((wzor << 1) | (wzor >> 7));    /* obrót w lewo */
        for (i = 0; i < 30000U; i++) {
        }
    }
}
