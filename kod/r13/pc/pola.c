/* Rozdział 13: pola bitowe w rejestrze.
   Program dla komputera PC:  gcc -Wall -Wextra -o pola pola.c && ./pola */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* --- 13.2: maska pola o szerokości w na pozycji p ------------------------------------------ */

/* Wersja z podręcznika: poprawna dla w od 1 do 31. */
#define MASKA(w, p)     (((1UL << (w)) - 1UL) << (p))

/* Wersja bezpieczna dla w od 1 do 32: zamiast przesuwać jedynkę w lewo,
   przesuwa same jedynki w prawo. */
static inline uint32_t maska(uint8_t w, uint8_t p)
{
    return (0xFFFFFFFFUL >> (32U - w)) << p;
}

/* --- 13.3 i 13.4: odczyt i zapis pola -------------------------------------------------------- */

static inline uint32_t pole_odczytaj(uint32_t r, uint32_t m, uint8_t p)
{
    return (r & m) >> p;
}

static inline uint32_t pole_zapisz(uint32_t r, uint32_t m, uint8_t p, uint32_t v)
{
    return (r & ~m) | ((v << p) & m);
}

/* --- 13.5: rejestr z rozdziału: TRYB (7..6), PRESKALER (5..3), KANAL (2..0) ------------------- */

#define KANAL_Pos       0U
#define KANAL_Msk       (0x07U << KANAL_Pos)
#define PRESKALER_Pos   3U
#define PRESKALER_Msk   (0x07U << PRESKALER_Pos)
#define TRYB_Pos        6U
#define TRYB_Msk        (0x03U << TRYB_Pos)

static inline uint8_t zloz(uint8_t tryb, uint8_t preskaler, uint8_t kanal)
{
    return (uint8_t)(((tryb << TRYB_Pos) & TRYB_Msk)
                   | ((preskaler << PRESKALER_Pos) & PRESKALER_Msk)
                   | ((kanal << KANAL_Pos) & KANAL_Msk));
}

/* --- 13.6: to samo makro bez nawiasów i z nawiasami ------------------------------------------ */

static unsigned long bez_nawiasow(void) { return 2 * (1UL << 3) - 1UL; }    /* 2 * MASKA_ZLA(3) */
static unsigned long z_nawiasami(void)  { return 2 * ((1UL << 3) - 1UL); }  /* 2 * MASKA(3, 0) */

/* --- 13.8 i 13.9: struktura z polami bitowymi ------------------------------------------------ */

struct konfiguracja {
    uint8_t kanal     : 3;
    uint8_t preskaler : 3;
    uint8_t tryb      : 2;
};

union rejestr_pol {
    uint8_t bajt;
    struct konfiguracja pola;
};

/* --- testy ------------------------------------------------------------------------------------ */

int main(void)
{
    unsigned w, p, v, r;
    struct konfiguracja k = {5, 6, 2};
    union rejestr_pol u;
    uint8_t bajt;

    assert(MASKA(3, 4) == 0x70UL && MASKA(1, 0) == 1UL && MASKA(8, 8) == 0xFF00UL);
    assert(MASKA(31, 0) == 0x7FFFFFFFUL);
    for (w = 1; w <= 31; w++) {
        for (p = 0; p + w <= 32; p++) {
            assert(maska((uint8_t)w, (uint8_t)p) == (uint32_t)MASKA(w, p));
        }
    }
    assert(maska(32, 0) == 0xFFFFFFFFUL);           /* tu wersja z podręcznika zawodzi */

    /* odczyt i zapis: wszystkie pola 3-bitowe w bajcie, wszystkie wartości */
    for (r = 0; r < 256; r++) {
        for (p = 0; p <= 5; p++) {
            uint32_t m = MASKA(3, p);
            for (v = 0; v < 8; v++) {
                uint32_t n = pole_zapisz(r, m, (uint8_t)p, v);
                assert(pole_odczytaj(n, m, (uint8_t)p) == v);       /* odczyt zwraca zapis */
                assert((n & ~m) == (r & ~m));                       /* pozostałe bity bez zmiany */
            }
            assert(pole_zapisz(r, m, (uint8_t)p, 10) == pole_zapisz(r, m, (uint8_t)p, 2));
        }
    }

    assert(zloz(2, 6, 5) == 0xB5 && zloz(3, 4, 2) == 0xE2 && zloz(0, 0, 0) == 0x00);
    assert(pole_odczytaj(0xB5, PRESKALER_Msk, PRESKALER_Pos) == 6);
    assert(pole_zapisz(0xB5, PRESKALER_Msk, PRESKALER_Pos, 1) == 0x8D);
    assert((0x8AU | (6U << PRESKALER_Pos)) == 0xBAU);       /* samo OR: 1 | 6 = 7 zamiast 6 */

    /* makra: brak nawiasów zmienia wynik z 14 na 15 */
    assert(2 * MASKA(3, 0) == 14 && z_nawiasami() == 14 && bez_nawiasow() == 15);

    /* struktura z polami: ten sam bajt trzema drogami */
    u.pola = k;
    memcpy(&bajt, &k, 1);
    assert(sizeof(struct konfiguracja) == 1);
    assert(u.bajt == bajt);
    printf("Wszystkie testy zaliczone.\n\n");
    printf("Struktura {kanal 5, preskaler 6, tryb 2} jako bajt: 0x%02X\n", bajt);
    printf("(0xB5: pierwsze pole na najmlodszych bitach; 0x76 lub inna: odwrotnie)\n");
    return 0;
}
