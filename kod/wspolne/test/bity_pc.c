/* Dodatek D: test wyczerpujący funkcji z bity.h. Program dla komputera PC.
   Drukuje też sumy kontrolne, które program samotest.c musi powtórzyć na każdym układzie. */
#include <assert.h>
#include <stdio.h>
#include "bity.h"
#include "sumy.h"

static uint8_t wz_jedynki(uint32_t x)
{
    uint8_t n = 0;
    while (x != 0) {
        n = (uint8_t)(n + (x & 1U));
        x >>= 1;
    }
    return n;
}

int main(void)
{
    uint32_t x, ziarno = 2024;
    uint8_t n, w, p;

    for (w = 1; w <= 32; w++) {                     /* maski wszystkich pól w słowie */
        for (p = 0; p + w <= 32; p++) {
            uint32_t m = maska_pola(w, p);
            assert(wz_jedynki(m) == w && (m >> p) & 1U && (p + w == 32 || (m >> (p + w)) == 0));
        }
    }

    for (x = 0; x < 256; x++) {
        uint8_t v = (uint8_t)x, o = odwroc8(v);
        assert(jedynki8(v) == wz_jedynki(x) && parzystosc8(v) == (wz_jedynki(x) & 1U));
        assert(odwroc8(o) == v && wz_jedynki(o) == wz_jedynki(x));
        for (n = 0; n < 8; n++) {
            assert(((o >> n) & 1U) == ((v >> (7 - n)) & 1U));
        }
        assert(zeruj_najmlodszy(v) == (v & (v - 1)));
        assert(wz_jedynki(izoluj_najmlodszy(v)) == (v != 0));
        assert((izoluj_najmlodszy(v) | zeruj_najmlodszy(v)) == v);
        for (n = 0; n < 20; n++) {
            uint8_t l = rotl8(v, n);
            assert(rotr8(l, n) == v && wz_jedynki(l) == wz_jedynki(x));
            assert(l == (uint8_t)((v << (n % 8)) | (v >> ((8 - n % 8) % 8))));
        }
        for (p = 0; p <= 5; p++) {                  /* pola 3-bitowe */
            uint8_t m = (uint8_t)(0x07U << p);
            for (n = 0; n < 8; n++) {
                uint8_t nowy = pole_zapisz8(v, m, p, n);
                assert(pole_odczytaj8(nowy, m, p) == n);
                assert((nowy & (uint8_t)~m) == (v & (uint8_t)~m));
            }
        }
    }

    for (x = 0; x < 65536; x++) {
        uint16_t v = (uint16_t)x;
        assert(czy_potega2(v) == (wz_jedynki(x) == 1));
        assert(x == 0 ? log2_16(v) == 0 : (x >> log2_16(v)) == 1);
        assert(zamien_bajty16(v) == (uint16_t)(((x & 0xFF) << 8) | (x >> 8)));
        if (x >= 1 && x <= 32768) {
            uint16_t g = w_gore_do_potegi2(v);
            assert(czy_potega2(g) && g >= v && g / 2 < v);
        }
    }

    for (n = 0; n < 250; n++) {
        ziarno = ziarno * 1103515245UL + 12345UL;
        x = ziarno;
        assert(jedynki32(x) == wz_jedynki(x));
        assert(zamien_bajty32(zamien_bajty32(x)) == x && (zamien_bajty32(x) >> 24) == (x & 0xFF));
        assert(rotr32(rotl32(x, n), n) == x && rotl32(x, 32) == x);
        assert(rotl32(x, 4) == ((x << 4) | (x >> 28)));
        assert(pole_odczytaj32(pole_zapisz32(x, 0x7UL << 17, 17, 5), 0x7UL << 17, 17) == 5);
        assert((pole_zapisz32(x, 0x7UL << 17, 17, 5) & ~(0x7UL << 17)) == (x & ~(0x7UL << 17)));
    }
    assert(jedynki32(0xFFFFFFFFUL) == 32 && zamien_bajty32(0x12345678UL) == 0x78563412UL);

    printf("Wszystkie testy zaliczone.\n");
    printf("sumy kontrolne: %04X %04X %04X %04X %04X %04X\n",
           suma_bajtow(), suma_slow(), suma_rotacji(), suma_pol(), suma_dlugich(),
           suma_modularna());
    return 0;
}
