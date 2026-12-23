/* Rozdział 17: przerwanie wytwarza dane i zdarzenia, pętla główna je odbiera.
   Co 100 ms przerwanie wstawia do bufora kołowego kolejny bajt i ustawia flagę DANE.
   Co 500 ms ustawia flagę POL_SEKUNDY. Pętla główna pobiera flagi w sekcji krytycznej,
   opróżnia bufor bez wyłączania przerwań i odczytuje licznik milisekund w sekcji krytycznej.
   Diody 0–6: ostatni odebrany bajt, dioda 7: miga co pół sekundy. */
#include "start.h"
#include "tyk.h"
#include "sekcja.h"
#define BUFOR_ROZMIAR 8U
#include "bufor.h"

#define FLAGA_DANE          0x01U
#define FLAGA_POL_SEKUNDY   0x02U

static volatile uint16_t milisekundy;       /* licznik systemowy: zmienia go tylko przerwanie */
static volatile uint8_t flagi;              /* zdarzenia: przerwanie ustawia, pętla główna kasuje */
static bufor_t bufor;                       /* przerwanie wstawia, pętla główna pobiera */

void tyk_przerwanie(void)                   /* co 1 ms, w przerwaniu */
{
    static uint8_t do_danych = 100, setki, numer;

    milisekundy++;
    if (--do_danych == 0) {
        do_danych = 100;
        bufor_wstaw(&bufor, numer++);
        flagi |= FLAGA_DANE;
        if (++setki == 5) {
            setki = 0;
            flagi |= FLAGA_POL_SEKUNDY;
        }
    }
}

static uint16_t czas(void)                  /* odczyt dwóch bajtów: w sekcji krytycznej */
{
    sekcja_t s;
    uint16_t t;

    SEKCJA_START(s);
    t = milisekundy;
    SEKCJA_KONIEC(s);
    return t;
}

static uint8_t pobierz_flagi(void)          /* odczytaj i wyzeruj jako jedna czynność */
{
    sekcja_t s;
    uint8_t f;

    SEKCJA_START(s);
    f = flagi;
    flagi = 0;
    SEKCJA_KONIEC(s);
    return f;
}

static void wyslij_hex(uint8_t x)
{
    static const char cyfry[] = "0123456789ABCDEF";
    wyslij_znak(cyfry[x >> 4]);
    wyslij_znak(cyfry[x & 0x0F]);
}

int main(void)
{
    uint8_t f, x, dioda7 = 0, ostatni = 0;
    uint16_t poprzednio, teraz;

    start_init();
    pokaz_bajt(0xFF);                       /* próba diod; ostatnie użycie czekaj_ms() */
    czekaj_ms(200);
    bufor_init(&bufor);
    tyk_init();
    poprzednio = czas();

    while (1) {
        f = pobierz_flagi();

        if (f & FLAGA_DANE) {
            while (bufor_pobierz(&bufor, &x)) {
                ostatni = x & 0x7FU;
                wyslij_tekst("bajt ");
                wyslij_hex(x);
                wyslij_tekst("\r\n");
            }
        }
        if (f & FLAGA_POL_SEKUNDY) {
            dioda7 ^= 0x80U;
            teraz = czas();
            wyslij_tekst("pol sekundy, od poprzedniego ");
            wyslij_hex((uint8_t)(((uint16_t)(teraz - poprzednio) + 50U) / 100U));
            wyslij_tekst(" setek ms\r\n");
            poprzednio = teraz;
        }
        pokaz_bajt(dioda7 | ostatni);
    }
}
