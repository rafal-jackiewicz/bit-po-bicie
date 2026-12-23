/* Rozdział 51: część wspólna programów miernik.c i przebieg.c – przerwanie 1 ms,
   obsługa nowego wyniku i wiersz raportu przez UART. */
#ifndef PROGRAM_H
#define PROGRAM_H
#include <stdint.h>
#include "start.h"
#include "miernik.h"
#include "wyswietlacz.h"

void tyk_przerwanie(void)               /* wykonuje się w przerwaniu, co 1 ms */
{
    wyswietlacz_krok();
    miernik_tyk();
}

static void wyslij_liczbe(uint32_t x, uint8_t szerokosc)        /* dziesiętnie, do prawej */
{
    char cyfry[10];
    uint8_t n = 0;

    do {
        cyfry[n++] = (char)('0' + (uint8_t)(x % 10UL));
        x /= 10UL;
    } while (x != 0);
    while (szerokosc > n) {
        wyslij_znak(' ');
        szerokosc--;
    }
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

/* Wiersz raportu: czas [s], metoda, liczba okresów, zliczenia, wartość, wskazanie. */
static void raport(const wynik_t *w, const wskazanie_t *wsk)
{
    char napis[12];

    wyslij_liczbe(w->nr / 2U, 3);
    wyslij_tekst((w->nr & 1U) ? ",5 " : ",0 ");
    wyslij_znak(w->tryb == TRYB_OKRES ? 'O' : 'B');
    wyslij_liczbe(w->dn, 6);
    wyslij_liczbe(w->dt, 9);
    wyslij_liczbe(w->wartosc, 11);
    wyslij_tekst(w->wykl == WYKL_MHZ ? " mHz  " : " Hz   ");
    (void)wskazanie_na_tekst(wsk, napis);
    wyslij_tekst(napis);
    wyslij_tekst("\r\n");
}

static uint16_t ostatni_nr;              /* numer okna ostatniego wyniku */

/* Jeden obieg pętli głównej: jeśli jest nowy wynik, pokaż go. Zwraca 1, gdy był. */
static uint8_t obsluz_wynik(uint8_t z_raportem)
{
    wynik_t w;
    wskazanie_t wsk;

    if (!miernik_wynik(&w)) {
        return 0;
    }
    ostatni_nr = w.nr;
    na_wskazanie(w.wartosc, w.wykl, &wsk);
    wyswietlacz_pokaz(&wsk);
    if (z_raportem) {
        raport(&w, &wsk);
    }
    return 1;
}

#endif
