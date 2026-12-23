/* Rozdział 28.13: czterocyfrowy wyświetlacz siedmiosegmentowy sterowany multipleksowo.
   Plik włączamy po plytka.h i start.h: korzysta z makra CYFRY_WLACZ i z funkcji pokaz_bajt. */
#ifndef WYSWIETLACZ_H
#define WYSWIETLACZ_H
#include <stdint.h>
#include "pamiec.h"

/* Kody segmentów cyfr 0–9: bit 0 = segment a, ..., bit 6 = segment g (-> 10.7). */
static const W_FLASH uint8_t segmenty[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

static uint8_t obraz[4];        /* kody segmentów czterech cyfr; obraz[0] to cyfra jedności */
static uint8_t pozycja;         /* cyfra, która zaświeci się w następnym kroku */

/* Zamiana liczby 0–9999 na cztery kody segmentów; zera wiodące są wygaszone. */
static void wyswietlacz_liczba(uint16_t x)
{
    uint8_t i;

    for (i = 0; i < 4; i++) {
        obraz[i] = (x != 0 || i == 0) ? segmenty[x % 10] : 0;
        x /= 10;
    }
}

/* Jeden krok multipleksowania, wywoływany co 1 ms. Kolejność ma znaczenie: najpierw gasimy
   wszystkie cyfry, potem zmieniamy segmenty, na końcu włączamy następną cyfrę. */
static void wyswietlacz_krok(void)
{
    CYFRY_WLACZ(0);
    pokaz_bajt(obraz[pozycja]);
    CYFRY_WLACZ((uint8_t)(1U << pozycja));
    pozycja = (uint8_t)((pozycja + 1) & 3);
}

#endif
