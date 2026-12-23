/* Rozdział 39.1: model pamięci Flash w zwykłej tablicy. Dwie strony po 32 bajty.
   Kasowanie ustawia wszystkie bity strony, programowanie może bity tylko zerować.
   Model liczy kasowania i potrafi „wyłączyć zasilanie” po zadanej liczbie operacji. */
#ifndef PAMIEC_MODEL_H
#define PAMIEC_MODEL_H
#include <stdint.h>

#if defined(__SDCC)
#define W_XDATA     __xdata             /* 8051: większe tablice do pamięci rozszerzonej (-> 22.7) */
#else
#define W_XDATA
#endif

#define MODEL_STRONA    32U             /* bajtów w stronie */
#define MODEL_STRON     2U
#define MODEL_ROZMIAR   (MODEL_STRONA * MODEL_STRON)
#define BEZ_AWARII      0xFFFFU

static W_XDATA uint8_t model[MODEL_ROZMIAR];
static uint16_t model_kasowan[MODEL_STRON];     /* licznik kasowań każdej strony */
static uint16_t model_budzet = BEZ_AWARII;      /* ile operacji zostało do zaniku zasilania */

static uint8_t model_zasilanie(void)            /* 0: zasilania już nie ma, operacja przepada */
{
    if (model_budzet == BEZ_AWARII) {
        return 1;
    }
    if (model_budzet == 0) {
        return 0;
    }
    model_budzet--;
    return 1;
}

static void model_kasuj(uint8_t strona)         /* cała strona: same jedynki */
{
    uint8_t i;

    if (!model_zasilanie()) {
        return;
    }
    for (i = 0; i < MODEL_STRONA; i++) {
        model[(uint8_t)(strona * MODEL_STRONA + i)] = 0xFF;
    }
    model_kasowan[strona]++;
}

static void model_programuj(uint8_t adres, uint8_t bajt)
{
    if (!model_zasilanie()) {
        return;
    }
    model[adres] &= bajt;                       /* programowanie tylko zeruje bity */
}

static uint8_t model_czytaj(uint8_t adres)
{
    return model[adres];
}

static void model_init(void)                    /* pamięć prosto z fabryki */
{
    uint8_t i;

    for (i = 0; i < MODEL_ROZMIAR; i++) {
        model[i] = 0xFF;
    }
    model_kasowan[0] = 0;
    model_kasowan[1] = 0;
    model_budzet = BEZ_AWARII;
}

#endif
