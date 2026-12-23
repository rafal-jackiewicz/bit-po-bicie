/* Rozdział 8: działania stałoprzecinkowe porównane z obliczeniami na liczbach double.
   Program dla komputera PC:  gcc -Wall -o staly staly.c -lm && ./staly */
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

/* --- 8.3: konwersje --------------------------------------------------------------------- */

/* Stałe zaokrąglone do najbliższej. Dodanie i odjęcie 32768 sprawia, że rzutowanie
   obcina zawsze liczbę dodatnią, więc zaokrąglenie działa także dla stałych ujemnych. */
#define Q8_8(x)   ((int16_t)((int32_t)((x) * 256.0 + 32768.5) - 32768))
#define Q1_15(x)  ((int16_t)((int32_t)((x) * 32768.0 + 32768.5) - 32768))

double q8_8_na_double(int16_t x) { return x / 256.0; }

/* --- 8.4: dodawanie liczb w różnych formatach ------------------------------------------- */

int16_t dodaj_q8_8_i_q4_12(int16_t a_q8_8, int16_t b_q4_12)
{
    return (int16_t)(a_q8_8 + ((b_q4_12 + 8) >> 4));    /* wyrównaj przecinki: 12 - 8 = 4 pozycje */
}

/* --- 8.5: mnożenie ------------------------------------------------------------------------ */

int16_t q8_8_mnoz(int16_t a, int16_t b)
{
    int32_t iloczyn = (int32_t)a * b;               /* Q16.16 */
    return (int16_t)((iloczyn + 128) >> 8);         /* Q8.8 */
}

/* Q1.15 * Q1.15 -> Q1.15 z nasyceniem: jedyny przypadek przepełnienia to (-1) * (-1). */
int16_t q1_15_mnoz(int16_t a, int16_t b)
{
    int32_t iloczyn = ((int32_t)a * b + 16384) >> 15;
    if (iloczyn > 32767) {
        iloczyn = 32767;
    }
    return (int16_t)iloczyn;
}

/* --- 8.6: dzielenie ----------------------------------------------------------------------- */

int16_t q8_8_dziel(int16_t a, int16_t b)            /* b różne od zera */
{
    int32_t dzielna = (int32_t)a * 256;             /* wstępne przesunięcie o 8 pozycji */
    return (int16_t)(dzielna / b);
}

/* --- 8.7: trzy sposoby zaokrąglania przy przesunięciu w prawo o n pozycji ---------------- */

int32_t obetnij(int32_t x, uint8_t n)
{
    return x >> n;
}

int32_t do_najblizszej(int32_t x, uint8_t n)
{
    return (x + ((int32_t)1 << (n - 1))) >> n;
}

int32_t do_parzystej(int32_t x, uint8_t n)
{
    int32_t polowa = (int32_t)1 << (n - 1);
    int32_t odrzucone = x & (((int32_t)1 << n) - 1);    /* bity, które wypadną */
    int32_t wynik = x >> n;

    if (odrzucone > polowa || (odrzucone == polowa && (wynik & 1))) {
        wynik++;                            /* ponad połowę albo połowa i wynik nieparzysty */
    }
    return wynik;
}

/* --- 8.8: przeliczenie kodu przetwornika na miliwolty ------------------------------------- */

uint16_t adc_na_mv_zle(uint16_t kod)                /* błąd: iloczyn nie mieści się w 16 bitach */
{
    return (uint16_t)((uint16_t)(kod * 5000U) >> 10);
}

uint16_t adc_na_mv_32(uint16_t kod)                 /* poprawnie, ale w arytmetyce 32-bitowej */
{
    return (uint16_t)(((uint32_t)kod * 5000UL + 512) >> 10);
}

uint16_t adc_na_mv_16(uint16_t kod)                 /* poprawnie w arytmetyce 16-bitowej */
{
    return (uint16_t)(5 * kod - ((15 * kod + 64) >> 7));
}

/* --- testy --------------------------------------------------------------------------------- */

int main(void)
{
    int32_t a, b, x;
    double blad, max_blad;
    double suma[3] = { 0, 0, 0 };
    uint16_t kod;

    assert(Q8_8(3.25) == 832 && Q8_8(1.5) == 384 && Q8_8(-1.5) == -384 && Q8_8(0.1) == 26);
    assert(Q1_15(0.1) == 3277 && Q1_15(-1.0) == -32768);

    max_blad = 0;                                   /* mnożenie Q8.8: błąd najwyżej pół jednostki */
    for (a = -2048; a < 2048; a += 3) {
        for (b = -2048; b < 2048; b += 5) {
            double dokladnie = (a / 256.0) * (b / 256.0);
            blad = fabs(q8_8_mnoz((int16_t)a, (int16_t)b) / 256.0 - dokladnie);
            if (blad > max_blad) { max_blad = blad; }
        }
    }
    assert(max_blad <= 0.5 / 256 + 1e-12);
    printf("mnozenie Q8.8: najwiekszy blad %.6f (pol jednostki to %.6f)\n", max_blad, 0.5 / 256);

    for (a = -32768; a < 32768; a += 7) {           /* mnożenie Q1.15 */
        for (b = -32768; b < 32768; b += 11) {
            double dokladnie = (a / 32768.0) * (b / 32768.0);
            blad = fabs(q1_15_mnoz((int16_t)a, (int16_t)b) / 32768.0 - dokladnie);
            assert(blad <= 0.5 / 32768 + 1e-12 || (a == -32768 && b == -32768));
        }
    }
    assert(q1_15_mnoz(-32768, -32768) == 32767);    /* (-1) * (-1): nasycenie */

    for (a = 1; a < 4000; a += 7) {                 /* dzielenie Q8.8, liczby dodatnie */
        for (b = 64; b < 4000; b += 13) {
            double dokladnie = (a / 256.0) / (b / 256.0);
            if (dokladnie < 127.0) {
                blad = dokladnie - q8_8_dziel((int16_t)a, (int16_t)b) / 256.0;
                assert(blad >= 0 && blad < 1.0 / 256);
            }
        }
    }

    for (x = 0; x < 16000; x++) {                   /* zaokrąglanie: błąd średni przy n = 4 */
        double dokladnie = x / 16.0;
        suma[0] += obetnij(x, 4) - dokladnie;
        suma[1] += do_najblizszej(x, 4) - dokladnie;
        suma[2] += do_parzystej(x, 4) - dokladnie;
        assert(fabs(do_parzystej(x, 4) - dokladnie) <= 0.5);
    }
    printf("blad sredni przy dzieleniu przez 16:\n");
    printf("  obciecie %+.5f, do najblizszej %+.5f, do parzystej %+.5f\n",
           suma[0] / 16000, suma[1] / 16000, suma[2] / 16000);
    assert(do_parzystej(8, 4) == 0 && do_parzystej(24, 4) == 2);
    assert(do_parzystej(40, 4) == 2 && do_parzystej(56, 4) == 4);

    max_blad = 0;
    for (kod = 0; kod < 1024; kod++) {              /* miliwolty */
        double dokladnie = kod * 5000.0 / 1024.0;
        assert(fabs(adc_na_mv_32(kod) - dokladnie) <= 0.5);
        blad = fabs(adc_na_mv_16(kod) - dokladnie);
        if (blad > max_blad) { max_blad = blad; }
    }
    assert(max_blad <= 0.5);
    printf("adc_na_mv_16: najwiekszy blad %.3f mV\n", max_blad);
    for (kod = 0; adc_na_mv_zle(kod) == (uint16_t)(((uint32_t)kod * 5000UL) >> 10); kod++) { }
    printf("adc_na_mv_zle: pierwszy bledny wynik dla kodu %u: %u mV zamiast %u mV\n",
           kod, adc_na_mv_zle(kod), adc_na_mv_32(kod));

    printf("\n3,25 * 1,5 w Q8.8: %d * %d -> %d = %.4f\n", Q8_8(3.25), Q8_8(1.5),
           q8_8_mnoz(Q8_8(3.25), Q8_8(1.5)), q8_8_na_double(q8_8_mnoz(Q8_8(3.25), Q8_8(1.5))));
    printf("3,25 / 1,5 w Q8.8: %d = %.4f (dokladnie %.4f)\n", q8_8_dziel(Q8_8(3.25), Q8_8(1.5)),
           q8_8_na_double(q8_8_dziel(Q8_8(3.25), Q8_8(1.5))), 3.25 / 1.5);
    printf("0,1 w Q8.8: %d = %.6f;  w Q1.15: %d = %.6f\n",
           Q8_8(0.1), Q8_8(0.1) / 256.0, Q1_15(0.1), Q1_15(0.1) / 32768.0);
    printf("Q8.8 + Q4.12: 2,5 + 0,75 = %.4f\n",
           dodaj_q8_8_i_q4_12(Q8_8(2.5), (int16_t)(0.75 * 4096)) / 256.0);
    printf("Wszystkie testy zaliczone.\n");
    return 0;
}
