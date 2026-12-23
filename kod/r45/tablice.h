/* Rozdział 45: stałe dla funkcji bez math.h. Plik wytworzony przez pc/tablice.py. */
#ifndef TABLICE_H
#define TABLICE_H
#include <stdint.h>
#include "pamiec.h"

/* 45.2: sinus w pierwszej ćwiartce, 32767 * sin(90 st. * i / 64), i = 0...64 */
#define SIN_LOG2    6U
static const W_FLASH int16_t SIN_CW[65] = {
        0,   804,  1608,  2410,  3212,  4011,  4808,  5602,
     6393,  7179,  7962,  8739,  9512, 10278, 11039, 11793,
    12539, 13279, 14010, 14732, 15446, 16151, 16846, 17530,
    18204, 18868, 19519, 20159, 20787, 21403, 22005, 22594,
    23170, 23731, 24279, 24811, 25329, 25832, 26319, 26790,
    27245, 27683, 28105, 28510, 28898, 29268, 29621, 29956,
    30273, 30571, 30852, 31113, 31356, 31580, 31785, 31971,
    32137, 32285, 32412, 32521, 32609, 32678, 32728, 32757,
    32767,
};

/* 45.5: kąty arctg(2^-i); 65536 jednostek to pełny obrót */
#define CORDIC_N    14U
static const W_FLASH uint16_t CORDIC_KAT[14] = {
     8192,  4836,  2555,  1297,   651,   326,   163,    81,
       41,    20,    10,     5,     3,     1,
};
/* wzmocnienie CORDIC K = 1.646760; 1/K w Q14 i w Q15 */
#define CORDIC_1_K_Q14  9949
#define CORDIC_1_K_Q15  19898L

/* 45.7: 2^(i/16) - 1 w Q15, i = 0...16 */
static const W_FLASH uint16_t EXP2_TAB[17] = {
        0,  1451,  2966,  4548,  6200,  7925,  9727, 11608,
    13573, 15625, 17767, 20005, 22341, 24781, 27329, 29989,
    32768,
};

/* 45.8: sin(90 st. * t) = t * (A1 + t^2 * (A3 + t^2 * A5)), współczynniki w Q14:
   a1 = 1.570337, a3 = -0.642107, a5 = 0.071770 */
#define WIEL_A1     25728
#define WIEL_A3     (-10520)
#define WIEL_A5     1176

#endif
