/* Rozdział 46: model grzałki do prób regulatora. Zastępuje sprzęt: grzałka sterowana PWM
   nagrzewa blok, blok nagrzewa czujnik. Wszystko w liczbach całkowitych, żeby wynik był taki sam
   na każdym układzie. Jeden krok modelu to 0,5 s. Temperatury w setnych częściach stopnia. */
#ifndef OBIEKT_H
#define OBIEKT_H
#include <stdint.h>

#define OB_KROK_MS      500U            /* czas jednego kroku modelu */
#define OB_OPOZNIENIE   6U              /* opóźnienie 6 kroków = 3 s */
#define OB_BLOK_K       7U              /* blok: stała czasowa 2^7 kroków = 64 s */
#define OB_CZUJNIK_K    4U              /* czujnik: stała czasowa 2^4 kroków = 8 s */
#define OB_PRZYROST_MAX 10000L          /* pełna moc podnosi temperaturę o 100,00 st. C */

typedef struct {
    int16_t linia[OB_OPOZNIENIE];       /* moc z ostatnich kroków: bufor kołowy (-> 16.3) */
    uint8_t i;
    int32_t blok;                       /* przyrost temperatury bloku, z 7 bitami ułamka */
    int32_t czujnik;                    /* przyrost temperatury czujnika, z 4 bitami ułamka */
    int16_t otoczenie;                  /* temperatura otoczenia */
    int16_t zaklocenie;                 /* chłodzenie dodatkowe, np. wentylator: o tyle mniej */
} obiekt_t;

static inline void obiekt_init(obiekt_t *o, int16_t otoczenie)
{
    uint8_t i;

    for (i = 0; i < OB_OPOZNIENIE; i++) {
        o->linia[i] = 0;
    }
    o->i = 0;
    o->blok = 0;
    o->czujnik = 0;
    o->otoczenie = otoczenie;
    o->zaklocenie = 0;
}

/* moc: 0 .. 32767 (wypełnienie PWM w Q15). Wynik: temperatura czujnika. */
static inline int16_t obiekt_krok(obiekt_t *o, int16_t moc)
{
    int16_t stara = o->linia[o->i];     /* moc sprzed OB_OPOZNIENIE kroków */
    int32_t cel;

    o->linia[o->i] = moc;
    o->i = (uint8_t)((o->i + 1U == OB_OPOZNIENIE) ? 0U : o->i + 1U);

    /* Przyrost temperatury, do którego blok dąży przy tej mocy */
    cel = (((int32_t)stara * OB_PRZYROST_MAX) >> 15) - o->zaklocenie;
    o->blok += cel - (o->blok >> OB_BLOK_K);                /* dwa filtry wykładnicze (-> 44.5) */
    o->czujnik += (o->blok >> OB_BLOK_K) - (o->czujnik >> OB_CZUJNIK_K);
    return (int16_t)(o->otoczenie + (o->czujnik >> OB_CZUJNIK_K));
}

#endif
