/* Rozdział 19: te same testy na mikrokontrolerze.
   Program sprawdza założenia podczas kompilacji, uruchamia testy z pliku testy.h
   i wypisuje liczbę błędów każdej funkcji oraz sumę kontrolną wyników.
   Diody: 0x0F, gdy funkcje przenośne przeszły testy, 0xF0, gdy nie. */
#include <limits.h>
#include "start.h"
#include "zalozenia.h"
#include "testy.h"

ZALOZENIE(CHAR_BIT == 8, bajt_ma_8_bitow);
ZALOZENIE(sizeof(uint16_t) == 2 && sizeof(uint32_t) == 4, typy_o_stalej_szerokosci);
ZALOZENIE(sizeof(BRZEGOWE) / sizeof(BRZEGOWE[0]) == ILE_BRZEGOWYCH, rozmiar_tablicy_brzegowych);
ZALOZENIE((uint16_t)-1 == 65535U, arytmetyka_modulo);

static void wyslij_hex16(uint16_t x)
{
    static const char cyfry[] = "0123456789ABCDEF";
    wyslij_znak(cyfry[(x >> 12) & 0x0F]);
    wyslij_znak(cyfry[(x >> 8) & 0x0F]);
    wyslij_znak(cyfry[(x >> 4) & 0x0F]);
    wyslij_znak(cyfry[x & 0x0F]);
}

static void wyslij_liczbe(uint16_t x)
{
    char cyfry[5];
    uint8_t n = 0;
    do {
        cyfry[n++] = (char)('0' + x % 10U);
        x /= 10U;
    } while (x != 0);
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

static void wiersz(const char *opis, uint16_t x)
{
    wyslij_tekst(opis);
    wyslij_liczbe(x);
    wyslij_tekst("\r\n");
}

int main(void)
{
    uint16_t b1, b2, b3, n1, n2;

    start_init();

    while (1) {
        pokaz_bajt(0x00);
        wiersz("bitow w typie int:         ", (uint16_t)(sizeof(int) * CHAR_BIT));

        suma_wynikow = 0;                       /* funkcje przenośne */
        b1 = test_srednia(0);
        b2 = test_promile(0);
        b3 = test_dziel10();
        wiersz("srednia16, bledow:         ", b1);
        wiersz("na_promile, bledow:        ", b2);
        wiersz("dziel10, bledow:           ", b3);
        wyslij_tekst("suma kontrolna wynikow:    ");
        wyslij_hex16(suma_wynikow);
        wyslij_tekst("\r\n");

        n1 = test_srednia(1);    /* funkcje naiwne */
        n2 = test_promile(1);
        wiersz("srednia16 naiwna, bledow:  ", n1);
        wiersz("na_promile naiwna, bledow: ", n2);

        if (b1 == 0 && b2 == 0 && b3 == 0) {
            wyslij_tekst("funkcje przenosne: dobrze\r\n\r\n");
            pokaz_bajt(0x0F);
        } else {
            wyslij_tekst("funkcje przenosne: BLAD\r\n\r\n");
            pokaz_bajt(0xF0);
        }
        czekaj_ms(2000);
    }
}
