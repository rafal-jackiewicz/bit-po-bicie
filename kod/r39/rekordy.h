/* Rozdział 39.4 i 39.5: dziennik rekordów w pamięci Flash (tu: w modelu z pamiec_model.h).
   Rekord ma 8 bajtów: numer kolejny (2), dane (4), CRC-16 (2). Nowy rekord trafia zawsze
   do następnego wolnego miejsca; stronę kasuje się dopiero wtedy, gdy zapis do niej wraca.
   Aktualny jest poprawny rekord o najnowszym numerze. */
#ifndef REKORDY_H
#define REKORDY_H
#include <stdint.h>
#include "pamiec_model.h"
#include "crc16.h"

#define REK_ROZMIAR     8U
#define REK_DANE        4U
#define REK_NA_STRONE   (MODEL_STRONA / REK_ROZMIAR)
#define REK_LICZBA      (MODEL_ROZMIAR / REK_ROZMIAR)
#define REK_BRAK        0xFFU

typedef struct {
    uint8_t miejsce;                    /* gdzie leży aktualny rekord; REK_BRAK, gdy nie ma żadnego */
    uint16_t numer;                     /* jego numer kolejny */
} dziennik_t;

static uint8_t rek_puste(uint8_t miejsce)       /* 1, gdy wszystkie bajty to 0xFF */
{
    uint8_t i;

    for (i = 0; i < REK_ROZMIAR; i++) {
        if (model_czytaj((uint8_t)(miejsce * REK_ROZMIAR + i)) != 0xFF) {
            return 0;
        }
    }
    return 1;
}

/* Odczyt rekordu do bufora; zwraca 1, gdy suma kontrolna się zgadza */
static uint8_t rek_czytaj(uint8_t miejsce, uint8_t *r)
{
    uint8_t i;
    uint16_t crc;

    for (i = 0; i < REK_ROZMIAR; i++) {
        r[i] = model_czytaj((uint8_t)(miejsce * REK_ROZMIAR + i));
    }
    crc = (uint16_t)(r[6] | ((uint16_t)r[7] << 8));
    return crc == crc16(r, 6);
}

/* Po włączeniu zasilania: przejrzyj wszystkie miejsca i znajdź najnowszy poprawny rekord.
   Numery porównujemy jak znaczniki czasu, różnicą modulo 2^16 (-> 16.8). */
static void rek_szukaj(dziennik_t *d, uint8_t *dane)
{
    uint8_t r[REK_ROZMIAR];
    uint8_t m, i;

    d->miejsce = REK_BRAK;
    d->numer = 0;
    for (m = 0; m < REK_LICZBA; m++) {
        if (rek_czytaj(m, r)) {
            uint16_t numer = (uint16_t)(r[0] | ((uint16_t)r[1] << 8));

            if (d->miejsce == REK_BRAK || (int16_t)(numer - d->numer) > 0) {
                d->miejsce = m;
                d->numer = numer;
                for (i = 0; i < REK_DANE; i++) {
                    dane[i] = r[2 + i];
                }
            }
        }
    }
}

/* Dopisz nowy rekord. Poprzedni zostaje nietknięty, dopóki nowy nie jest zapisany w całości. */
static void rek_zapisz(dziennik_t *d, const uint8_t *dane)
{
    uint8_t r[REK_ROZMIAR];
    uint8_t m, i;
    uint16_t numer = (uint16_t)(d->numer + 1U);
    uint16_t crc;

    m = (d->miejsce == REK_BRAK) ? 0 : (uint8_t)((d->miejsce + 1U) % REK_LICZBA);
    while (!rek_puste(m)) {
        if (m % REK_NA_STRONE == 0) {
            model_kasuj((uint8_t)(m / REK_NA_STRONE));  /* początek strony: zwolnij ją całą */
            if (!rek_puste(m)) {
                return;                                 /* kasowanie się nie powiodło */
            }
        } else {
            m = (uint8_t)((m + 1U) % REK_LICZBA);       /* resztki przerwanego zapisu: omiń */
        }
    }
    r[0] = (uint8_t)numer;
    r[1] = (uint8_t)(numer >> 8);
    for (i = 0; i < REK_DANE; i++) {
        r[2 + i] = dane[i];
    }
    crc = crc16(r, 6);
    r[6] = (uint8_t)crc;
    r[7] = (uint8_t)(crc >> 8);
    for (i = 0; i < REK_ROZMIAR; i++) {
        model_programuj((uint8_t)(m * REK_ROZMIAR + i), r[i]);
    }
    d->miejsce = m;
    d->numer = numer;
}

#endif
