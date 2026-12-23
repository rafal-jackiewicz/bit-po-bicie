/* Zestaw startowy w działaniu: ten sam plik dla czterech rodzin.
   Wysyła powitanie przez UART i liczy dwójkowo na linijce diod. */
#include "start.h"

int main(void)
{
    uint8_t licznik = 0;

    start_init();
    wyslij_tekst("hello, LED\r\n");

    while (1) {
        pokaz_bajt(licznik);
        licznik++;
        czekaj_ms(250);
    }
}
