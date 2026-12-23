/* Rozdział 7: algorytmy arytmetyki wielobajtowej, porównane z działaniami języka C.
   Program dla komputera PC:  gcc -Wall -o wielobajtowa wielobajtowa.c && ./wielobajtowa */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

/* --- 7.2: składanie i rozkładanie liczby niezależne od kolejności bajtów procesora ---------- */

void zapisz_le32(uint8_t *bufor, uint32_t x)        /* little-endian: najmłodszy bajt pierwszy */
{
    bufor[0] = (uint8_t)x;
    bufor[1] = (uint8_t)(x >> 8);
    bufor[2] = (uint8_t)(x >> 16);
    bufor[3] = (uint8_t)(x >> 24);
}

uint32_t odczytaj_be32(const uint8_t *bufor)        /* big-endian: najstarszy bajt pierwszy */
{
    return ((uint32_t)bufor[0] << 24) | ((uint32_t)bufor[1] << 16)
         | ((uint32_t)bufor[2] << 8) | bufor[3];
}

/* --- 7.3: dodawanie i odejmowanie liczb n-bajtowych (najmłodszy bajt pod indeksem 0) -------- */

uint8_t dodaj(uint8_t *wynik, const uint8_t *a, const uint8_t *b, uint8_t n)
{
    uint8_t i, c = 0;
    for (i = 0; i < n; i++) {
        uint16_t s = (uint16_t)(a[i] + b[i] + c);
        wynik[i] = (uint8_t)s;
        c = (uint8_t)(s >> 8);
    }
    return c;                                       /* przeniesienie z najstarszego bajtu */
}

uint8_t odejmij(uint8_t *wynik, const uint8_t *a, const uint8_t *b, uint8_t n)
{
    uint8_t i, pozyczka = 0;
    for (i = 0; i < n; i++) {
        uint16_t r = (uint16_t)(a[i] - b[i] - pozyczka);
        wynik[i] = (uint8_t)r;
        pozyczka = (uint8_t)((r >> 8) & 1);         /* wynik poniżej zera: pożyczka */
    }
    return pozyczka;
}

/* --- 7.4: mnożenie metodą "przesuń i dodaj" ------------------------------------------------- */

uint16_t mnoz8(uint8_t a, uint8_t b)
{
    uint16_t wynik = 0;
    uint16_t skladnik = a;                          /* a przesuwane w lewo: a, 2a, 4a, ... */
    while (b != 0) {
        if (b & 1) {
            wynik += skladnik;                      /* ten bit mnożnika jest jedynką: dodaj */
        }
        skladnik <<= 1;
        b >>= 1;
    }
    return wynik;
}

/* --- 7.5: mnożenie 16 x 16 -> 32 z czterech iloczynów 8 x 8 --------------------------------- */

uint32_t mnoz16(uint16_t a, uint16_t b)
{
    uint8_t a1 = (uint8_t)(a >> 8), a0 = (uint8_t)a;
    uint8_t b1 = (uint8_t)(b >> 8), b0 = (uint8_t)b;
    uint16_t p00 = (uint16_t)(a0 * b0);
    uint16_t p01 = (uint16_t)(a0 * b1);
    uint16_t p10 = (uint16_t)(a1 * b0);
    uint16_t p11 = (uint16_t)(a1 * b1);

    return (uint32_t)p00 + ((uint32_t)p01 << 8) + ((uint32_t)p10 << 8) + ((uint32_t)p11 << 16);
}

/* --- 7.6: dzielenie 16 : 16 ----------------------------------------------------------------- */

/* Algorytm odtwarzający. Zwraca iloraz, resztę zapisuje pod wskaźnikiem. Dzielnik różny od zera. */
uint16_t dziel_odtwarzajaco(uint16_t dzielna, uint16_t dzielnik, uint16_t *reszta)
{
    uint32_t r = 0;                                 /* reszta częściowa */
    uint16_t iloraz = 0;
    uint8_t i;

    for (i = 0; i < 16; i++) {
        r = (r << 1) | (dzielna >> 15);             /* dopisz do reszty kolejny bit dzielnej */
        dzielna <<= 1;
        iloraz <<= 1;
        if (r >= dzielnik) {                        /* mieści się: odejmij, bit ilorazu = 1 */
            r -= dzielnik;
            iloraz |= 1;
        }
    }
    *reszta = (uint16_t)r;
    return iloraz;
}

/* Algorytm nieodtwarzający. Reszta częściowa może być ujemna; zamiast ją naprawiać,
   w następnym kroku dodajemy dzielnik zamiast odejmować. */
uint16_t dziel_nieodtwarzajaco(uint16_t dzielna, uint16_t dzielnik, uint16_t *reszta)
{
    int32_t r = 0;
    uint16_t iloraz = 0;
    uint8_t i;

    for (i = 0; i < 16; i++) {
        int32_t bit = dzielna >> 15;
        dzielna <<= 1;
        if (r >= 0) {
            r = 2 * r + bit - dzielnik;
        } else {
            r = 2 * r + bit + dzielnik;
        }
        iloraz <<= 1;
        if (r >= 0) {
            iloraz |= 1;
        }
    }
    if (r < 0) {
        r += dzielnik;                              /* jedna poprawka na samym końcu */
    }
    *reszta = (uint16_t)r;
    return iloraz;
}

/* --- 7.7: dzielenie przez stałą ------------------------------------------------------------- */

uint8_t dziel10_u8(uint8_t x)
{
    return (uint8_t)(((uint16_t)x * 205) >> 11);            /* 205 / 2048 = 0,10009... */
}

uint16_t dziel10_u16(uint16_t x)
{
    return (uint16_t)(((uint32_t)x * 52429UL) >> 19);       /* 52429 / 524288 = 0,1000003... */
}

/* --- 7.8: porównanie liczb n-bajtowych bez znaku -------------------------------------------- */

int porownaj(const uint8_t *a, const uint8_t *b, uint8_t n)  /* -1: a < b,  0: równe,  1: a > b */
{
    uint8_t i = n;
    while (i-- > 0) {                               /* od najstarszego bajtu */
        if (a[i] != b[i]) {
            return (a[i] < b[i]) ? -1 : 1;          /* pierwsza różnica rozstrzyga */
        }
    }
    return 0;
}

/* --- testy ---------------------------------------------------------------------------------- */

static uint32_t los = 12345;
static uint32_t losuj(void)
{
    los = los * 1664525UL + 1013904223UL;
    return los ^ (los >> 15);
}

static uint32_t z_bajtow(const uint8_t *p)
{
    return p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int main(void)
{
    uint32_t n, x, y;
    uint8_t a[4], b[4], w[4], c;
    uint16_t r;

    for (n = 0; n < 2000000; n++) {
        x = losuj(); y = losuj();
        if (n % 4 == 0) { y = x; }
        if (n % 4 == 1) { y = (x & 0xFFFFFF00UL) | (y & 0xFF); }
        zapisz_le32(a, x); zapisz_le32(b, y);

        c = dodaj(w, a, b, 4);
        assert(z_bajtow(w) == (uint32_t)(x + y) && c == (((uint64_t)x + y) >> 32));
        c = odejmij(w, a, b, 4);
        assert(z_bajtow(w) == (uint32_t)(x - y) && c == (x < y));
        assert(porownaj(a, b, 4) == (x < y ? -1 : (x > y ? 1 : 0)));
        assert(mnoz16((uint16_t)x, (uint16_t)y) == (uint32_t)(uint16_t)x * (uint16_t)y);

        if ((uint16_t)y != 0) {
            uint16_t d = (n % 3 == 0) ? (uint16_t)(y & 0xFF) | 1 : (uint16_t)y;
            uint16_t x16 = (uint16_t)x;
            assert(dziel_odtwarzajaco(x16, d, &r) == x16 / d && r == x16 % d);
            assert(dziel_nieodtwarzajaco(x16, d, &r) == x16 / d && r == x16 % d);
        }
    }
    for (x = 0; x < 256; x++) {
        for (y = 0; y < 256; y++) {
            assert(mnoz8((uint8_t)x, (uint8_t)y) == x * y);
        }
        assert(dziel10_u8((uint8_t)x) == x / 10);
    }
    for (x = 0; x < 65536; x++) {
        assert(dziel10_u16((uint16_t)x) == x / 10);
    }
    printf("Wszystkie algorytmy zgodne z dzialaniami jezyka C.\n\n");

    for (x = 0; ((x * 205) >> 11) == x / 10; x++) { }
    printf("(x * 205) >> 11 jest rowne x / 10 dla x od 0 do %u\n", (unsigned)(x - 1));

    zapisz_le32(a, 0x12345678UL);
    printf("0x12345678 w kolejnosci little-endian: %02X %02X %02X %02X\n", a[0], a[1], a[2], a[3]);
    printf("te same bajty odczytane jako big-endian: 0x%08lX\n", (unsigned long)odczytaj_be32(a));
    printf("13 * 11 = %u, 1234 * 5678 = %lu\n", mnoz8(13, 11), (unsigned long)mnoz16(1234, 5678));
    printf("181 / 6 = %u reszta ", dziel_odtwarzajaco(181, 6, &r)); printf("%u\n", r);
    return 0;
}
