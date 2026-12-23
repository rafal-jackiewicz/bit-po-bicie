/* Rozdział 28.12: klawiatura matrycowa 4 x 4.
   Część 1 (bez sprzętu): skanowanie na modelu matrycy; widać także klawisz-widmo.
   Część 2 (na płytce): klawiatura z plytka.h, krok co 1 ms; numer klawisza na linijce diod. */
#include <stdint.h>
#include "start.h"
#include "pamiec.h"
#include "plytka.h"
#include "klawiatura.h"

static const W_FLASH char opisy[16] = {
    '1', '2', '3', 'A',
    '4', '5', '6', 'B',
    '7', '8', '9', 'C',
    '*', '0', '#', 'D'
};

#define KL(w, k)    ((uint16_t)(1U << (4 * (w) + (k))))     /* klawisz w wierszu w, kolumnie k */

static void wyslij_hex16(uint16_t x)
{
    uint8_t i, c;

    for (i = 0; i < 4; i++) {
        c = (uint8_t)(x >> 12);
        wyslij_znak((char)(c < 10 ? '0' + c : 'A' + c - 10));
        x <<= 4;
    }
}

static void wyslij_klawisze(uint16_t obraz)
{
    uint8_t i;

    for (i = 0; i < 16; i++) {
        if (obraz & 1) {
            wyslij_znak(' ');
            wyslij_znak(opisy[i]);
        }
        obraz >>= 1;
    }
}

/* Dwa pełne obiegi skanowania na modelu: po nich pole stan zawiera obraz przyjęty. */
static void proba(uint16_t wcisniete)
{
    klawiatura_t k = { 0, 0, 0, 0 };
    uint8_t krok, aktywne = 0x01, numer;

    for (krok = 0; krok < 8; krok++) {
        aktywne = klawiatura_krok(&k, matryca_model(wcisniete, aktywne));
    }
    wyslij_tekst("wcisniete:");
    wyslij_klawisze(wcisniete);
    wyslij_tekst(" -> obraz 0x");
    wyslij_hex16(k.stan);
    wyslij_tekst(":");
    wyslij_klawisze(k.stan);
    numer = klawisz_numer(k.stan);
    if (numer == KLAWISZ_BRAK) {
        wyslij_tekst(" brak");
    } else if (numer == KLAWISZ_KILKA) {
        wyslij_tekst(" (kilka)");
    }
    wyslij_tekst("\r\n");
}

int main(void)
{
    klawiatura_t k = { 0, 0, 0, 0 };
    uint8_t aktywne, numer;

    start_init();
    proba(0);
    proba(KL(1, 1));                                /* 5 */
    proba(KL(0, 0) | KL(0, 2));                     /* 1 i 3: ten sam wiersz */
    proba(KL(0, 0) | KL(2, 0));                     /* 1 i 7: ta sama kolumna */
    proba(KL(0, 0) | KL(0, 2) | KL(2, 0));          /* 1, 3 i 7: trzy rogi prostokąta */

    KLAWIATURA_INIT();
    WIERSZE_AKTYWNE(0x01);
    for (;;) {
        czekaj_ms(1);                               /* linie mają 1 ms na ustalenie stanu */
        aktywne = klawiatura_krok(&k, KOLUMNY_WCISNIETE());
        WIERSZE_AKTYWNE(aktywne);
        numer = klawisz_numer(k.stan);
        if (numer < 16) {
            pokaz_bajt((uint8_t)(0x80 | numer));    /* dioda 7: jest klawisz; diody 0–3: numer */
        } else if (numer == KLAWISZ_KILKA) {
            pokaz_bajt(0xFF);
        } else {
            pokaz_bajt(0);
        }
    }
}
