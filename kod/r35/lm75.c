/* Rozdział 35.5: czujnik temperatury LM75 (adres 0x48 przy A2 = A1 = A0 = 0).
   Program zapisuje i odczytuje rejestr konfiguracji, a potem czyta temperaturę. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "i2c.h"

#define LM75_ADRES          0x48U
#define LM75_TEMPERATURA    0U          /* 2 bajty, tylko do odczytu */
#define LM75_KONFIGURACJA   1U          /* 1 bajt */

static void wyslij_polowki(int16_t t)   /* połówki stopnia z jedną cyfrą po przecinku */
{
    if (t < 0) {
        wyslij_znak('-');
        t = (int16_t)-t;
    }
    wyslij_liczbe((uint32_t)(t / 2));
    wyslij_tekst((t & 1) ? ",5" : ",0");
}

int main(void)
{
    uint8_t bufor[2], wynik, i;

    start_init();
    i2c_init();
    wynik = i2c_zapisz_rejestr(LM75_ADRES, LM75_KONFIGURACJA, 0x00);    /* praca ciągła */
    if (wynik == I2C_OK) {
        wynik = i2c_czytaj_rejestry(LM75_ADRES, LM75_KONFIGURACJA, bufor, 1);
    }
    if (wynik != I2C_OK) {
        wyslij_tekst("czujnik nie odpowiada, kod ");
        wyslij_znak((char)('0' + wynik));
        wyslij_tekst("\r\n");
    } else {
        wyslij_tekst("konfiguracja ");
        wyslij_liczbe(bufor[0]);
        wyslij_tekst("\r\n");
        for (i = 0; i < 3; i++) {
            if (i2c_czytaj_rejestry(LM75_ADRES, LM75_TEMPERATURA, bufor, 2) == I2C_OK) {
                wyslij_tekst("temperatura ");
                wyslij_polowki(lm75_polowki(bufor[0], bufor[1]));
                wyslij_tekst(" C\r\n");
            }
            czekaj_ms(100);
        }
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
