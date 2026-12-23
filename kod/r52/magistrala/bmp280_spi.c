/* Rozdział 52.6: rejestry BMP280 przez sprzętowe SPI czterech rodzin (spi.h z rozdziału 34).
   Piny SCK, MOSI, MISO i linii wyboru wymienia nagłówek spi.h; MOSI łączymy z SDI czujnika,
   MISO z SDO, linię wyboru z CSB. Tryb 0, zegar najwyżej 1 MHz (układ dopuszcza 10 MHz).

   Pierwszy bajt wymiany to numer rejestru, w którym bit 7 zastąpiono bitem kierunku:
   1 – odczyt, 0 – zapis. Przy odczycie układ sam zwiększa numer rejestru.
   Parametr 'uklad' nie jest używany: układ wskazuje linia wyboru. */
#include <stdint.h>
#define SPI_TRYB    0
#define SPI_F_MAX   1000000UL
#include "spi.h"
#include "magistrala.h"
#include "bmp280_rej.h"

void mag_init(void)
{
    spi_init();
}

uint8_t mag_czytaj(uint8_t uklad, uint8_t rejestr, uint8_t *bufor, uint8_t n)
{
    (void)uklad;
    SPI_WYBIERZ();
    (void)spi_transfer(BMP280_SPI_ODCZYT(rejestr));
    spi_blok(0, bufor, n);              /* wysyłamy cokolwiek, liczy się to, co wraca */
    SPI_ZWOLNIJ();
    return MAG_OK;                      /* SPI nie ma potwierdzeń: braku układu nie widać */
}

uint8_t mag_zapisz(uint8_t uklad, uint8_t rejestr, uint8_t wartosc)
{
    (void)uklad;
    SPI_WYBIERZ();
    (void)spi_transfer(BMP280_SPI_ZAPIS(rejestr));
    (void)spi_transfer(wartosc);
    SPI_ZWOLNIJ();
    return MAG_OK;
}
