/* Rozdział 34.10: rejestr przesuwny 74HC595 jako osiem dodatkowych wyjść.
   Połączenia: MOSI -> SER (14), SCK -> SRCLK (11), linia wyboru -> RCLK (12),
   OE (13) do masy, SRCLR (10) do zasilania. MISO nie jest używane.
   Układ wsuwa bit na narastającym zboczu SRCLK (tryb 0), a narastające zbocze RCLK
   przepisuje cały rejestr na wyjścia QA..QH. */
#include <stdint.h>
#include "start.h"
#define SPI_TRYB    0
#define SPI_F_MAX   1000000UL
#include "spi.h"

/* Ustaw osiem wyjść układu: bit 0 -> QA, ..., bit 7 -> QH */
static void hc595_zapisz(uint8_t bajt)
{
    SPI_WYBIERZ();                      /* RCLK w stan niski */
    spi_transfer(bajt);                 /* osiem bitów do rejestru przesuwnego */
    SPI_ZWOLNIJ();                      /* zbocze narastające: bity na wyjścia */
}

static void wyslij_hex(uint8_t x)
{
    static const char CYFRY[] = "0123456789ABCDEF";

    wyslij_znak(CYFRY[x >> 4]);
    wyslij_znak(CYFRY[x & 0x0FU]);
}

int main(void)
{
    uint8_t wzor = 0x01;
    uint8_t i;

    start_init();
    spi_init();
    for (i = 0; i < 8; i++) {           /* biegnący punkt */
        hc595_zapisz(wzor);
        wyslij_tekst("wyjscia ");
        wyslij_hex(wzor);
        wyslij_tekst("\r\n");
        wzor <<= 1;
    }
    hc595_zapisz(0xA3);
    wyslij_tekst("wyjscia A3\r\nkoniec\r\n");
    while (1) {
    }
}
