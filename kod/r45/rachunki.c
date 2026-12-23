/* Rozdział 45: funkcje bez math.h na przykładach. Wydruk przez UART zestawu. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "funkcje.h"

static void ze_znakiem(int32_t x)
{
    if (x < 0) {
        wyslij_znak('-');
        x = -x;
    }
    wyslij_liczbe((uint32_t)x);
}

static void odstep(void)
{
    wyslij_tekst("  ");
}

/* Liczba Q5.11 jako ułamek dziesiętny z trzema cyframi po przecinku */
static void q11(uint16_t x)
{
    uint16_t u = (uint16_t)(((uint32_t)(x & 0x7FFU) * 1000UL + 1024UL) >> 11);

    wyslij_liczbe((uint32_t)(x >> 11) + u / 1000U);
    u %= 1000U;
    wyslij_znak(',');
    wyslij_znak((char)('0' + u / 100U));
    wyslij_znak((char)('0' + u / 10U % 10U));
    wyslij_znak((char)('0' + u % 10U));
}

/* Kąt w stopniach na jednostki kąta: 65536 / 360 = 182,04; rachunek w 32 bitach z zaokrągleniem */
static uint16_t stopnie(uint16_t st)
{
    return (uint16_t)(((uint32_t)st * 65536UL + 180UL) / 360UL);
}

/* Jednostki kąta na dziesiąte części stopnia */
static uint16_t na_dziesiate_stopnia(uint16_t kat)
{
    return (uint16_t)(((uint32_t)kat * 3600UL + 32768UL) >> 16);
}

static void sinusy(void)
{
    static const uint16_t katy[] = { 0, 1, 10, 30, 45, 60, 89, 90, 135, 180, 210, 270, 359 };
    uint8_t i;

    wyslij_tekst(
        "sinus w Q15; kolumny: stopnie, kat, tablica, interpolacja, wielomian, 2 * CORDIC\r\n");
    for (i = 0; i < sizeof katy / sizeof katy[0]; i++) {
        uint16_t k = stopnie(katy[i]);
        int16_t s, c;

        odstep();
        wyslij_liczbe(katy[i]);
        odstep();
        wyslij_liczbe(k);
        odstep();
        ze_znakiem(sin_tab(k));
        odstep();
        ze_znakiem(sin_interp(k));
        odstep();
        ze_znakiem(sin_wiel(k));
        cordic_sincos(k, &s, &c);
        odstep();
        ze_znakiem((int32_t)s * 2);
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("cosinus przez przesuniecie kata: cos 0, 60, 90, 180 st. =");
    for (i = 0; i < 4U; i++) {
        static const uint16_t k[] = { 0, 60, 90, 180 };

        odstep();
        ze_znakiem(cos_interp(stopnie(k[i])));
    }
    wyslij_tekst("\r\n");
}

static void pierwiastki(void)
{
    static const uint32_t x[] = { 0, 1, 2, 15, 16, 17, 1000, 65535UL, 65536UL, 1000000UL,
                                  2000000000UL, 4294967295UL, 200000000UL };
    uint8_t i;

    wyslij_tekst("pierwiastek calkowity:");
    for (i = 0; i < 12U; i++) {
        wyslij_tekst("\r\n  ");
        wyslij_liczbe(x[i]);
        wyslij_tekst(" -> ");
        wyslij_liczbe(pierwiastek32(x[i]));
    }
    wyslij_tekst("\r\npierwiastek z 2 razy 10000: pierwiastek32(200000000) = ");
    wyslij_liczbe(pierwiastek32(x[12]));
    wyslij_tekst("\r\n");
}

static void cordic(void)
{
    static const int16_t wektory[][2] = { { 3, 4 }, { 300, 400 }, { 1000, 1000 }, { 0, 5000 },
                                          { -3000, 4000 }, { -20000, -20000 }, { 30000, -1 },
                                          { 32767, 32767 } };
    static const uint16_t kroki_dla[] = { 30 };              /* kąt przykładu krok po kroku */
    int16_t x = CORDIC_1_K_Q14, y = 0, z;
    uint8_t i;

    z = (int16_t)stopnie(kroki_dla[0]);
    wyslij_tekst("CORDIC krok po kroku dla 30 st.; kolumny: i, x, y, pozostaly kat\r\n");
    for (i = 0; i < CORDIC_N; i++) {
        int16_t dx = (int16_t)(x >> i), dy = (int16_t)(y >> i);

        if (z >= 0) {
            x = (int16_t)(x - dy);
            y = (int16_t)(y + dx);
            z = (int16_t)(z - (int16_t)CORDIC_KAT[i]);
        } else {
            x = (int16_t)(x + dy);
            y = (int16_t)(y - dx);
            z = (int16_t)(z + (int16_t)CORDIC_KAT[i]);
        }
        if (i < 6U || i == CORDIC_N - 1U) {
            odstep();
            wyslij_liczbe(i);
            odstep();
            ze_znakiem(x);
            odstep();
            ze_znakiem(y);
            odstep();
            ze_znakiem(z);
            wyslij_tekst("\r\n");
        }
    }
    wyslij_tekst("wektor na kat i dlugosc; kolumny: x, y, kat, kat w 0,1 st., dlugosc\r\n");
    for (i = 0; i < sizeof wektory / sizeof wektory[0]; i++) {
        uint16_t m, k = cordic_biegunowe(wektory[i][0], wektory[i][1], &m);

        odstep();
        ze_znakiem(wektory[i][0]);
        odstep();
        ze_znakiem(wektory[i][1]);
        odstep();
        wyslij_liczbe(k);
        odstep();
        wyslij_liczbe(na_dziesiate_stopnia(k));
        odstep();
        wyslij_liczbe(m);
        wyslij_tekst("\r\n");
    }
}

static void logarytmy(void)
{
    static const uint32_t x[] = { 1, 2, 3, 10, 100, 1000, 1024, 65535UL, 1000000UL, 4294967295UL };
    static const uint16_t y[] = { 0, 1024, 2048, 3072, 6803, 20480, 20411, 40822U, 63488U };
    static const uint32_t p[] = { 10, 1000, 2000000UL };    /* argumenty przykładów z potęgami */
    uint8_t i;

    wyslij_tekst("logarytm dwojkowy; kolumny: x, log2 w Q5.11, dziesietnie, decybele * 10\r\n");
    for (i = 0; i < sizeof x / sizeof x[0]; i++) {
        uint16_t l = log2_q11(x[i]);

        odstep();
        wyslij_liczbe(x[i]);
        odstep();
        wyslij_liczbe(l);
        odstep();
        q11(l);
        odstep();
        /* 20 * log10(x) = 6,0206 * log2(x); 60,206 / 2048 = 1927 / 65536 */
        wyslij_liczbe(((uint32_t)l * 1927UL + 32768UL) >> 16);
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("funkcja wykladnicza; kolumny: y w Q5.11, dziesietnie, 2^y\r\n");
    for (i = 0; i < sizeof y / sizeof y[0]; i++) {
        odstep();
        wyslij_liczbe(y[i]);
        odstep();
        q11(y[i]);
        odstep();
        wyslij_liczbe(exp2_q11(y[i]));
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("potega przez logarytm: 10^3 = ");
    wyslij_liczbe(exp2_q11((uint16_t)(3U * log2_q11(p[0]))));
    wyslij_tekst(", 1000^(1/3) = ");
    wyslij_liczbe(exp2_q11((uint16_t)(log2_q11(p[1]) / 3U)));
    wyslij_tekst(", 2000000^(1/2) = ");
    wyslij_liczbe(exp2_q11((uint16_t)(log2_q11(p[2]) / 2U)));
    wyslij_tekst(" (pierwiastek32: ");
    wyslij_liczbe(pierwiastek32(p[2]));
    wyslij_tekst(")\r\n");
}

int main(void)
{
    start_init();
    sinusy();
    pierwiastki();
    cordic();
    logarytmy();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
