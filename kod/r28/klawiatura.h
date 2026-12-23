/* Rozdział 28.12: klawiatura matrycowa 4 x 4.
   Obraz klawiatury to liczba 16-bitowa: bit 4*w + k oznacza klawisz w wierszu w i kolumnie k.
   Funkcje nie dotykają pinów: dostają odczytane kolumny i mówią, który wiersz uaktywnić. */
#ifndef KLAWIATURA_H
#define KLAWIATURA_H
#include <stdint.h>

#define KLAWISZ_BRAK    0xFF        /* żaden klawisz nie jest wciśnięty */
#define KLAWISZ_KILKA   0xFE        /* wciśnięty więcej niż jeden */

typedef struct {
    uint8_t  wiersz;        /* numer wiersza, który jest teraz aktywny */
    uint16_t obraz;         /* obraz składany w bieżącym obiegu */
    uint16_t poprzedni;     /* obraz z poprzedniego obiegu */
    uint16_t stan;          /* obraz przyjęty: dwa kolejne obiegi dały to samo */
} klawiatura_t;

/* Jeden krok skanowania. Argument: kolumny odczytane dla aktywnego wiersza (1 = wciśnięty).
   Wynik: maska wiersza, który trzeba uaktywnić na następny krok. */
static uint8_t klawiatura_krok(klawiatura_t *k, uint8_t kolumny)
{
    k->obraz |= (uint16_t)((uint16_t)(kolumny & 0x0F) << (4 * k->wiersz));
    k->wiersz = (uint8_t)((k->wiersz + 1) & 3);
    if (k->wiersz == 0) {                           /* cztery wiersze za nami: pełny obraz */
        if (k->obraz == k->poprzedni) {
            k->stan = k->obraz;
        }
        k->poprzedni = k->obraz;
        k->obraz = 0;
    }
    return (uint8_t)(1U << k->wiersz);
}

/* Numer jedynego wciśniętego klawisza (0–15), KLAWISZ_BRAK albo KLAWISZ_KILKA. */
static uint8_t klawisz_numer(uint16_t stan)
{
    uint8_t numer = 0;

    if (stan == 0) {
        return KLAWISZ_BRAK;
    }
    if (stan & (stan - 1)) {                        /* bez najmłodszej jedynki coś zostało */
        return KLAWISZ_KILKA;
    }
    while (!(stan & 1)) {
        stan >>= 1;
        numer++;
    }
    return numer;
}

/* Model elektryczny matrycy do prób bez sprzętu. Argumenty: obraz naprawdę wciśniętych klawiszy
   i maska wierszy w stanie niskim. Wynik: kolumny, które mają stan niski.
   Wciśnięty klawisz łączy swój wiersz ze swoją kolumną; stan niski rozchodzi się po połączonych
   liniach, bo wiersze nieaktywne są w stanie wysokiej impedancji. */
static uint8_t matryca_model(uint16_t wcisniete, uint8_t wiersze_niskie)
{
    uint8_t kolumny_niskie = 0, w, klawisze, zmiana;

    do {
        zmiana = 0;
        for (w = 0; w < 4; w++) {
            klawisze = (uint8_t)((wcisniete >> (4 * w)) & 0x0F);
            if (wiersze_niskie & (1U << w)) {
                if (klawisze & ~kolumny_niskie) {   /* niski wiersz ściąga swoje kolumny */
                    kolumny_niskie |= klawisze;
                    zmiana = 1;
                }
            } else if (klawisze & kolumny_niskie) { /* niska kolumna ściąga wiersz nieaktywny */
                wiersze_niskie |= (uint8_t)(1U << w);
                zmiana = 1;
            }
        }
    } while (zmiana);
    return kolumny_niskie;
}

#endif
