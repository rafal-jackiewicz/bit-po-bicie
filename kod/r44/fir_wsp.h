/* Wytworzone przez pc/fir_wsp.py – nie poprawiać ręcznie.
   Filtr dolnoprzepustowy FIR, 7 współczynników Q15, okno Hamminga,
   częstotliwość graniczna 0.125 częstotliwości próbkowania. Suma = 32768 (1,0). */
#ifndef FIR_WSP_H
#define FIR_WSP_H
#include <stdint.h>
#include "pamiec.h"

#define FIR_N   7U

static const W_FLASH int16_t fir_wsp[FIR_N] = {
    278, 2286, 8029, 11582, 8029, 2286, 278
};

#endif
