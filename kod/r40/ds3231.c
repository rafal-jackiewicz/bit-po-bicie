/* Rozdział 40.6: zewnętrzny zegar DS3231 (albo DS1307) na magistrali I2C, adres 0x68.
   Program ustawia czas, a potem odczytuje go trzy razy co sekundę.
   Funkcje I2C pochodzą z rozdziału 35 (kod/r35). Tylko kompilacja. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "i2c.h"
#include "rtc_pola.h"

#define DS_ADRES        0x68U
#define DS_REJ_CZAS     0x00U           /* siedem rejestrów czasu i daty */

/* Wszystkie siedem rejestrów w jednej wymianie: układ zatrzaskuje czas na początku odczytu,
   więc sekundy i minuty pochodzą z tej samej chwili. */
static uint8_t ds_czytaj(data_t *d)
{
    uint8_t rej[7];
    uint8_t wynik = i2c_czytaj_rejestry(DS_ADRES, DS_REJ_CZAS, rej, 7);

    if (wynik == I2C_OK) {
        ds_na_date(rej, d);
    }
    return wynik;
}

static uint8_t ds_ustaw(const data_t *d)
{
    uint8_t bufor[8];

    bufor[0] = DS_REJ_CZAS;             /* numer pierwszego rejestru, potem siedem wartości */
    data_na_ds(d, &bufor[1]);
    return i2c_wymiana(DS_ADRES, bufor, 8, 0, 0);
}

int main(void)
{
    data_t d;
    uint8_t i;

    start_init();
    i2c_init();
    sekundy_na_date(1709251198UL, &d);  /* 2024-02-29 23:59:58 */
    if (ds_ustaw(&d) != I2C_OK) {
        wyslij_tekst("zegar nie odpowiada\r\n");
    }
    for (i = 0; i < 3; i++) {
        czekaj_ms(1000);
        if (ds_czytaj(&d) == I2C_OK) {
            wyslij_liczbe(data_na_sekundy(&d));
            wyslij_tekst("\r\n");
        }
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
