/* Rozdział 14: testy wyczerpujące idiomów z pliku idiomy.h.
   Program dla komputera PC:  gcc -Wall -Wextra -I.. -o idiomy idiomy.c && ./idiomy */
#include <assert.h>
#include <stdio.h>
#include "idiomy.h"

/* Wersje wzorcowe: napisane najprościej, jak się da, bez żadnych sztuczek. */
static uint8_t wz_jedynki(uint32_t x)
{
    uint8_t n = 0;
    while (x != 0) {
        n = (uint8_t)(n + (x & 1U));
        x >>= 1;
    }
    return n;
}

static uint8_t wz_najmlodszy(uint8_t x)             /* numer najmłodszej jedynki, 8 dla zera */
{
    uint8_t i;
    for (i = 0; i < 8; i++) {
        if (x & (1U << i)) {
            return i;
        }
    }
    return 8;
}

static uint8_t wz_najstarszy(uint16_t x)            /* numer najstarszej jedynki, 0 dla zera */
{
    uint8_t i, n = 0;
    for (i = 0; i < 16; i++) {
        if (x & (1U << i)) {
            n = i;
        }
    }
    return n;
}

static uint8_t wz_odwroc(uint8_t x)
{
    uint8_t i, w = 0;
    for (i = 0; i < 8; i++) {
        if (x & (1U << i)) {
            w |= (uint8_t)(0x80U >> i);
        }
    }
    return w;
}

int main(void)
{
    uint32_t x, y;
    uint8_t n, a, b;
    uint32_t ziarno = 12345;

    for (x = 0; x < 256; x++) {                     /* wszystkie bajty */
        uint8_t v = (uint8_t)x, p = wz_najmlodszy(v);
        assert(jedynki_petla(v) == wz_jedynki(x) && jedynki_kernighan(v) == wz_jedynki(x));
        assert(jedynki_tablica(v) == wz_jedynki(x) && jedynki_rownolegle(v) == wz_jedynki(x));
        assert(odwroc_petla(v) == wz_odwroc(v) && odwroc_rownolegle(v) == wz_odwroc(v));
        assert(odwroc_tablica(v) == wz_odwroc(v));
        if (v != 0) {
            assert(izoluj_najmlodszy(v) == (1U << p));
            assert(zeruj_najmlodszy(v) == (v & ~(1U << p)));
            assert(maska_ponizej(v) == (1U << p) - 1U);
        } else {
            assert(izoluj_najmlodszy(v) == 0 && zeruj_najmlodszy(v) == 0);
            assert(maska_ponizej(v) == 0xFF);
        }
        for (n = 0; n < 24; n++) {                  /* rotacje, także o więcej niż 8 */
            uint8_t wz = v, i;
            for (i = 0; i < n; i++) { wz = (uint8_t)((wz << 1) | (wz >> 7)); }
            assert(rotl8(v, n) == wz);
        }
    }

    for (x = 0; x < 65536; x++) {                   /* wszystkie liczby 16-bitowe */
        uint16_t v = (uint16_t)x;
        int16_t s = (int16_t)v;
        assert(czy_potega2(v) == (wz_jedynki(x) == 1));
        assert(log2_petla(v) == wz_najstarszy(v) && log2_polowienie(v) == wz_najstarszy(v));
        assert(zamien_bajty16(zamien_bajty16(v)) == v);
        assert(modul_bez_skoku(s) == (uint16_t)(s < 0 ? -(int32_t)s : s));
        if (v >= 1 && v <= 32768U) {
            uint16_t g = w_gore_do_potegi2(v);
            assert(czy_potega2(g) && g >= v && (g / 2 < v));
        }
    }
    assert(zamien_bajty16(0x1234) == 0x3412 && zamien_bajty32(0x12345678UL) == 0x78563412UL);
    assert(modul_bez_skoku(-32768) == 32768U);      /* poprawnie także dla najmniejszej liczby */

    for (n = 0; n < 200; n++) {                     /* próbki liczb 32-bitowych */
        ziarno = ziarno * 1103515245UL + 12345UL;
        x = ziarno;
        ziarno = ziarno * 1103515245UL + 12345UL;
        y = ziarno;
        if (n < 8) { x &= 0xFF00FFFFUL >> (n * 3); }
        assert(jedynki32(x) == wz_jedynki(x));
        assert(zamien_bajty32(zamien_bajty32(x)) == x);
        assert(rotl32(x, 0) == x && rotl32(rotl32(x, 13), 19) == x);
        assert(ma_bajt_zerowy(x) == (!(x & 0xFFUL) || !(x & 0xFF00UL)
                                     || !(x & 0xFF0000UL) || !(x & 0xFF000000UL)));
        {
            uint32_t s = dodaj_bajtami(x, y);
            uint8_t k;
            for (k = 0; k < 4; k++) {
                uint8_t bx = (uint8_t)(x >> (8 * k)), by = (uint8_t)(y >> (8 * k));
                assert((uint8_t)(s >> (8 * k)) == (uint8_t)(bx + by));
            }
        }
        assert(wybierz((uint16_t)x, (uint16_t)y, 1) == (uint16_t)x);
        assert(wybierz((uint16_t)x, (uint16_t)y, 0) == (uint16_t)y);
        {
            uint16_t p = (uint16_t)x, q = (uint16_t)y;
            assert(minimum_bez_skoku(p, q) == (p < q ? p : q));
        }
    }
    assert(jedynki32(0) == 0 && jedynki32(0xFFFFFFFFUL) == 32);
    assert(ma_bajt_zerowy(0x12003456UL) && !ma_bajt_zerowy(0x01010101UL));
    assert(!ma_bajt_zerowy(0xFFFFFFFFUL));
    assert(dodaj_bajtami(0x01FF80F0UL, 0x01018020UL) == 0x02000010UL);

    a = 0x12; b = 0x34;
    zamien_xor(&a, &b);
    assert(a == 0x34 && b == 0x12);
    zamien_xor(&a, &a);                             /* ta sama zmienna: wynik to zero */
    assert(a == 0);

    printf("Wszystkie testy zaliczone.\n");
    return 0;
}
