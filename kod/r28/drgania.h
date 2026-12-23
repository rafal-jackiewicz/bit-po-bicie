/* Rozdział 28.11: dwa filtry drgań styków. Oba dostają co kilka milisekund jedną próbkę
   (0 albo 1) i zwracają stan przycisku po filtracji. Stan zmienia się dopiero wtedy,
   gdy DRGANIA_N kolejnych próbek ma nową wartość. */
#ifndef DRGANIA_H
#define DRGANIA_H
#include <stdint.h>

#define DRGANIA_N       4                                   /* liczba zgodnych próbek */
#define DRGANIA_MASKA   ((uint8_t)((1U << DRGANIA_N) - 1))  /* N najmłodszych bitów historii */

/* --- filtr z licznikiem ------------------------------------------------------------------ */
typedef struct {
    uint8_t stan;           /* stan po filtracji: 0 albo 1 */
    uint8_t licznik;        /* ile kolejnych próbek różniło się od stanu */
} filtr_licznik_t;

static uint8_t filtr_licznik(filtr_licznik_t *f, uint8_t probka)
{
    if (probka == f->stan) {
        f->licznik = 0;                     /* zgodna ze stanem: liczenie od nowa */
    } else if (++f->licznik >= DRGANIA_N) {
        f->stan = probka;                   /* N różnych z rzędu: przyjmujemy nowy stan */
        f->licznik = 0;
    }
    return f->stan;
}

/* --- filtr z rejestrem przesuwnym --------------------------------------------------------- */
typedef struct {
    uint8_t stan;           /* stan po filtracji: 0 albo 1 */
    uint8_t historia;       /* ostatnie próbki: bit 0 najnowsza, bit 7 najstarsza */
} filtr_przesuwny_t;

static uint8_t filtr_przesuwny(filtr_przesuwny_t *f, uint8_t probka)
{
    f->historia = (uint8_t)((f->historia << 1) | probka);
    if ((f->historia & DRGANIA_MASKA) == DRGANIA_MASKA) {
        f->stan = 1;                        /* N ostatnich próbek to same jedynki */
    } else if ((f->historia & DRGANIA_MASKA) == 0) {
        f->stan = 0;                        /* N ostatnich próbek to same zera */
    }
    return f->stan;
}

#endif
