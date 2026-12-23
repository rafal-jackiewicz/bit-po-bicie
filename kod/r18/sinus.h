/* Rozdział 18.6: sinus z tablicy przeglądowej.
   Argument: faza 0..255 odpowiada pełnemu okresowi. Wynik: 128 + 127 * sin, czyli 1..255.
   Tablica zawiera tylko ćwierć okresu (64 bajty); resztę daje symetria. Próbki są wzięte
   w połowie kroku, sin((i + 0,5) * 2 * pi / 256), dzięki czemu odbicie to po prostu 63 - i. */
#ifndef SINUS_H
#define SINUS_H
#include <stdint.h>
#include "pamiec.h"

static const W_FLASH uint8_t CWIARTKA[64] = {
      2,   5,   8,  11,  14,  17,  20,  23,  26,  29,  32,  35,  38,  41,  44,  47,
     50,  53,  56,  58,  61,  64,  67,  69,  72,  74,  77,  79,  82,  84,  86,  89,
     91,  93,  95,  97,  99, 101, 103, 105, 106, 108, 110, 111, 113, 114, 115, 117,
    118, 119, 120, 121, 122, 123, 124, 124, 125, 125, 126, 126, 127, 127, 127, 127
};

static inline uint8_t sinus8(uint8_t faza)
{
    uint8_t i = faza & 0x3FU;                   /* położenie w ćwiartce */
    uint8_t v;

    if (faza & 0x40U) {                         /* druga i czwarta ćwiartka: tablica od końca */
        i = (uint8_t)(63U - i);
    }
    v = CWIARTKA[i];
    if (faza & 0x80U) {                         /* druga połowa okresu: wartości ujemne */
        return (uint8_t)(128U - v);
    }
    return (uint8_t)(128U + v);
}

#endif
