/* Dodatek D: sumy kontrolne wyników funkcji z bity.h, bufor.h i czas.h.
   Ten sam kod liczy je na komputerze PC i na każdym z czterech układów. Zgodne sumy oznaczają,
   że kompilator danej rodziny przetłumaczył bibliotekę tak samo jak kompilator na PC. */
#ifndef SUMY_H
#define SUMY_H
#include "bity.h"
#include "bufor.h"
#include "czas.h"

static uint16_t dolicz(uint16_t suma, uint16_t x)   /* suma zależna od kolejności składników */
{
    suma = (uint16_t)((suma << 1) | (suma >> 15));
    return (uint16_t)(suma + x);
}

static uint16_t suma_bajtow(void)                   /* funkcje 8-bitowe, wszystkie 256 argumentów */
{
    uint16_t s = 0, i;
    for (i = 0; i < 256; i++) {
        uint8_t x = (uint8_t)i;
        s = dolicz(s, jedynki8(x));
        s = dolicz(s, parzystosc8(x));
        s = dolicz(s, odwroc8(x));
        s = dolicz(s, izoluj_najmlodszy(x));
        s = dolicz(s, zeruj_najmlodszy(x));
    }
    return s;
}

static uint16_t suma_slow(void)                     /* funkcje 16-bitowe, co 7. argument */
{
    uint16_t s = 0, x = 1;
    uint16_t i;
    for (i = 0; i < 9000; i++) {
        s = dolicz(s, log2_16(x));
        s = dolicz(s, czy_potega2(x));
        s = dolicz(s, zamien_bajty16(x));
        if (x <= 32768U) {
            s = dolicz(s, w_gore_do_potegi2(x));
        }
        x = (uint16_t)(x + 7U);
    }
    return s;
}

static uint16_t suma_rotacji(void)
{
    uint16_t s = 0, i;
    for (i = 0; i < 256; i++) {
        uint8_t x = (uint8_t)i, n = (uint8_t)(i >> 3);
        uint32_t d = 0x12345678UL + ((uint32_t)i << 20) + i;
        s = dolicz(s, rotl8(x, n));
        s = dolicz(s, rotr8(x, n));
        s = dolicz(s, (uint16_t)rotl32(d, n));
        s = dolicz(s, (uint16_t)(rotr32(d, n) >> 16));
    }
    return s;
}

static uint16_t suma_pol(void)
{
    uint16_t s = 0, i;
    for (i = 0; i < 256; i++) {
        uint8_t x = (uint8_t)i, p = (uint8_t)(i % 6U);
        uint8_t m = (uint8_t)(0x07U << p);
        uint32_t d = 0xA5A50000UL + i;
        s = dolicz(s, pole_zapisz8(x, m, p, (uint8_t)(i >> 5)));
        s = dolicz(s, pole_odczytaj8(x, m, p));
        s = dolicz(s, (uint16_t)(pole_zapisz32(d, 0x7UL << 17, 17, i) >> 16));
        s = dolicz(s, (uint16_t)pole_odczytaj32(d, maska_pola(5, 3), 3));
        d = maska_pola((uint8_t)(1U + i % 32U), (uint8_t)(i % 3U));
        s = dolicz(s, (uint16_t)d);
        s = dolicz(s, (uint16_t)(d >> 16));
    }
    return s;
}

static uint16_t suma_dlugich(void)
{
    uint16_t s = 0, i;
    uint32_t d = 1, z;
    for (i = 0; i < 200; i++) {
        d = d * 1103515245UL + 12345UL;
        z = zamien_bajty32(d);
        s = dolicz(s, jedynki32(d));
        s = dolicz(s, (uint16_t)z);
        s = dolicz(s, (uint16_t)(z >> 16));
    }
    return s;
}

static uint16_t suma_modularna(void)                /* bufor kołowy, timer, numery (rozdział 16) */
{
    static bufor_t b;
    timer_prog_t t;
    uint16_t s = 0, i, teraz = 0xFE00U;
    uint8_t x = 0;

    bufor_init(&b);
    b.zapis = 0xF0;
    b.odczyt = 0xF0;
    timer_ustaw(&t, teraz, 37);
    for (i = 0; i < 2000; i++) {
        teraz = (uint16_t)(teraz + 1U + (i & 3U));
        if ((i % 7U) < 4U) {                        /* na zmianę serie wstawień i pobrań */
            s = dolicz(s, bufor_wstaw(&b, (uint8_t)i));
        } else if (bufor_pobierz(&b, &x)) {
            s = dolicz(s, x);
        }
        s = dolicz(s, (uint16_t)(bufor_ile(&b) + 2U * bufor_pelny(&b) + 4U * bufor_pusty(&b)));
        s = dolicz(s, timer_minal(&t, teraz));
        s = dolicz(s, uplynelo16(teraz, (uint16_t)(i * 97U)));
        s = dolicz(s, termin_minal16(teraz, (uint16_t)(i * 131U)));
        s = dolicz(s, nowszy8((uint8_t)i, (uint8_t)(i * 5U)));
        s = dolicz(s, nowszy16(teraz, (uint16_t)(i * 259U)));
    }
    return s;
}

#endif
