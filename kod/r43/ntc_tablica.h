/* Rozdział 43: tablice termistora NTC 10 kOhm (Vishay NTCLE100E3103) w dzielniku z 10 kOhm,
   ADC 10-bitowy. Plik wytworzony programem pc/ntc_tablica.py - nie poprawiać ręcznie. */
#ifndef NTC_TABLICA_H
#define NTC_TABLICA_H
#include <stdint.h>
#include "pamiec.h"

/* Tablica równomierna: temperatura w dziesiątych częściach stopnia dla kodów 32, 64, ..., 992 */
#define NTC_KOD0        32
#define NTC_PRZES       5       /* odstęp punktów: 2^5 = 32 kody */
#define NTC_PUNKTOW     31
static const W_FLASH int16_t ntc_temp[31] = {
     1269,  1005,   861,   761,   684,   621,   568,   521,
      479,   440,   404,   371,   339,   308,   279,   250,
      222,   194,   165,   137,   108,    79,    48,    16,
      -18,   -55,   -97,  -144,  -201,  -275,  -390,
};

/* Tablica według temperatury: kody ADC dla -40, -30, ..., 120 st. C (rezystancje z tabeli noty) */
#define NTC_WEZLOW      17
static const W_FLASH int16_t ntc_wezel_kod[17] = {
       38,    50,    65,    86,   114,   153,   204,   271,   356,
      457,   569,   681,   783,   867,   928,   969,   994,
};
static const W_FLASH int16_t ntc_wezel_temp[17] = {
     1200,  1100,  1000,   900,   800,   700,   600,   500,   400,
      300,   200,   100,     0,  -100,  -200,  -300,  -400,
};

#endif
