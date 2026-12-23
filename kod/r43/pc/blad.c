/* Rozdział 43, program na PC: błąd interpolacji dla każdego kodu ADC z zakresu pracy.
   Wzorcem jest wzór z noty termistora liczony w typie double.
   Budowanie:  gcc -Wall -I.. -I../../wspolne -o blad blad.c -lm */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "tablica.h"
#include "ntc_tablica.h"

#define R25      10000.0
#define KOD_MIN  38
#define KOD_MAX  994

static double temp_z_r(double r)
{
    double x = log(r / R25);

    return 1.0 / (3.354016e-03 + 2.569850e-04 * x + 2.620131e-06 * x * x
                  + 6.383091e-08 * x * x * x) - 273.15;
}

static double r_z_temp(double t)
{
    double k = t + 273.15;

    return R25 * exp(-14.6337 + 4791.842 / k - 115334.0 / (k * k) - 3.730535e06 / (k * k * k));
}

static double temp_z_kodu(double kod)
{
    return temp_z_r(R25 * kod / (1024.0 - kod));
}

static int16_t rowna[1024], wezly_kod[64], wezly_temp[64];

static void pokaz(const char *opis, int punktow, double najwiekszy, int gdzie)
{
    printf("  %-32s %3d liczb: blad do %5.2f st. C, przy kodzie %d (%.1f st. C)\n",
           opis, punktow, najwiekszy, gdzie, temp_z_kodu(gdzie));
}

int main(void)
{
    int przes, kod, i, n, krok_t, gdzie;
    double blad, najwiekszy, t;
    char opis[64];

    printf("blad interpolacji, kody %d...%d\n", KOD_MIN, KOD_MAX);
    for (przes = 6; przes >= 3; przes--) {              /* tablice równomierne w kodzie */
        int krok = 1 << przes;

        n = 0;
        for (kod = krok; kod < 1024; kod += krok) {
            rowna[n++] = (int16_t)lround(10.0 * temp_z_kodu(kod));
        }
        najwiekszy = 0;
        gdzie = 0;
        for (kod = KOD_MIN; kod <= KOD_MAX; kod++) {
            blad = fabs(interp_rowno(rowna, (uint8_t)n, (int16_t)krok, (uint8_t)przes,
                                     (int16_t)kod) / 10.0 - temp_z_kodu(kod));
            if (blad > najwiekszy) {
                najwiekszy = blad;
                gdzie = kod;
            }
        }
        sprintf(opis, "rownomierna, co %d kodow:", krok);
        pokaz(opis, n, najwiekszy, gdzie);
    }
    for (krok_t = 20; krok_t >= 5; krok_t /= 2) {       /* tablice według temperatury */
        n = 0;
        for (t = 120.0; t >= -40.0; t -= krok_t) {
            double r = r_z_temp(t);

            wezly_kod[n] = (int16_t)lround(1024.0 * r / (R25 + r));
            wezly_temp[n] = (int16_t)lround(10.0 * t);
            n++;
        }
        najwiekszy = 0;
        gdzie = 0;
        for (kod = KOD_MIN; kod <= KOD_MAX; kod++) {
            blad = fabs(interp_punkty(wezly_kod, wezly_temp, (uint8_t)n, (int16_t)kod) / 10.0
                        - temp_z_kodu(kod));
            if (blad > najwiekszy) {
                najwiekszy = blad;
                gdzie = kod;
            }
        }
        sprintf(opis, "wedlug temperatury, co %d st. C:", krok_t);
        pokaz(opis, 2 * n, najwiekszy, gdzie);
    }

    /* Tablice z pliku ntc_tablica.h, takie, jakie trafiają do mikrokontrolera */
    najwiekszy = 0;
    gdzie = 0;
    for (kod = KOD_MIN; kod <= KOD_MAX; kod++) {
        blad = fabs(interp_punkty(ntc_wezel_kod, ntc_wezel_temp, NTC_WEZLOW, (int16_t)kod) / 10.0
                    - temp_z_kodu(kod));
        if (blad > najwiekszy) {
            najwiekszy = blad;
            gdzie = kod;
        }
    }
    pokaz("ntc_tablica.h:", 2 * NTC_WEZLOW, najwiekszy, gdzie);

    /* Sam błąd zaokrąglenia kodu do liczby całkowitej w węzłach: o ile stopni to pół kodu */
    printf("model beta (B = 3977 K) zamiast wzoru z noty: blad");
    for (i = -40; i <= 120; i += 40) {
        double r = r_z_temp(i);

        printf("  %d: %+.2f", i, 1.0 / (1.0 / 298.15 + log(r / R25) / 3977.0) - 273.15 - i);
    }
    printf("\n");

    /* skala_licz() i skaluj() wobec rachunku w double, wszystkie kody 12-bitowe */
    {
        skala_t s;
        double b1 = 0, b2 = 0, wz;

        skala_z_punktow(&s, 640, 0, 1255, 500, 4095);
        for (kod = 0; kod <= 4095; kod++) {
            wz = (kod - 640) * 500.0 / 615.0;
            b1 = fmax(b1, fabs(skaluj(kod, 640, 1255, 0, 500) - wz));
            b2 = fmax(b2, fabs(skala_licz(&s, kod) - wz));
        }
        printf("prosta przez dwa punkty, kody 0...4095: najwiekszy blad skaluj %.3f, skala_licz %.3f"
               " (w jednostkach wyniku)\n", b1, b2);
    }
    return 0;
}
