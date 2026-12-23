/* Rozdział 49.6: wykrywanie zboczy na ośmiu wejściach naraz i osiem filtrów drgań styków
   w trzech bajtach. Każdy bit bajtu to osobny, mały automat; operacje bitowe wykonują
   krok wszystkich ośmiu jednocześnie (-> 5.7). */
#ifndef ZBOCZA_H
#define ZBOCZA_H
#include <stdint.h>

/* Bity, które zmieniły się z 0 na 1. */
static inline uint8_t narastajace(uint8_t stan, uint8_t poprzedni)
{
    return (uint8_t)((stan ^ poprzedni) & stan);
}

/* Bity, które zmieniły się z 1 na 0. */
static inline uint8_t opadajace(uint8_t stan, uint8_t poprzedni)
{
    return (uint8_t)((stan ^ poprzedni) & poprzedni);
}

/* --- osiem filtrów drgań styków (reguła z 28.11: cztery zgodne próbki z rzędu) ------------- */
/* Każde wejście ma dwubitowy licznik próbek różnych od stanu. Bit 0 wszystkich ośmiu
   liczników leży w bajcie c0, bit 1 w bajcie c1: licznik wejścia n to bity n obu bajtów. */
typedef struct {
    uint8_t stan;           /* stany po filtracji, bit n = wejście n */
    uint8_t c0;             /* młodsze bity ośmiu liczników */
    uint8_t c1;             /* starsze bity ośmiu liczników */
} filtr8_t;

static inline void filtr8_init(filtr8_t *f, uint8_t stan)
{
    f->stan = stan;
    f->c0 = 0;
    f->c1 = 0;
}

static inline uint8_t filtr8(filtr8_t *f, uint8_t probka)
{
    uint8_t rozne = (uint8_t)(probka ^ f->stan);            /* 1 = próbka inna niż stan */
    uint8_t czwarta = (uint8_t)(f->c1 & f->c0 & rozne);     /* licznik = 3 i znów inna */

    f->c1 = (uint8_t)((f->c1 ^ f->c0) & rozne);     /* licznik + 1; zgodna próbka go zeruje */
    f->c0 = (uint8_t)(~f->c0 & rozne);
    f->stan ^= czwarta;                             /* czwarta inna z rzędu: zmiana stanu */
    return f->stan;
}

#endif
