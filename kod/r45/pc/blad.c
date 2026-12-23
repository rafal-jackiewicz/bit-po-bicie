/* Rozdział 45.9: błąd każdej funkcji względem math.h, liczony na PC dla wszystkich argumentów
   albo dla gęstej siatki.   gcc -m32 -Wall -I.. -I../../wspolne -o blad blad.c -lm && ./blad */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "funkcje.h"

#define PI 3.14159265358979323846

typedef struct {
    double maks, kwadraty;
    long n;
} blad_t;

static void dodaj(blad_t *b, double e)
{
    if (fabs(e) > b->maks) {
        b->maks = fabs(e);
    }
    b->kwadraty += e * e;
    b->n++;
}

static void wypisz(const char *nazwa, const blad_t *b, const char *jedn)
{
    printf("  %-34s %9.3f  %9.3f  %s\n", nazwa, b->maks, sqrt(b->kwadraty / b->n), jedn);
}

/* CORDIC w dowolnej szerokości słowa, tylko do tabeli: ulamek = liczba bitów ułamka x i y,
   kroki = liczba iteracji; kąt liczony dokładnie, żeby mierzyć tylko wpływ szerokości x i y */
static double cordic_ogolny(double kat_rad, int ulamek, int kroki)
{
    long long x, y;
    double z = kat_rad, k = 1.0;
    int i;

    for (i = 0; i < kroki; i++) {
        k *= sqrt(1.0 + pow(4.0, -i));
    }
    x = llround(ldexp(1.0 / k, ulamek));
    y = 0;
    for (i = 0; i < kroki; i++) {
        long long dx = x >> i, dy = y >> i;
        double a = atan(ldexp(1.0, -i));

        if (z >= 0) {
            x -= dy; y += dx; z -= a;
        } else {
            x += dy; y -= dx; z += a;
        }
    }
    return ldexp((double)y, -ulamek);
}

int main(void)
{
    blad_t b1 = {0}, b2 = {0}, b3 = {0}, b4 = {0}, b5 = {0}, b6 = {0}, b7 = {0}, b8 = {0}, b9 = {0};
    long k;
    unsigned long r;
    int x, y, ul, kr;

    /* sinusy: wszystkie 65536 kątów */
    for (k = 0; k < 65536L; k++) {
        double s = sin(2 * PI * k / 65536.0), c = cos(2 * PI * k / 65536.0);
        int16_t cs, cc;

        dodaj(&b1, sin_tab((uint16_t)k) - 32767.0 * s);
        dodaj(&b2, sin_interp((uint16_t)k) - 32767.0 * s);
        dodaj(&b3, sin_wiel((uint16_t)k) - 32767.0 * s);
        cordic_sincos((uint16_t)k, &cs, &cc);
        dodaj(&b4, 2.0 * (cs - 16384.0 * s));       /* w jednostkach Q15 */
        dodaj(&b4, 2.0 * (cc - 16384.0 * c));
        assert(cos_interp((uint16_t)k) == sin_interp((uint16_t)(k + 16384)));
    }
    printf("blad sinusa, wszystkie 65536 katow; jednostka: 1/32768\n");
    printf("  %-34s %9s  %9s\n", "funkcja", "najwiekszy", "skuteczny");
    wypisz("tablica 65 pozycji, 256 krokow", &b1, "");
    wypisz("tablica 65 pozycji z interpolacja", &b2, "");
    wypisz("wielomian 5. stopnia", &b3, "");
    wypisz("CORDIC 14 krokow, slowo 16 bitow", &b4, "");

    /* pierwiastek: granice wszystkich przedziałów i milion wartości losowych */
    for (r = 0; r < 65536UL; r++) {
        assert(pierwiastek32(r * r) == r);
        if (r > 0) {
            assert(pierwiastek32(r * r - 1) == r - 1);
        }
        assert(pierwiastek32(r * r + 2 * r) == r);
    }
    srand(1);
    for (k = 0; k < 1000000L; k++) {
        uint32_t v = ((uint32_t)rand() << 16) ^ (uint32_t)rand();

        assert(pierwiastek32(v) == (uint16_t)floor(sqrt((double)v)));
    }
    printf("pierwiastek32: zgodny na granicach 65536 przedzialow i dla miliona losowych\n");

    /* CORDIC wektorowy: siatka punktów */
    for (x = -32000; x <= 32000; x += 250) {
        for (y = -32000; y <= 32000; y += 250) {
            uint16_t m, a;
            double kat, d;

            if (x == 0 && y == 0) {
                continue;
            }
            a = cordic_biegunowe((int16_t)x, (int16_t)y, &m);
            kat = atan2(y, x) / (2 * PI) * 65536.0;
            d = a - kat;
            d -= 65536.0 * floor(d / 65536.0 + 0.5);
            dodaj(&b5, d);
            dodaj(&b6, m - sqrt((double)x * x + (double)y * y));
        }
    }
    for (x = -40; x <= 40; x++) {                   /* krótkie wektory */
        for (y = -40; y <= 40; y++) {
            uint16_t m, a;
            double d;

            if (x == 0 && y == 0) {
                continue;
            }
            a = cordic_biegunowe((int16_t)x, (int16_t)y, &m);
            d = a - atan2(y, x) / (2 * PI) * 65536.0;
            d -= 65536.0 * floor(d / 65536.0 + 0.5);
            dodaj(&b7, d);
        }
    }
    printf("CORDIC wektorowy, siatka 257 x 257 punktow\n");
    wypisz("kat [1/65536 obrotu]", &b5, "");
    wypisz("dlugosc wektora [jednostki]", &b6, "");
    wypisz("kat, wektory krotsze niz 57", &b7, "");

    /* logarytm i funkcja wykładnicza */
    for (k = 1; k < 2000000L; k += 1 + k / 1000) {
        dodaj(&b8, log2_q11((uint32_t)k) - 2048.0 * log2((double)k));
    }
    for (k = 15 * 2048L; k < 65536L; k += 7) {      /* wyniki od 32768 w górę */
        double w = pow(2.0, k / 2048.0);

        dodaj(&b9, (exp2_q11((uint16_t)k) - w) / w * 1e6);
    }
    printf("logarytm i funkcja wykladnicza\n");
    wypisz("log2_q11 [1/2048]", &b8, "");
    wypisz("exp2_q11 >= 32768, wzgledny [ppm]", &b9, "");

    /* CORDIC: wpływ liczby kroków i szerokości słowa */
    printf("CORDIC: najwiekszy blad sinusa [1/32768]; wiersze: kroki, kolumny: bity ulamka\n");
    printf("  kroki   14 bitow   18 bitow   22 bity   30 bitow\n");
    for (kr = 8; kr <= 20; kr += 2) {
        static const int ulamki[] = { 14, 18, 22, 30 };

        printf("  %5d", kr);
        for (ul = 0; ul < 4; ul++) {
            double maks = 0.0;

            for (k = -9000; k <= 9000; k++) {
                double a = k / 9000.0 * PI / 2, e;

                e = fabs(cordic_ogolny(a, ulamki[ul], kr) - sin(a)) * 32768.0;
                if (e > maks) {
                    maks = e;
                }
            }
            printf("  %9.2f", maks);
        }
        printf("\n");
    }
    return 0;
}
