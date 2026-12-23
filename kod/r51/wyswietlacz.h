/* Rozdział 51.4: cztery cyfry siedmiosegmentowe z kropką, sterowane multipleksowo (-> 28.13),
   i dwie diody przedrostka. Wskazanie przygotowuje funkcja na_wskazanie() z pliku rachunek.h. */
#ifndef WYSWIETLACZ_H
#define WYSWIETLACZ_H
#include <stdint.h>
#include "pamiec.h"
#include "sprzet.h"
#include "rachunek.h"

#define SEG_KROPKA  0x80U

/* Kody segmentów cyfr 0–9: bit 0 = segment a, ..., bit 6 = segment g (-> 10.7). */
static const W_FLASH uint8_t segmenty[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

static volatile uint8_t obraz[4];       /* kody segmentów; obraz[0] to cyfra prawa */
static uint8_t pozycja;                 /* cyfra, która zaświeci się w następnym kroku */

/* Wskazanie na kody segmentów. Każdy bajt obrazu zapisujemy jedną instrukcją, więc przerwanie
   nigdy nie zobaczy połowy cyfry; przez jeden obieg może zobaczyć stare cyfry obok nowych. */
static inline void wyswietlacz_pokaz(const wskazanie_t *w)
{
    uint8_t i, kod;

    for (i = 0; i < 4; i++) {
        kod = segmenty[w->cyfra[i]];
        if (i == w->kropka) {
            kod |= SEG_KROPKA;
        }
        obraz[i] = kod;
    }
    sprzet_przedrostek(w->przedrostek);
}

/* Jeden krok multipleksowania, wywoływany z przerwania co 1 ms: zgaś, zmień segmenty, zapal. */
static inline void wyswietlacz_krok(void)
{
    sprzet_cyfra(0);
    sprzet_segmenty(obraz[pozycja]);
    sprzet_cyfra((uint8_t)(1U << pozycja));
    pozycja = (uint8_t)((pozycja + 1U) & 3U);
}

/* To samo wskazanie jako napis, np. "50.00 Hz" albo "1.000 kHz"; zwraca długość. */
static inline uint8_t wskazanie_na_tekst(const wskazanie_t *w, char *t)
{
    uint8_t i, n = 0;

    for (i = 4; i > 0; i--) {
        t[n++] = (char)('0' + w->cyfra[i - 1U]);
        if (i - 1U == w->kropka) {
            t[n++] = '.';
        }
    }
    t[n++] = ' ';
    if (w->przedrostek == 1U) {
        t[n++] = 'k';
    } else if (w->przedrostek >= 2U) {
        t[n++] = 'M';
    }
    t[n++] = 'H';
    t[n++] = 'z';
    t[n] = '\0';
    return n;
}

#endif
