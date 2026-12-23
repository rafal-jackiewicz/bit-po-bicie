/* Rozdział 45: funkcje matematyczne bez math.h i bez typu float.
   Kąt jest liczbą 16-bitową bez znaku: 65536 jednostek to pełny obrót, więc 0x4000 to 90 stopni.
   Sinus i cosinus wychodzą w formacie Q15 (tablica, wielomian) albo Q14 (CORDIC).
   Przesunięcie w prawo liczby ujemnej jest tu arytmetyczne (-> 12.11). */
#ifndef FUNKCJE_H
#define FUNKCJE_H
#include <stdint.h>
#include "pamiec.h"
#include "tablice.h"

#define KAT_90      0x4000U
#define KAT_180     0x8000U

/* ---- 45.2. Sinus z tablicy ćwiartki okresu: 256 kroków na obrót ---- */
static inline int16_t sin_tab(uint16_t kat)
{
    uint8_t n = (uint8_t)(kat >> 8);            /* numer kroku 0...255 */
    uint8_t i = (uint8_t)(n & 0x3FU);           /* pozycja w ćwiartce 0...63 */
    int16_t y;

    if (n & 0x40U) {                            /* ćwiartki druga i czwarta: tablica od końca */
        i = (uint8_t)(64U - i);
    }
    y = SIN_CW[i];
    return (n & 0x80U) ? (int16_t)-y : y;       /* druga połowa okresu: znak minus */
}

/* ---- 45.3. Sinus z tablicy z interpolacją liniową: pełne 16 bitów kąta ---- */
static inline int16_t sin_interp(uint16_t kat)
{
    uint16_t p = (uint16_t)(kat & 0x3FFFU);     /* pozycja w ćwiartce, 14 bitów */
    uint8_t i, u;
    int16_t y;

    if (kat & KAT_90) {
        p = (uint16_t)(0x4000U - p);            /* odbicie: p = 1...0x4000 */
    }
    i = (uint8_t)(p >> 8);                      /* numer odcinka tablicy 0...64 */
    u = (uint8_t)p;                             /* położenie wewnątrz odcinka 0...255 */
    y = SIN_CW[i];
    if (u != 0U) {                              /* dla i = 64 zawsze u = 0 */
        uint16_t przyrost = (uint16_t)(SIN_CW[i + 1U] - y);

        y = (int16_t)(y + (int16_t)(((uint32_t)przyrost * u + 128U) >> 8));
    }
    return (kat & KAT_180) ? (int16_t)-y : y;
}

static inline int16_t cos_interp(uint16_t kat)
{
    return sin_interp((uint16_t)(kat + KAT_90));    /* cos(a) = sin(a + 90 st.), modulo 2^16 */
}

/* ---- 45.4. Pierwiastek całkowity bit po bicie: największe r, dla którego r * r <= x ---- */
static inline uint16_t pierwiastek32(uint32_t x)
{
    uint32_t r = 0, bit = 1UL << 30;            /* bit: kolejne potęgi czwórki, od największej */

    while (bit > x) {
        bit >>= 2;
    }
    while (bit != 0U) {
        if (x >= r + bit) {                     /* czy kolejny bit wyniku może być jedynką? */
            x -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return (uint16_t)r;
}

/* ---- 45.5. CORDIC, tryb obrotu: sinus i cosinus kąta, wynik Q14 ---- */
static inline void cordic_sincos(uint16_t kat, int16_t *sinus, int16_t *cosinus)
{
    int16_t x = CORDIC_1_K_Q14;                 /* wektor (1/K, 0): po obrotach ma długość 1 */
    int16_t y = 0;
    int16_t z;                                  /* kąt, który został do obrócenia */
    uint8_t i, odwroc = 0;

    if ((uint16_t)(kat + KAT_90) > KAT_180) {   /* poza zakresem -90...+90 st.: obrót o 180 st. */
        kat = (uint16_t)(kat + KAT_180);
        odwroc = 1;
    }
    z = (int16_t)kat;
    for (i = 0; i < CORDIC_N; i++) {
        int16_t dx = (int16_t)(x >> i);
        int16_t dy = (int16_t)(y >> i);

        if (z >= 0) {                           /* obrót w lewo o arctg(2^-i) */
            x = (int16_t)(x - dy);
            y = (int16_t)(y + dx);
            z = (int16_t)(z - (int16_t)CORDIC_KAT[i]);
        } else {                                /* obrót w prawo */
            x = (int16_t)(x + dy);
            y = (int16_t)(y - dx);
            z = (int16_t)(z + (int16_t)CORDIC_KAT[i]);
        }
    }
    *sinus = odwroc ? (int16_t)-y : y;
    *cosinus = odwroc ? (int16_t)-x : x;
}

/* ---- 45.6. CORDIC, tryb wektorowy: kąt i długość wektora (x, y) ---- */
static inline uint16_t cordic_biegunowe(int16_t x0, int16_t y0, uint16_t *modul)
{
    int32_t x = (int32_t)x0 * 256;              /* 8 bitów zapasu na ułamek */
    int32_t y = (int32_t)y0 * 256;
    uint16_t z = 0;                             /* kąt zebrany do tej pory */
    uint8_t i;

    if (x < 0) {                                /* lewa półpłaszczyzna: obrót o 180 st. */
        x = -x;
        y = -y;
        z = KAT_180;
    }
    for (i = 0; i < CORDIC_N; i++) {
        int32_t dx = x >> i;
        int32_t dy = y >> i;

        if (y >= 0) {                           /* wektor nad osią: obrót w prawo */
            x += dy;
            y -= dx;
            z = (uint16_t)(z + CORDIC_KAT[i]);
        } else {                                /* wektor pod osią: obrót w lewo */
            x -= dy;
            y += dx;
            z = (uint16_t)(z - CORDIC_KAT[i]);
        }
    }
    /* x = K * długość * 256; mnożymy przez 1/K w Q15 */
    *modul = (uint16_t)((((x + 128) >> 8) * CORDIC_1_K_Q15 + (1L << 14)) >> 15);
    return z;
}

/* ---- 45.7. Logarytm dwójkowy: wynik Q5.11 (2048 = 1,0); dla x = 0 zwraca 0 ---- */
static inline uint16_t log2_q11(uint32_t x)
{
    uint16_t m, wynik;
    uint8_t n = 31, i;

    if (x == 0U) {
        return 0;
    }
    while ((x & 0x80000000UL) == 0U) {          /* normalizacja: najstarsza jedynka na bit 31 */
        x <<= 1;
        n--;
    }
    wynik = n;                                  /* część całkowita: numer najstarszej jedynki */
    m = (uint16_t)(x >> 16);                    /* mantysa od 1,0 do 2,0 w Q15 */
    for (i = 0; i < 11U; i++) {                 /* 11 bitów ułamka, od najstarszego */
        uint32_t kw = (uint32_t)m * m;          /* kwadrat w Q30: od 1,0 do 4,0 */

        wynik <<= 1;
        if (kw & 0x80000000UL) {                /* kwadrat >= 2: bit 1, mantysę dzielimy przez 2 */
            wynik |= 1U;
            m = (uint16_t)(kw >> 16);
        } else {
            m = (uint16_t)(kw >> 15);
        }
    }
    return wynik;
}

/* ---- 45.7. Funkcja wykładnicza 2^y dla y w Q5.11; wynik zaokrąglony do liczby całkowitej ---- */
static inline uint32_t exp2_q11(uint16_t y)
{
    uint8_t n = (uint8_t)(y >> 11);             /* część całkowita wykładnika 0...31 */
    uint8_t i = (uint8_t)((y >> 7) & 0x0FU);    /* numer odcinka tablicy 0...15 */
    uint8_t u = (uint8_t)(y & 0x7FU);           /* położenie wewnątrz odcinka 0...127 */
    uint16_t przyrost = (uint16_t)(EXP2_TAB[i + 1U] - EXP2_TAB[i]);
    uint32_t m;

    /* m = 2^ułamek w Q15: od 32768 do 65535 */
    m = 32768UL + EXP2_TAB[i] + (((uint32_t)przyrost * u + 64U) >> 7);
    if (n >= 15U) {
        return m << (n - 15U);
    }
    return (m + (1UL << (14U - n))) >> (15U - n);   /* przesunięcie z zaokrągleniem */
}

/* ---- 45.8. Sinus wielomianem piątego stopnia, schemat Hornera, wynik Q15 ---- */
static inline int16_t sin_wiel(uint16_t kat)
{
    uint16_t p = (uint16_t)(kat & 0x3FFFU);
    int32_t t, t2, r;

    if (kat & KAT_90) {
        p = (uint16_t)(0x4000U - p);
    }
    t = (int32_t)p << 1;                        /* Q15: 0...32768 odpowiada 0...90 st. */
    t2 = (t * t) >> 15;                         /* t^2 w Q15 */
    r = WIEL_A5;                                /* współczynniki w Q14 */
    r = WIEL_A3 + ((r * t2) >> 15);
    r = WIEL_A1 + ((r * t2) >> 15);
    r = (r * t) >> 14;                          /* Q14 * Q15 >> 14 = Q15 */
    if (r > 32767) {
        r = 32767;
    }
    return (int16_t)((kat & KAT_180) ? -r : r);
}

#endif
