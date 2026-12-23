/* Rozdział 52.6: rejestry BMP280 przez sprzętowe I2C czterech rodzin (i2c.h z rozdziału 35).
   Piny SCL i SDA wymienia nagłówek i2c.h. Czujnik jest zasilany napięciem 3,3 V:
   wyprowadzenie CSB łączymy na stałe z VDDIO (wybór I2C), a SDO z masą (adres 0x76).

   Odczyt: adres układu z bitem zapisu, numer rejestru, powtórzony START, adres z bitem
   odczytu i n bajtów – układ sam zwiększa numer rejestru. Zapis: numer rejestru i wartość.
   Kody wyniku funkcji i2c_wymiana() są takie same jak kody MAG_... */
#include <stdint.h>
#define I2C_F_SCL   100000UL
#include "i2c.h"
#include "magistrala.h"

ZALOZENIE(I2C_OK == MAG_OK && I2C_BRAK_UKLADU == MAG_BRAK && I2C_ODMOWA == MAG_ODMOWA &&
          I2C_CZAS == MAG_CZAS, kody_magistrali);

void mag_init(void)
{
    i2c_init();
}

uint8_t mag_czytaj(uint8_t uklad, uint8_t rejestr, uint8_t *bufor, uint8_t n)
{
    return i2c_czytaj_rejestry(uklad, rejestr, bufor, n);
}

uint8_t mag_zapisz(uint8_t uklad, uint8_t rejestr, uint8_t wartosc)
{
    return i2c_zapisz_rejestr(uklad, rejestr, wartosc);
}
