/* Rozdział 33.11: UART programowy 8N1 jako dwa automaty.
   Nadajnik wykonuje krok raz na bit, odbiornik trzy razy na bit. Funkcje nie dotykają
   sprzętu: dostają i zwracają poziom linii, więc można je sprawdzić bez układu. */
#ifndef SUART_H
#define SUART_H
#include <stdint.h>

/* --- Nadajnik: ramka jako liczba 10-bitowa wysuwana od najmłodszego bitu --------------- */
typedef struct {
    uint16_t ramka;                     /* bity, które zostały do wysłania */
    uint8_t ile;                        /* ich liczba; 0 = nadajnik wolny */
} suart_nad_t;

/* Ramka 8N1: bit 0 = start (zero), bity 1..8 = dane, bit 9 = stop (jedynka) */
static inline uint16_t ramka_8n1(uint8_t bajt)
{
    return (uint16_t)(0x0200U | ((uint16_t)bajt << 1));
}

static inline void suart_nadaj(suart_nad_t *n, uint8_t bajt)
{
    n->ramka = ramka_8n1(bajt);
    n->ile = 10;
}

/* Krok nadajnika, raz na bit: zwraca poziom, jaki trzeba wystawić na linię */
static inline uint8_t suart_nad_krok(suart_nad_t *n)
{
    uint8_t poziom = 1;                 /* spoczynek: stan wysoki */

    if (n->ile != 0) {
        poziom = (uint8_t)(n->ramka & 1U);
        n->ramka >>= 1;
        n->ile--;
    }
    return poziom;
}

/* --- Odbiornik: trzy próbki na bit ------------------------------------------------------ */
#define SUART_NIC           0U
#define SUART_BAJT          1U
#define SUART_BLAD_RAMKI    2U

typedef struct {
    uint8_t bit;                        /* 0 = czeka na start; 1..8 = bity danych; 9 = stop */
    uint8_t czekaj;                     /* ile kroków do następnej próbki, która się liczy */
    uint8_t dane;
} suart_odb_t;

/* Krok odbiornika, trzy razy na bit. 'probka' to poziom linii. Zwraca SUART_BAJT, gdy
   skompletował bajt (zapisany pod 'bajt'), albo SUART_BLAD_RAMKI. */
static inline uint8_t suart_odb_krok(suart_odb_t *o, uint8_t probka, uint8_t *bajt)
{
    if (o->bit == 0) {
        if (probka == 0) {              /* pierwsza próbka o stanie niskim: start */
            o->bit = 1;
            o->czekaj = 4;              /* 4 kroki dalej wypada środek pierwszego bitu danych */
            o->dane = 0;
        }
        return SUART_NIC;
    }
    if (--o->czekaj != 0) {
        return SUART_NIC;
    }
    o->czekaj = 3;                      /* następne próbki co cały bit */
    if (o->bit <= 8) {
        o->dane >>= 1;                  /* bity przychodzą od najmłodszego */
        if (probka) {
            o->dane |= 0x80U;
        }
        o->bit++;
        return SUART_NIC;
    }
    o->bit = 0;                         /* to była próbka bitu stopu */
    if (!probka) {
        return SUART_BLAD_RAMKI;
    }
    *bajt = o->dane;
    return SUART_BAJT;
}

#endif
