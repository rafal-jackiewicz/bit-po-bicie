/* Rozdział 10: kody BCD, Graya, ASCII, parzystość, 1 z n i siedmiosegmentowy.
   Program dla komputera PC:  gcc -Wall -o kody kody.c && ./kody */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

/* --- 10.1: kod BCD ---------------------------------------------------------------------- */

uint8_t bin_na_bcd(uint8_t x)                       /* x od 0 do 99 */
{
    return (uint8_t)(((x / 10) << 4) | (x % 10));
}

uint8_t bcd_na_bin(uint8_t bcd)
{
    return (uint8_t)((bcd >> 4) * 10 + (bcd & 0x0F));
}

/* Dodawanie dwóch liczb BCD upakowanych z korekcją dziesiętną.
   Zwraca sumę, a przeniesienie zapisuje pod wskaźnikiem. */
uint8_t dodaj_bcd(uint8_t a, uint8_t b, uint8_t *przeniesienie)
{
    uint16_t suma = (uint16_t)(a + b);              /* zwykłe dodawanie dwójkowe */

    if ((suma & 0x0F) > 9 || ((a & 0x0F) + (b & 0x0F)) > 15) {
        suma += 0x06;                               /* młodsza cyfra wyszła poza 9: dodaj 6 */
    }
    if (suma > 0x99) {
        suma += 0x60;                               /* starsza cyfra wyszła poza 9 */
    }
    *przeniesienie = (uint8_t)(suma >> 8);
    return (uint8_t)suma;
}

/* --- 10.2: konwersja BIN -> BCD ---------------------------------------------------------- */

/* Metoda dzielenia: kolejne reszty z dzielenia przez 10 to cyfry od najmłodszej. */
uint32_t bin_na_bcd_dzielenie(uint16_t x)
{
    uint32_t bcd = 0;
    uint8_t pozycja;

    for (pozycja = 0; pozycja < 20; pozycja += 4) {
        bcd |= (uint32_t)(x % 10) << pozycja;
        x /= 10;
    }
    return bcd;
}

/* Algorytm double dabble: same przesunięcia i dodawanie trójki, bez dzielenia. */
uint32_t bin_na_bcd_dabble(uint16_t x)
{
    uint32_t bcd = 0;
    uint8_t i, pozycja;

    for (i = 0; i < 16; i++) {
        for (pozycja = 0; pozycja < 20; pozycja += 4) {
            if (((bcd >> pozycja) & 0x0F) >= 5) {
                bcd += (uint32_t)3 << pozycja;      /* cyfra co najmniej 5: dodaj 3 */
            }
        }
        bcd = (bcd << 1) | (x >> 15);               /* podwój i dopisz kolejny bit liczby */
        x <<= 1;
    }
    return bcd;
}

/* --- 10.3 i 10.4: kod Graya ----------------------------------------------------------------- */

uint8_t bin_na_gray(uint8_t x)
{
    return (uint8_t)(x ^ (x >> 1));
}

uint8_t gray_na_bin(uint8_t g)
{
    g ^= g >> 1;
    g ^= g >> 2;
    g ^= g >> 4;
    return g;
}

/* --- 10.5: kod ASCII ------------------------------------------------------------------------- */

char    cyfra_na_znak(uint8_t c)  { return (char)('0' + c); }       /* to samo co 0x30 | c */
uint8_t znak_na_cyfre(char z)     { return (uint8_t)(z & 0x0F); }
char    na_wielka(char z)         { return (char)(z & ~0x20); }     /* tylko dla liter */
char    na_mala(char z)           { return (char)(z | 0x20); }

int8_t znak_hex_na_liczbe(char z)                   /* -1, gdy znak nie jest cyfrą szesnastkową */
{
    if (z >= '0' && z <= '9') { return (int8_t)(z - '0'); }
    z = na_wielka(z);
    if (z >= 'A' && z <= 'F') { return (int8_t)(z - 'A' + 10); }
    return -1;
}

/* --- 10.6: parzystość ------------------------------------------------------------------------- */

uint8_t parzystosc_petla(uint8_t x)                 /* 1, gdy liczba jedynek jest nieparzysta */
{
    uint8_t p = 0;
    while (x != 0) {
        p ^= (x & 1);
        x >>= 1;
    }
    return p;
}

uint8_t parzystosc_skladanie(uint8_t x)
{
    x ^= x >> 4;                                    /* złóż bajt na pół: 8 bitów -> 4 */
    x ^= x >> 2;                                    /* 4 -> 2 */
    x ^= x >> 1;                                    /* 2 -> 1 */
    return x & 1;
}

/* --- 10.7: kod 1 z n i kod siedmiosegmentowy --------------------------------------------------- */

int jeden_z_n(uint16_t x)                           /* czy ustawiony jest dokładnie jeden bit */
{
    return x != 0 && (x & (x - 1)) == 0;
}

const uint8_t segmenty[16] = {                      /* bit 0 = segment a, bit 6 = segment g */
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07,
    0x7F, 0x6F, 0x77, 0x7C, 0x39, 0x5E, 0x79, 0x71
};

/* --- testy ------------------------------------------------------------------------------------ */

static uint8_t ile_jedynek(uint16_t x)
{
    uint8_t n = 0;
    while (x != 0) {
        n += x & 1;
        x >>= 1;
    }
    return n;
}

int main(void)
{
    unsigned a, b, x;
    uint8_t c;

    for (x = 0; x < 100; x++) {
        assert(bcd_na_bin(bin_na_bcd((uint8_t)x)) == x);
    }
    for (a = 0; a < 100; a++) {                     /* dodawanie BCD: wszystkie pary */
        for (b = 0; b < 100; b++) {
            uint8_t s = dodaj_bcd(bin_na_bcd((uint8_t)a), bin_na_bcd((uint8_t)b), &c);
            assert(bcd_na_bin(s) + 100U * c == a + b);
        }
    }
    for (x = 0; x < 65536; x++) {
        assert(bin_na_bcd_dabble((uint16_t)x) == bin_na_bcd_dzielenie((uint16_t)x));
    }
    for (x = 0; x < 256; x++) {
        uint8_t g = bin_na_gray((uint8_t)x);
        uint8_t nastepny = bin_na_gray((uint8_t)(x + 1));
        assert(gray_na_bin(g) == x);
        assert(ile_jedynek(g ^ nastepny) == 1);     /* sąsiednie kody różnią się jednym bitem */
        assert(parzystosc_petla((uint8_t)x) == ile_jedynek((uint16_t)x) % 2);
        assert(parzystosc_skladanie((uint8_t)x) == parzystosc_petla((uint8_t)x));
    }
    for (x = 0; x < 10; x++) {
        char znak = "0123456789"[x];
        assert(cyfra_na_znak((uint8_t)x) == znak && znak_na_cyfre(znak) == x);
        assert((0x30 | x) == (unsigned)znak);
    }
    assert(na_wielka('a') == 'A' && na_wielka('Z') == 'Z' && na_mala('Q') == 'q');
    assert(('a' ^ 'A') == 0x20);
    assert(znak_hex_na_liczbe('7') == 7 && znak_hex_na_liczbe('c') == 12);
    assert(znak_hex_na_liczbe('F') == 15);
    assert(znak_hex_na_liczbe('g') == -1);
    for (x = 0; x < 16; x++) {
        assert(jeden_z_n((uint16_t)(1U << x)));
    }
    assert(!jeden_z_n(0) && !jeden_z_n(0x0101) && !jeden_z_n(3));
    assert(ile_jedynek(segmenty[8]) == 7 && ile_jedynek(segmenty[1]) == 2);
    assert(segmenty[0] == (segmenty[8] & ~0x40));       /* zero to ósemka bez segmentu g */
    printf("Wszystkie testy zaliczone.\n\n");

    printf("59: dwojkowo 0x%02X, BCD 0x%02X\n", 59, bin_na_bcd(59));
    x = dodaj_bcd(0x38, 0x45, &c);
    printf("BCD 38 + 45: dwojkowo 0x%02X, po korekcji 0x%02X\n", 0x38 + 0x45, x);
    x = dodaj_bcd(0x58, 0x67, &c);
    printf("BCD 58 + 67: po korekcji 0x%02X, przeniesienie %u\n", x, c);
    printf("243 -> BCD 0x%05lX,  65535 -> BCD 0x%05lX\n",
           (unsigned long)bin_na_bcd_dabble(243), (unsigned long)bin_na_bcd_dabble(65535));
    printf("kod Graya liczb 0..15:");
    for (x = 0; x < 16; x++) { printf(" %X", bin_na_gray((uint8_t)x)); }
    printf("\nparzystosc 0xB5: %u\n", parzystosc_skladanie(0xB5));
    return 0;
}
