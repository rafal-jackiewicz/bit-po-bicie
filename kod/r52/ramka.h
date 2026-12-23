/* Rozdział 52.1–52.3: ramka binarna naszego protokołu.

       bajt:   0     1     2     3     4     5 ... 4+LEN   5+LEN   6+LEN
             +-----+-----+-----+-----+-----+--------------+-------+-------+
             | SOF | ADR | NR  | TYP | LEN |     DANE     | CRC st| CRC ml|
             +-----+-----+-----+-----+-----+--------------+-------+-------+
       SOF   znacznik początku, zawsze 0xA5
       ADR   adres węzła, do którego ramka idzie albo od którego pochodzi; 0 = do wszystkich
       NR    numer kolejny pytania; odpowiedź go powtarza
       TYP   bity 5..0: polecenie, bit 7: odpowiedź, bit 6: odmowa (odpowiedź z kodem błędu)
       LEN   liczba bajtów danych, 0..RAMKA_DANE_MAX
       CRC   CRC-16 (wielomian 0x1021, początek 0xFFFF) wszystkich wcześniejszych bajtów,
             starszy bajt pierwszy; CRC policzone z całej ramki razem z nim wynosi zero
   Liczby wielobajtowe w polu DANE mają młodszy bajt pierwszy (pola.h). */
#ifndef RAMKA_H
#define RAMKA_H
#include <stdint.h>
#include "crc.h"                    /* rozdział 42: crc16_krok() */

#define RAMKA_SOF           0xA5U
#define RAMKA_NAGLOWEK      5U      /* SOF, ADR, NR, TYP, LEN */
#define RAMKA_DANE_MAX      24U
#define RAMKA_MAX           (RAMKA_NAGLOWEK + RAMKA_DANE_MAX + 2U)      /* najdłuższa ramka */
#define RAMKA_CISZA_MS      20U     /* najdłuższa przerwa między bajtami jednej ramki */
#define ADRES_WSZYSCY       0x00U

/* pola bajtu TYP */
#define TYP_POLECENIE       0x3FU   /* bity 5..0 */
#define TYP_ODMOWA          0x40U   /* bit 6 */
#define TYP_ODPOWIEDZ       0x80U   /* bit 7 */

/* Składa ramkę w tablicy r (co najmniej RAMKA_MAX bajtów) i zwraca jej długość.
   Zwraca 0, gdy danych jest za dużo. */
static inline uint8_t ramka_zloz(uint8_t *r, uint8_t adres, uint8_t nr, uint8_t typ,
                                 const uint8_t *dane, uint8_t len)
{
    uint16_t crc = 0xFFFFU;
    uint8_t i, n = 0;

    if (len > RAMKA_DANE_MAX) {
        return 0;
    }
    r[n++] = RAMKA_SOF;
    r[n++] = adres;
    r[n++] = nr;
    r[n++] = typ;
    r[n++] = len;
    for (i = 0; i < len; i++) {
        r[n++] = dane[i];
    }
    for (i = 0; i < n; i++) {
        crc = crc16_krok(crc, r[i]);
    }
    r[n++] = (uint8_t)(crc >> 8);       /* starszy bajt pierwszy */
    r[n++] = (uint8_t)crc;
    return n;
}

/* ---- odbiornik: automat, który dostaje po jednym bajcie i nigdy nie czeka (-> 49.7) ---- */

enum { RS_SOF, RS_ADR, RS_NR, RS_TYP, RS_LEN, RS_DANE, RS_CRC1, RS_CRC2 };      /* stany */

enum {                              /* wynik kroku */
    RO_NIC,                         /* bajt przyjęty, ramki jeszcze nie ma */
    RO_RAMKA,                       /* jest poprawna ramka: pola adr, nr, typ, len, dane[] */
    RO_ZLE_CRC,
    RO_ZA_DLUGA,                    /* pole LEN większe niż RAMKA_DANE_MAX */
    RO_PRZERWANA,                   /* cisza w środku ramki */
    RO_SMIEC                        /* bajt poza ramką */
};

typedef struct {
    uint8_t stan;
    uint8_t adr, nr, typ, len;      /* nagłówek odebranej ramki */
    uint8_t n;                      /* liczba odebranych bajtów danych */
    uint8_t cisza;                  /* milisekundy od ostatniego bajtu */
    uint16_t crc;
    uint8_t dane[RAMKA_DANE_MAX];
    uint16_t dobre, odrzucone, przerwane, smieci;   /* liczniki diagnostyczne */
} ro_t;

static inline void ro_init(ro_t *o)
{
    o->stan = RS_SOF;
    o->adr = o->nr = o->typ = o->len = 0;
    o->n = 0;
    o->cisza = 0;
    o->crc = 0;
    o->dobre = o->odrzucone = o->przerwane = o->smieci = 0;
}

static inline uint8_t ro_bajt(ro_t *o, uint8_t b)
{
    o->cisza = 0;
    if (o->stan == RS_SOF) {
        if (b != RAMKA_SOF) {
            o->smieci++;
            return RO_SMIEC;
        }
        o->crc = crc16_krok(0xFFFFU, b);
        o->stan = RS_ADR;
        return RO_NIC;
    }
    o->crc = crc16_krok(o->crc, b);     /* każdy następny bajt wchodzi do CRC, także samo CRC */
    switch (o->stan) {
    case RS_ADR:
        o->adr = b;
        o->stan = RS_NR;
        break;
    case RS_NR:
        o->nr = b;
        o->stan = RS_TYP;
        break;
    case RS_TYP:
        o->typ = b;
        o->stan = RS_LEN;
        break;
    case RS_LEN:
        if (b > RAMKA_DANE_MAX) {       /* sprawdzamy, zanim cokolwiek trafi do tablicy */
            o->stan = RS_SOF;
            o->odrzucone++;
            return RO_ZA_DLUGA;
        }
        o->len = b;
        o->n = 0;
        o->stan = (uint8_t)((b == 0U) ? RS_CRC1 : RS_DANE);
        break;
    case RS_DANE:
        o->dane[o->n++] = b;
        if (o->n == o->len) {
            o->stan = RS_CRC1;
        }
        break;
    case RS_CRC1:
        o->stan = RS_CRC2;
        break;
    default:                            /* RS_CRC2: ostatni bajt ramki */
        o->stan = RS_SOF;
        if (o->crc != 0U) {
            o->odrzucone++;
            return RO_ZLE_CRC;
        }
        o->dobre++;
        return RO_RAMKA;
    }
    return RO_NIC;
}

/* Wywoływana co 1 ms. Ramka urwana w połowie nie może zatrzymać automatu na zawsze. */
static inline uint8_t ro_tyk(ro_t *o)
{
    if (o->stan != RS_SOF && ++o->cisza >= RAMKA_CISZA_MS) {
        o->stan = RS_SOF;
        o->przerwane++;
        return RO_PRZERWANA;
    }
    return RO_NIC;
}

#endif
