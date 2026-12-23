/* Rozdział 52.5: dostęp do rejestrów układu zewnętrznego – jedyne, czego sterownik wymaga
   od sprzętu. Trzy implementacje, wybierane przy konsolidacji:
       magistrala/bmp280_i2c.c   sprzętowe I2C czterech rodzin (rozdział 35)
       magistrala/bmp280_spi.c   sprzętowe SPI czterech rodzin (rozdział 34)
       magistrala/atrapa.c       układ udawany przez program: testy na PC i w symulatorach
   Parametr 'uklad' rozróżnia układy na jednej magistrali: dla I2C jest adresem 7-bitowym. */
#ifndef MAGISTRALA_H
#define MAGISTRALA_H
#include <stdint.h>

#define MAG_OK      0U
#define MAG_BRAK    1U      /* układ nie odpowiada */
#define MAG_ODMOWA  2U      /* układ przerwał wymianę */
#define MAG_CZAS    3U      /* sprzęt magistrali nie skończył w wyznaczonym czasie */

void mag_init(void);
/* Odczytaj n kolejnych rejestrów, poczynając od podanego. Zwraca MAG_OK albo kod błędu. */
uint8_t mag_czytaj(uint8_t uklad, uint8_t rejestr, uint8_t *bufor, uint8_t n);
/* Zapisz jeden rejestr. */
uint8_t mag_zapisz(uint8_t uklad, uint8_t rejestr, uint8_t wartosc);

#endif
