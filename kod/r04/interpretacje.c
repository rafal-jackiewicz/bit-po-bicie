/* Rozdział 4: ten sam bajt czytany bez znaku i ze znakiem.
   Licznik 8-bitowy startuje od 250 i rośnie o 1. Po 255 wraca do zera.
   Każdą wartość widać na linijce diod i w terminalu w obu interpretacjach. */
#include "start.h"

/* Wysyła liczbę z zakresu 0-255 dziesiętnie, z wyrównaniem do trzech znaków. */
static void wyslij_bez_znaku(uint8_t x)
{
    wyslij_znak(x >= 100 ? (char)('0' + x / 100) : ' ');
    wyslij_znak(x >= 10 ? (char)('0' + x / 10 % 10) : ' ');
    wyslij_znak((char)('0' + x % 10));
}

/* Wysyła ten sam bajt odczytany w kodzie U2, czyli liczbę od -128 do 127. */
static void wyslij_ze_znakiem(uint8_t x)
{
    if (x & 0x80) {                 /* ustawiony bit 7: liczba ujemna */
        wyslij_znak('-');
        x = (uint8_t)(~x + 1);      /* moduł liczby: zaneguj i dodaj 1 */
    } else {
        wyslij_znak('+');
    }
    wyslij_bez_znaku(x);
}

int main(void)
{
    uint8_t licznik = 250;

    start_init();

    while (1) {
        pokaz_bajt(licznik);

        wyslij_tekst("bez znaku ");
        wyslij_bez_znaku(licznik);
        wyslij_tekst("   ze znakiem ");
        wyslij_ze_znakiem(licznik);
        wyslij_tekst("\r\n");

        licznik++;                  /* po 255 następuje 0 */
        czekaj_ms(500);
    }
}
