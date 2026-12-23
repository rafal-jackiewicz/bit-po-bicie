/* Rozdział 9: budowa i własności liczb zmiennoprzecinkowych pojedynczej precyzji.
   Program dla komputera PC:  gcc -Wall -o ieee ieee.c -lm && ./ieee */
#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* --- 9.1: rozkład na pola i składanie z pól ----------------------------------------------- */

uint32_t bity(float f)
{
    uint32_t u;
    memcpy(&u, &f, sizeof u);                       /* te same cztery bajty jako liczba całkowita */
    return u;
}

uint8_t  znak(float f)      { return (uint8_t)(bity(f) >> 31); }
uint8_t  wykladnik(float f) { return (uint8_t)((bity(f) >> 23) & 0xFF); }
uint32_t mantysa(float f)   { return bity(f) & 0x7FFFFFUL; }

/* Wartość liczby znormalizowanej obliczona wprost ze wzoru. */
double wartosc_z_pol(uint8_t s, uint8_t e, uint32_t m)
{
    double w = (1.0 + m / 8388608.0) * pow(2.0, e - 127);   /* 8388608 = 2^23 */
    return s ? -w : w;
}

/* --- 9.2: rozpoznawanie wartości specjalnych po bitach ------------------------------------ */

const char *rodzaj(float f)
{
    uint8_t  e = wykladnik(f);
    uint32_t m = mantysa(f);

    if (e == 0)   { return (m == 0) ? "zero" : "zdenormalizowana"; }
    if (e == 255) { return (m == 0) ? "nieskonczonosc" : "NaN"; }
    return "znormalizowana";
}

/* --- 9.4: porównanie z tolerancją ---------------------------------------------------------- */

int prawie_rowne(float a, float b, float tolerancja)
{
    float roznica = a - b;
    if (roznica < 0) {
        roznica = -roznica;
    }
    return roznica <= tolerancja;
}

/* --- testy i liczby cytowane w rozdziale ---------------------------------------------------- */

int main(void)
{
    static const float proby[] = { 6.5f, 1.0f, -2.0f, 0.1f, 0.15625f, 1000.0f, 3.3f, 16777216.0f };
    float zero = 0.0f, nan, inf, suma, x, licznik;
    unsigned i;
    long n;

    for (i = 0; i < sizeof proby / sizeof proby[0]; i++) {
        float f = proby[i];
        assert(wartosc_z_pol(znak(f), wykladnik(f), mantysa(f)) == (double)f);
        printf("%-10g %08X  znak %u  wykladnik %3u (2^%d)  mantysa %06X\n", f, (unsigned)bity(f),
               znak(f), wykladnik(f), wykladnik(f) - 127, (unsigned)mantysa(f));
    }
    assert(bity(6.5f) == 0x40D00000UL && bity(0.1f) == 0x3DCCCCCDUL);

    inf = 1.0f / zero;
    nan = zero / zero;
    assert(bity(inf) == 0x7F800000UL && bity(-inf) == 0xFF800000UL && bity(-0.0f) == 0x80000000UL);
    assert(nan != nan && !(nan < 1.0f) && !(nan > 1.0f) && -0.0f == 0.0f);
    assert(1e20f * 1e20f == inf && inf - inf != inf - inf);
    printf("\nrodzaje: 0 -> %s, 1e-40 -> %s, 1 -> %s, 1/0 -> %s, 0/0 -> %s\n",
           rodzaj(0.0f), rodzaj(1e-40f), rodzaj(1.0f), rodzaj(inf), rodzaj(nan));
    printf("najwieksza %.4g, najmniejsza znormalizowana %.4g, najmniejsza zdenormalizowana %.4g\n",
           FLT_MAX, FLT_MIN, nextafterf(0.0f, 1.0f));

    printf("\nodstep miedzy sasiednimi liczbami:\n");
    for (x = 1.0f; x < 1e9f; x *= 16.0f) {
        printf("  w poblizu %10.0f: %g\n", x, nextafterf(x, 2.0f * x) - x);
    }
    assert(FLT_EPSILON == nextafterf(1.0f, 2.0f) - 1.0f);
    assert(16777216.0f + 1.0f == 16777216.0f && 16777215.0f + 1.0f == 16777216.0f);

    suma = 0.0f;
    for (i = 0; i < 10; i++) { suma += 0.1f; }
    assert(suma != 1.0f && prawie_rowne(suma, 1.0f, 1e-6f));
    printf("\n10 * 0,1 = %.9g (bity %08X)\n", suma, (unsigned)bity(suma));

    suma = 0.0f;
    for (n = 0; n < 3600000L; n++) { suma += 0.001f; }
    printf("3 600 000 * 0,001 = %.2f zamiast 3600\n", suma);

    licznik = 16777212.0f;
    printf("licznik:");
    for (i = 0; i < 7; i++) { licznik += 1.0f; printf(" %.0f", licznik); }
    printf("\n");

    printf("1000,1 - 1000,0 = %.9g\n", 1000.1f - 1000.0f);
    printf("(1e8 + 1) - 1e8 = %g, ale (1e8 - 1e8) + 1 = %g\n",
           (1e8f + 1.0f) - 1e8f, (1e8f - 1e8f) + 1.0f);
    printf("Wszystkie testy zaliczone.\n");
    return 0;
}
