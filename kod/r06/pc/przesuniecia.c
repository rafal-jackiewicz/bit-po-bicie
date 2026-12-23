/* Rozdział 6: wzory z rozdziału sprawdzone dla wszystkich wartości.
   Program dla komputera PC:  gcc -Wall -o przesuniecia przesuniecia.c && ./przesuniecia */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

/* --- 6.3: dzielenie liczby ze znakiem przez 2^n z zaokrągleniem w dół ---------- */

/* Dzielenie całkowite z zaokrągleniem w dół (do minus nieskończoności). */
int dziel_w_dol(int a, int b)
{
    int q = a / b;                          /* język C zaokrągla w stronę zera */
    if ((a % b != 0) && ((a < 0) != (b < 0))) {
        q--;
    }
    return q;
}

/* --- 6.5: rotacje ----------------------------------------------------------------- */

uint8_t rotuj_w_lewo(uint8_t x, uint8_t n)
{
    n &= 7;                                 /* rotacja o 8 to to samo co o 0 */
    return (uint8_t)((x << n) | (x >> ((8 - n) & 7)));
}

uint8_t rotuj_w_prawo(uint8_t x, uint8_t n)
{
    n &= 7;
    return (uint8_t)((x >> n) | (x << ((8 - n) & 7)));
}

/* Rotacja w lewo przez przeniesienie: dziewięć bitów w kółku (C i bajt). */
uint8_t rotuj_w_lewo_przez_c(uint8_t x, uint8_t *c)
{
    uint8_t wypada = x >> 7;                /* bit 7 trafi do C */
    x = (uint8_t)((x << 1) | *c);           /* dotychczasowe C wchodzi na miejsce bitu 0 */
    *c = wypada;
    return x;
}

/* Przesunięcie liczby 16-bitowej w lewo wykonane na dwóch bajtach, tak jak robi to rdzeń 8-bitowy. */
uint16_t przesun16_bajtami(uint8_t starszy, uint8_t mlodszy)
{
    uint8_t c = 0;
    mlodszy = rotuj_w_lewo_przez_c(mlodszy, &c);    /* C = 0, więc to zwykłe przesunięcie */
    starszy = rotuj_w_lewo_przez_c(starszy, &c);    /* bit 7 młodszego bajtu wchodzi do starszego */
    return (uint16_t)((starszy << 8) | mlodszy);
}

/* --- 6.6: dzielenie przez 2^n z zaokrągleniem do najbliższej ----------------------- */

uint16_t dziel_zaokr(uint16_t x, uint8_t n)
{
    return (uint16_t)((x + (1U << (n - 1))) >> n);  /* dodaj połowę dzielnika, potem przesuń */
}

/* --- 6.8: mnożenie przez stałą ------------------------------------------------------- */

uint16_t razy10(uint16_t x)
{
    return (uint16_t)((x << 3) + (x << 1));         /* 10 = 8 + 2 */
}

uint16_t razy7(uint16_t x)
{
    return (uint16_t)((x << 3) - x);                /* 7 = 8 - 1 */
}

/* --- 6.9: wyrównanie do wielokrotności 2^n ------------------------------------------- */

uint16_t wyrownaj_w_dol(uint16_t x, uint16_t a)     /* a musi być potęgą dwójki */
{
    return (uint16_t)(x & ~(a - 1));
}

uint16_t wyrownaj_w_gore(uint16_t x, uint16_t a)
{
    return (uint16_t)((x + a - 1) & ~(a - 1));
}

int main(void)
{
    unsigned x, n;
    int s;

    for (x = 0; x < 256; x++) {
        for (n = 0; n < 8; n++) {
            unsigned potega = 1U << n;

            assert((uint8_t)(x << n) == (uint8_t)(x * potega));     /* 6.1: w lewo = razy 2^n (modulo 256) */
            assert((x >> n) == x / potega);                          /* 6.2: w prawo = dzielenie */
            assert((x & (potega - 1)) == x % potega);                /* 6.7: maska = reszta */
            assert(x == ((x >> n) << n) + (x & (potega - 1)));       /* iloraz i reszta składają się na x */

            assert(rotuj_w_prawo(rotuj_w_lewo((uint8_t)x, (uint8_t)n), (uint8_t)n) == x);   /* 6.5 */
        }
        assert(rotuj_w_lewo((uint8_t)x, 8) == x);
    }

    for (s = -128; s < 128; s++) {                                   /* 6.3: liczby ze znakiem */
        for (n = 0; n < 8; n++) {
            assert(((int8_t)s >> n) == dziel_w_dol(s, 1 << n));
        }
    }

    for (x = 0; x < 65536; x++) {
        if (x < 6553) {
            assert(razy10((uint16_t)x) == x * 10);                   /* 6.8 */
        }
        if (x < 9362) {
            assert(razy7((uint16_t)x) == x * 7);
        }
        assert(przesun16_bajtami((uint8_t)(x >> 8), (uint8_t)x) == (uint16_t)(x << 1));     /* 6.5 */

        for (n = 1; n < 8; n++) {
            unsigned a = 1U << n;
            if (x < 65536 - a) {
                unsigned dokladnie2 = (2 * x + a) / (2 * a);         /* zaokrąglenie do najbliższej, połówki w górę */
                assert(dziel_zaokr((uint16_t)x, (uint8_t)n) == dokladnie2);          /* 6.6 */
                assert(wyrownaj_w_dol((uint16_t)x, (uint16_t)a) == x / a * a);       /* 6.9 */
                assert(wyrownaj_w_gore((uint16_t)x, (uint16_t)a) == (x + a - 1) / a * a);
            }
        }
    }
    printf("Wszystkie wzory sprawdzone.\n\n");

    printf("22 << 1 = %d, 22 << 3 = %d, (uint8_t)(22 << 4) = %d\n", 22 << 1, 22 << 3, (uint8_t)(22 << 4));
    printf("181 >> 3 = %d, 181 & 7 = %d\n", 181 >> 3, 181 & 7);
    printf("-7 / 2 = %d, ale -7 >> 1 = %d\n", -7 / 2, -7 >> 1);
    printf("bez zaokraglania: 15 >> 3 = %d, z zaokragleniem: %d\n", 15 >> 3, dziel_zaokr(15, 3));
    printf("13 * 10 = %d\n", razy10(13));
    printf("wyrownanie 19 do 8: w dol %d, w gore %d\n", wyrownaj_w_dol(19, 8), wyrownaj_w_gore(19, 8));
    return 0;
}
