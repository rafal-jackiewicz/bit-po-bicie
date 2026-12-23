/* Rozdział 52.4: ciśnienie BMP280 rachunkiem 64-bitowym – wzór zalecany przez notę
   (rozdz. 3.11.3). Wynik w formacie Q24.8: paskale razy 256. Służy do porównania
   dokładności i kosztu z wersją 32-bitową (bmp280_rachunek.h). */
#ifndef BMP280_RACHUNEK64_H
#define BMP280_RACHUNEK64_H
#include "bmp280_rachunek.h"

static inline uint32_t bmp280_cisnienie_64(const bmp280_kal_t *k, int32_t t_fine, int32_t adc_p)
{
    int64_t v1, v2, p;

    v1 = (int64_t)t_fine - 128000;
    v2 = v1 * v1 * (int64_t)k->p6;
    v2 = v2 + (v1 * (int64_t)k->p5) * 131072;           /* << 17 */
    v2 = v2 + (int64_t)k->p4 * 34359738368LL;           /* << 35 */
    v1 = ((v1 * v1 * (int64_t)k->p3) >> 8) + (v1 * (int64_t)k->p2) * 4096;
    /* Nota: ((1 << 47) + v1) * p1 >> 33. Składnik 2^47 * p1 dzieli się przez 2^33 bez
       reszty, więc wolno go dodać po przesunięciu, jako p1 * 2^14. Wynik jest ten sam,
       a w wyrażeniu nie ma dodawania stałej 64-bitowej, które SDCC 4.0.0 kompiluje źle
       (gubi starsze 32 bity stałej; najmniejszy przykład: sdcc_stala64.c). */
    v1 = ((v1 * (int64_t)k->p1) >> 33) + (int64_t)k->p1 * 16384;
    if (v1 == 0) {
        return 0;
    }
    p = 1048576 - adc_p;
    p = ((p * 2147483648LL - v2) * 3125) / v1;          /* << 31 */
    v1 = ((int64_t)k->p9 * (p >> 13) * (p >> 13)) >> 25;
    v2 = ((int64_t)k->p8 * p) >> 19;
    p = ((p + v1 + v2) >> 8) + (int64_t)k->p7 * 16;
    return (uint32_t)p;
}

#endif
