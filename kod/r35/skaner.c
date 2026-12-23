/* Rozdział 35.5: przegląd magistrali I2C. Program pyta kolejno wszystkie adresy
   od 0x08 do 0x77 i wypisuje te, pod którymi ktoś potwierdził bajt adresowy. */
#include <stdint.h>
#include "start.h"
#include "i2c.h"

static void wyslij_hex(uint8_t x)
{
    static const char CYFRY[] = "0123456789ABCDEF";

    wyslij_znak(CYFRY[x >> 4]);
    wyslij_znak(CYFRY[x & 0x0FU]);
}

int main(void)
{
    uint8_t adres, wynik, znalezione = 0;

    start_init();
    i2c_init();
    wyslij_tekst("uklady:");
    for (adres = 0x08; adres <= 0x77; adres++) {
        wynik = i2c_wymiana(adres, 0, 0, 0, 0);
        if (wynik == I2C_OK) {
            wyslij_znak(' ');
            wyslij_hex(adres);
            znalezione++;
        } else if (wynik == I2C_CZAS) {
            wyslij_tekst(" magistrala nie odpowiada");  /* np. brak rezystorów podciągających */
            break;
        }
    }
    if (znalezione == 0 && wynik != I2C_CZAS) {
        wyslij_tekst(" brak");
    }
    wyslij_tekst("\r\nkoniec\r\n");
    while (1) {
    }
}
