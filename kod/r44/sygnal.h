/* Rozdział 44: sygnały próbne. Szum pochodzi z generatora liczb pseudolosowych,
   żeby wydruk był taki sam na każdym układzie i przy każdym uruchomieniu. */
#ifndef SYGNAL_H
#define SYGNAL_H
#include <stdint.h>

static uint16_t szum_stan = 12345U;

/* Generator xorshift: trzy przesunięcia i trzy operacje XOR (rejestry tego rodzaju -> 47).
   Wynik od -8 do +8, średnio zero. */
static int16_t szum(void)
{
    szum_stan ^= (uint16_t)(szum_stan << 7);
    szum_stan ^= (uint16_t)(szum_stan >> 9);
    szum_stan ^= (uint16_t)(szum_stan << 8);
    return (int16_t)((int16_t)(szum_stan & 0x0FU) - 8 + (int16_t)((szum_stan >> 8) & 1U));
}

static void szum_od_nowa(void)
{
    szum_stan = 12345U;
}

#endif
