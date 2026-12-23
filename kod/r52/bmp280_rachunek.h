/* Rozdział 52.4: przeliczenie surowych wyników BMP280 na temperaturę i ciśnienie.
   Wzory pochodzą z noty katalogowej (rozdz. 3.11.3 i dodatek 8.2, kod producenta rev. 1.1):
   rachunek w 32 bitach, bez liczb zmiennoprzecinkowych. Zmiany względem noty:
     – przesunięcia w lewo liczb, które mogą być ujemne, zapisane jako mnożenia
       (przesunięcie w lewo liczby ujemnej jest w C zachowaniem niezdefiniowanym);
     – współczynniki i wynik pośredni t_fine przekazywane jawnie, bez zmiennych globalnych.
   Przesunięcia w prawo liczb ujemnych zostają: wzory zakładają przesunięcie arytmetyczne
   (-> 6.3), a założenie sprawdza kompilator. */
#ifndef BMP280_RACHUNEK_H
#define BMP280_RACHUNEK_H
#include <stdint.h>
#include "zalozenia.h"
#include "pola.h"
#include "bmp280_rej.h"

ZALOZENIE((-8L >> 1) == -4L, przesuniecie_arytmetyczne);

typedef struct {                /* współczynniki kalibracji: tabela 17 noty */
    uint16_t t1;
    int16_t t2, t3;
    uint16_t p1;
    int16_t p2, p3, p4, p5, p6, p7, p8, p9;
} bmp280_kal_t;

/* 24 bajty odczytane spod adresu 0x88 -> 12 współczynników. W układzie każda liczba ma
   młodszy bajt pod niższym adresem; t1 i p1 są bez znaku, pozostałe ze znakiem. */
static inline void bmp280_kal_rozpakuj(bmp280_kal_t *k, const uint8_t *b)
{
    k->t1 = wez16_le(&b[0]);
    k->t2 = wez16s_le(&b[2]);
    k->t3 = wez16s_le(&b[4]);
    k->p1 = wez16_le(&b[6]);
    k->p2 = wez16s_le(&b[8]);
    k->p3 = wez16s_le(&b[10]);
    k->p4 = wez16s_le(&b[12]);
    k->p5 = wez16s_le(&b[14]);
    k->p6 = wez16s_le(&b[16]);
    k->p7 = wez16s_le(&b[18]);
    k->p8 = wez16s_le(&b[20]);
    k->p9 = wez16s_le(&b[22]);
}

/* Trzy bajty wyniku (msb, lsb, xlsb) -> liczba 20-bitowa. Starszy bajt jest pierwszy,
   a cztery najmłodsze bity leżą w starszej połowie trzeciego bajtu. */
static inline uint32_t bmp280_surowy(const uint8_t *b)
{
    return ((uint32_t)b[0] << 12) | ((uint32_t)b[1] << 4) | ((uint32_t)b[2] >> 4);
}

/* Temperatura w drobnych jednostkach producenta: 5120 jednostek na stopień. */
static inline int32_t bmp280_t_fine(const bmp280_kal_t *k, int32_t adc_t)
{
    int32_t v1, v2, d;

    v1 = (((adc_t >> 3) - ((int32_t)k->t1 * 2)) * (int32_t)k->t2) >> 11;
    d = (adc_t >> 4) - (int32_t)k->t1;
    v2 = (((d * d) >> 12) * (int32_t)k->t3) >> 14;
    return v1 + v2;
}

/* Temperatura w setnych częściach stopnia: 2508 = 25,08 °C. */
static inline int16_t bmp280_temperatura(int32_t t_fine)
{
    return (int16_t)((t_fine * 5 + 128) >> 8);
}

/* Ciśnienie w paskalach: 100653 = 1006,53 hPa. Zero oznacza współczynniki, z których
   wyszłoby dzielenie przez zero. */
static inline uint32_t bmp280_cisnienie(const bmp280_kal_t *k, int32_t t_fine, int32_t adc_p)
{
    int32_t v1, v2, kw;
    uint32_t p;

    v1 = (t_fine >> 1) - 64000L;
    kw = (v1 >> 2) * (v1 >> 2);                         /* kwadrat, używany dwa razy */
    v2 = (kw >> 11) * (int32_t)k->p6;
    v2 = v2 + (v1 * (int32_t)k->p5) * 2;
    v2 = (v2 >> 2) + (int32_t)k->p4 * 65536L;
    v1 = ((((int32_t)k->p3 * (kw >> 13)) >> 3) + (((int32_t)k->p2 * v1) >> 1)) >> 18;
    v1 = ((32768L + v1) * (int32_t)k->p1) >> 15;
    if (v1 == 0) {
        return 0;
    }
    p = ((uint32_t)(1048576L - adc_p) - (uint32_t)(v2 >> 12)) * 3125UL;
    if (p < 0x80000000UL) {
        p = (p << 1) / (uint32_t)v1;                    /* mnożenie przez 2 mieści się */
    } else {
        p = (p / (uint32_t)v1) * 2UL;                   /* nie mieści się: najpierw dzielimy */
    }
    v1 = ((int32_t)k->p9 * (int32_t)(((p >> 3) * (p >> 3)) >> 13)) >> 12;
    v2 = ((int32_t)(p >> 2) * (int32_t)k->p8) >> 13;
    return (uint32_t)((int32_t)p + ((v1 + v2 + (int32_t)k->p7) >> 4));
}

#endif
