/* Rozdział 4: flagi i nasycenie policzone w języku C.
   Program dla komputera PC:  gcc -Wall -o arytmetyka arytmetyka.c && ./arytmetyka
   Każdą funkcję sprawdzamy dla wszystkich 65 536 par argumentów. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

/* --- 4.8: cztery flagi po dodaniu dwóch bajtów ------------------------------ */

typedef struct {
    uint8_t wynik;
    uint8_t c, v, z, n;
} dodawanie_t;

dodawanie_t dodaj8(uint8_t a, uint8_t b)
{
    dodawanie_t d;
    uint16_t suma = (uint16_t)(a + b);          /* suma na 9 bitach */

    d.wynik = (uint8_t)suma;
    d.c = (suma > 0xFF);                        /* przeniesienie z bitu 7 */
    d.v = ((a ^ d.wynik) & (b ^ d.wynik) & 0x80) != 0;  /* oba składniki mają inny znak niż wynik */
    d.z = (d.wynik == 0);
    d.n = (d.wynik & 0x80) != 0;
    return d;
}

/* --- 4.11: dodawanie i odejmowanie z nasyceniem ----------------------------- */

uint8_t dodaj_nasyc_u8(uint8_t a, uint8_t b)
{
    uint8_t suma = (uint8_t)(a + b);
    return (suma < a) ? 255 : suma;             /* suma mniejsza od składnika: było przeniesienie */
}

uint8_t odejmij_nasyc_u8(uint8_t a, uint8_t b)
{
    return (a > b) ? (uint8_t)(a - b) : 0;
}

int8_t dodaj_nasyc_s8(int8_t a, int8_t b)
{
    int16_t suma = (int16_t)(a + b);            /* w 16 bitach suma zawsze się mieści */
    if (suma > 127) {
        return 127;
    }
    if (suma < -128) {
        return -128;
    }
    return (int8_t)suma;
}

/* --- 4.7: rozszerzenie znaku wykonane ręcznie -------------------------------- */

uint16_t rozszerz_znak(uint8_t x)
{
    return (x & 0x80) ? (uint16_t)(0xFF00 | x) : x;
}

/* ------------------------------------------------------------------------------ */

static void pokaz(uint8_t a, uint8_t b)
{
    dodawanie_t d = dodaj8(a, b);
    printf("0x%02X + 0x%02X = 0x%02X   C=%d V=%d Z=%d N=%d   bez znaku: %3d + %3d = %3d   ze znakiem: %4d + %4d = %4d\n",
           a, b, d.wynik, d.c, d.v, d.z, d.n, a, b, d.wynik, (int8_t)a, (int8_t)b, (int8_t)d.wynik);
}

int main(void)
{
    int a, b;

    for (a = 0; a < 256; a++) {
        for (b = 0; b < 256; b++) {
            dodawanie_t d = dodaj8((uint8_t)a, (uint8_t)b);
            int bez = a + b;                            /* prawdziwa suma bez znaku */
            int ze = (int8_t)a + (int8_t)b;             /* prawdziwa suma ze znakiem */

            assert(d.c == (bez > 255));                 /* C: wynik bez znaku się nie mieści */
            assert(d.v == (ze > 127 || ze < -128));     /* V: wynik ze znakiem się nie mieści */
            assert(d.wynik == (uint8_t)(bez % 256));    /* wynik to suma modulo 256 */
            assert((int8_t)d.wynik == ze || d.v);       /* bez przepełnienia wynik ze znakiem jest poprawny */

            assert(dodaj_nasyc_u8((uint8_t)a, (uint8_t)b) == (bez > 255 ? 255 : bez));
            assert(odejmij_nasyc_u8((uint8_t)a, (uint8_t)b) == (a - b < 0 ? 0 : a - b));
            assert(dodaj_nasyc_s8((int8_t)a, (int8_t)b) == (ze > 127 ? 127 : ze < -128 ? -128 : ze));
        }
        assert((uint8_t)(~a + 1) == (uint8_t)(256 - a));            /* negacja: zaneguj i dodaj 1 */
        assert((int16_t)rozszerz_znak((uint8_t)a) == (int8_t)a);    /* rozszerzenie zachowuje wartość */
    }
    printf("Sprawdzono wszystkie 65 536 par.\n\n");

    pokaz(0x30, 0x40);
    pokaz(0x70, 0x70);
    pokaz(0xFF, 0x01);
    pokaz(0x80, 0x80);

    printf("\n200 + 100 z nasyceniem: %d, zwykle: %d\n", dodaj_nasyc_u8(200, 100), (uint8_t)(200 + 100));
    printf("100 + 100 ze znakiem z nasyceniem: %d, zwykle: %d\n", dodaj_nasyc_s8(100, 100), (int8_t)(100 + 100));
    return 0;
}
