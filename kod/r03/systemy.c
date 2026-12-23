/* Rozdział 3: ta sama liczba w trzech systemach.
   Program liczy od 0 do 255, pokazuje liczbę na linijce diod
   i wysyła ją przez UART dziesiętnie, szesnastkowo i dwójkowo. */
#include "start.h"

/* Wysyła liczbę x w systemie o podanej podstawie, zawsze ile_cyfr cyfr.
   Metoda dzielenia (podrozdział 3.4): kolejne reszty to cyfry od najmłodszej. */
static void wyslij_w_systemie(uint8_t x, uint8_t podstawa, uint8_t ile_cyfr)
{
    char cyfry[8];
    uint8_t i;

    for (i = 0; i < ile_cyfr; i++) {
        uint8_t reszta = x % podstawa;
        cyfry[i] = (char)(reszta < 10 ? '0' + reszta : 'A' + reszta - 10);
        x = x / podstawa;
    }
    while (i > 0) {             /* reszty powstały od końca, więc wysyłamy je odwrotnie */
        i--;
        wyslij_znak(cyfry[i]);
    }
}

int main(void)
{
    uint8_t licznik = 0;

    start_init();

    while (1) {
        pokaz_bajt(licznik);

        wyslij_w_systemie(licznik, 10, 3);
        wyslij_tekst(" = 0x");
        wyslij_w_systemie(licznik, 16, 2);
        wyslij_tekst(" = 0b");
        wyslij_w_systemie(licznik, 2, 8);
        wyslij_tekst("\r\n");

        licznik++;
        czekaj_ms(500);
    }
}
