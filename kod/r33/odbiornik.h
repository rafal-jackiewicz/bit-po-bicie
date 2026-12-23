/* Rozdział 33.3–33.4: model odbiornika z nadpróbkowaniem x16.
   Czas liczymy w jednostkach równych 1/1000 odstępu próbek odbiornika, więc bit odbiornika
   trwa 16 000 jednostek. Nadajnik może mieć inny czas bitu. Odbiornik działa tak, jak
   opisuje to nota ATmega328P: pierwsza próbka o stanie niskim rozpoczyna odliczanie,
   a o wartości każdego bitu decyduje większość z próbek 8, 9 i 10. */
#ifndef ODBIORNIK_H
#define ODBIORNIK_H
#include <stdint.h>

#define PROBKA          1000UL          /* odstęp próbek odbiornika */
#define ODB_OK          0U
#define ODB_ZLY_START   1U
#define ODB_BLAD_RAMKI  2U

typedef struct {
    uint32_t bit_nad;                   /* czas bitu nadajnika */
    uint16_t faza;                      /* 1..1000: od zbocza startu do pierwszej niskiej próbki */
    uint8_t bajt;                       /* nadawany bajt */
} proba_t;

/* Stan linii nadajnika w chwili t od zbocza startu; ramka 8N1.
   Nadajnik wysyła ten sam bajt bez przerw: zaraz po bicie stopu zaczyna się następny start.
   To najtrudniejszy przypadek dla odbiornika. */
static uint8_t linia(const proba_t *p, uint32_t t)
{
    uint8_t nr = (uint8_t)((t / p->bit_nad) % 10UL);

    if (nr == 0) {
        return 0;                       /* bit startu */
    }
    if (nr <= 8) {
        return (uint8_t)((p->bajt >> (nr - 1)) & 1U);   /* dane, od najmłodszego bitu */
    }
    return 1;                           /* bit stopu */
}

/* Wartość bitu numer 'nr' (0 = start, 1..8 = dane, 9 = stop) według odbiornika:
   większość z próbek 8, 9 i 10, licząc od pierwszej próbki tego bitu jako 1 */
static uint8_t bit_wiekszoscia(const proba_t *p, uint8_t nr)
{
    uint32_t t = p->faza + (16UL * nr + 7UL) * PROBKA;  /* próbka 8: siódma po pierwszej */
    uint8_t suma;

    suma = linia(p, t);
    suma += linia(p, t + PROBKA);
    suma += linia(p, t + 2UL * PROBKA);
    return (uint8_t)(suma >= 2U);
}

/* Odbiór jednej ramki. Zwraca kod wyniku, a odebrany bajt zapisuje pod 'wynik'. */
static uint8_t odbierz_ramke(const proba_t *p, uint8_t *wynik)
{
    uint8_t nr, odebrany = 0;

    if (bit_wiekszoscia(p, 0) != 0) {
        return ODB_ZLY_START;
    }
    for (nr = 1; nr <= 8; nr++) {
        if (bit_wiekszoscia(p, nr)) {
            odebrany |= (uint8_t)(1U << (nr - 1));
        }
    }
    *wynik = odebrany;
    if (bit_wiekszoscia(p, 9) == 0) {
        return ODB_BLAD_RAMKI;
    }
    return ODB_OK;
}

#endif
