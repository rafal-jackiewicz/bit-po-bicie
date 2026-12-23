/* Rozdział 44: sprawdzenie filtrów na PC (-> 19.6, 19.7).
   gcc -m32 -Wall -I.. -I../../wspolne -o testy testy.c -lm && ./testy */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "filtry.h"
#include "fir_wsp.h"

static int porownaj(const void *a, const void *b)
{
    return *(const int16_t *)a - *(const int16_t *)b;
}

int main(void)
{
    int16_t x[5], t[5];
    long n, liczba = 0;
    kroczaca_t kr;
    wykl_t wy;
    fir_t fi;
    uint16_t okno[KROCZACA_N];
    double y = 1000.0, blad_wykl = 0.0, blad_fir = 0.0;
    int16_t linia[FIR_N];
    unsigned i;

    /* mediany: wszystkie układy pięciu wartości z zakresu 0...5 */
    for (n = 0; n < 6 * 6 * 6 * 6 * 6; n++) {
        long v = n;

        for (i = 0; i < 5; i++) {
            x[i] = t[i] = (int16_t)(v % 6 - 2);
            v /= 6;
        }
        qsort(t, 5, sizeof t[0], porownaj);
        assert(mediana5(x) == t[2]);
        t[0] = x[0]; t[1] = x[1]; t[2] = x[2];
        qsort(t, 3, sizeof t[0], porownaj);
        assert(mediana3(x[0], x[1], x[2]) == t[1]);
        liczba++;
    }
    printf("mediany: %ld ukladow zgodnych z sortowaniem\n", liczba);

    /* średnia krocząca: suma bieżąca kontra suma liczona za każdym razem od nowa */
    kroczaca_init(&kr, 0);
    for (i = 0; i < KROCZACA_N; i++) {
        okno[i] = 0;
    }
    srand(1);
    for (n = 0; n < 1000000; n++) {
        uint16_t p = (uint16_t)(rand() & 0xFFFF);
        uint32_t s = 0;

        okno[n % KROCZACA_N] = p;
        for (i = 0; i < KROCZACA_N; i++) {
            s += okno[i];
        }
        assert(kroczaca_krok(&kr, p) == (uint16_t)((s + KROCZACA_N / 2) >> KROCZACA_LOG2));
    }
    printf("srednia kroczaca: 1000000 probek 16-bitowych zgodnych z suma liczona od nowa\n");

    /* filtr wykładniczy i FIR kontra rachunek w double */
    wykl_init(&wy, 3, 1000);
    fir_init(&fi, 0);
    for (i = 0; i < FIR_N; i++) {
        linia[i] = 0;
    }
    for (n = 0; n < 1000000; n++) {
        int16_t p = (int16_t)(rand() % 4096);
        double d = 0.0, r;

        y += (p - y) / 8.0;
        r = fabs(wykl_krok(&wy, p) - y);
        if (r > blad_wykl) {
            blad_wykl = r;
        }
        for (i = FIR_N - 1; i > 0; i--) {
            linia[i] = linia[i - 1];
        }
        linia[0] = p;
        for (i = 0; i < FIR_N; i++) {
            d += fir_wsp[i] / 32768.0 * linia[i];
        }
        r = fabs(fir_krok(&fi, fir_wsp, FIR_N, p) - d);
        if (r > blad_fir) {
            blad_fir = r;
        }
    }
    printf("filtr wykladniczy k=3: najwieksza roznica wzgledem double %.3f\n", blad_wykl);
    printf("FIR 7: najwieksza roznica wzgledem double %.3f\n", blad_fir);
    return 0;
}
