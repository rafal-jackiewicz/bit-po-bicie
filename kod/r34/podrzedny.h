/* Rozdział 34.2: model układu podrzędnego SPI do sprawdzania nadajnika programowego.
   Model dostaje każdą zmianę linii zegara razem ze stanem linii MOSI i sam utrzymuje
   stan swojej linii MISO. Najstarszy bit pierwszy.
   Układ podrzędny nie zna „trybu”: wie tylko, na którym zboczu ma próbkować.
   W trybach 0 i 3 jest to zbocze narastające, w trybach 1 i 2 opadające. */
#ifndef PODRZEDNY_H
#define PODRZEDNY_H
#include <stdint.h>

typedef struct {
    uint8_t narastajace;                /* 1 = próbkuje na zboczu narastającym */
    uint8_t sck;                        /* ostatni znany poziom zegara */
    uint8_t rejestr;                    /* rejestr przesuwny */
    uint8_t probka;                     /* bit MOSI zapamiętany na zboczu próbkującym */
    uint8_t jest_probka;                /* 1 = próbka czeka na wsunięcie do rejestru */
    uint8_t miso;                       /* poziom linii MISO */
} podrzedny_t;

/* Linia wyboru przechodzi w stan aktywny: układ ładuje bajt do wysłania
   i wystawia jego najstarszy bit. 'sck' to poziom zegara w tej chwili. */
static void podrzedny_wybierz(podrzedny_t *p, uint8_t tryb, uint8_t sck, uint8_t do_wyslania)
{
    uint8_t cpol = (uint8_t)((tryb >> 1) & 1U);
    uint8_t cpha = (uint8_t)(tryb & 1U);

    p->narastajace = (uint8_t)(cpol == cpha);
    p->sck = sck;
    p->rejestr = do_wyslania;
    p->jest_probka = 0;
    p->miso = (uint8_t)(do_wyslania >> 7);
}

static void podrzedny_wsun(podrzedny_t *p)
{
    if (p->jest_probka) {
        p->rejestr = (uint8_t)((p->rejestr << 1) | p->probka);
        p->jest_probka = 0;
    }
}

/* Zmiana linii zegara na 'poziom'; 'mosi' to stan linii MOSI w tej chwili */
static void podrzedny_zegar(podrzedny_t *p, uint8_t poziom, uint8_t mosi)
{
    if (poziom == p->sck) {
        return;                         /* nie było zbocza */
    }
    p->sck = poziom;
    if (poziom == p->narastajace) {     /* zbocze próbkujące: zapamiętaj bit wejściowy */
        p->probka = (uint8_t)(mosi != 0);
        p->jest_probka = 1;
    } else {                            /* zbocze przeciwne: przesuń i wystaw następny bit */
        podrzedny_wsun(p);
        p->miso = (uint8_t)(p->rejestr >> 7);
    }
}

/* Linia wyboru wraca do stanu nieaktywnego: w rejestrze jest odebrany bajt */
static uint8_t podrzedny_zwolnij(podrzedny_t *p)
{
    podrzedny_wsun(p);
    return p->rejestr;
}

#endif
