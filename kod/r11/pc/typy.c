/* Rozdział 11: typy całkowite i ich arytmetyka.
   Program dla komputera PC:  gcc -Wall -Wextra -o typy typy.c && ./typy */
#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>

/* --- 11.2: założenia o typach sprawdzane podczas kompilacji ----------------------------- */

_Static_assert(CHAR_BIT == 8, "bajt musi miec 8 bitow");
_Static_assert(sizeof(uint16_t) == 2 && sizeof(uint32_t) == 4, "typy o stalej szerokosci");
_Static_assert(sizeof(int) >= 2, "standard gwarantuje co najmniej 16 bitow");

/* --- 11.7: przepełnienie ------------------------------------------------------------------ */

/* Dodawanie bez znaku: przepełnienie wykrywamy PO działaniu, bo wynik jest zdefiniowany. */
int dodaj_u16(uint16_t a, uint16_t b, uint16_t *wynik)
{
    *wynik = (uint16_t)(a + b);
    return *wynik < a;                              /* suma mniejsza od składnika: zawinęło */
}

/* Dodawanie ze znakiem: przepełnienie wykrywamy PRZED działaniem, bo po nim jest za późno. */
int dodaj_i16(int16_t a, int16_t b, int16_t *wynik)
{
    if ((b > 0 && a > INT16_MAX - b) || (b < 0 && a < INT16_MIN - b)) {
        return 1;                                   /* wynik nie zmieściłby się */
    }
    *wynik = (int16_t)(a + b);
    return 0;
}

/* Wartość bezwzględna, która nie zawodzi dla najmniejszej liczby: wynik bez znaku. */
uint16_t modul(int16_t x)
{
    return (x < 0) ? (uint16_t)(0U - (uint16_t)x) : (uint16_t)x;
}

/* --- 11.9: dzielenie i reszta dla liczb ujemnych ------------------------------------------ */

/* Reszta zawsze nieujemna (dla b > 0): wygodna do indeksów i kątów. */
int16_t reszta_dodatnia(int16_t a, int16_t b)
{
    int16_t r = (int16_t)(a % b);
    return (r < 0) ? (int16_t)(r + b) : r;
}

/* Dzielenie z zaokrągleniem w dół (dla b > 0), zgodne z przesunięciem arytmetycznym. */
int16_t dziel_w_dol(int16_t a, int16_t b)
{
    int16_t q = (int16_t)(a / b);
    return (a % b < 0) ? (int16_t)(q - 1) : q;
}

/* --- testy ---------------------------------------------------------------------------------- */

int main(void)
{
    long a, b;
    uint16_t u;
    int16_t s;
    uint8_t maska = 0x0F, a8 = 200, b8 = 100, s8;
    uint16_t a16 = 40000U, b16 = 40000U;
    int w_int;

    /* 11.4: promocje */
    assert(sizeof(a8 + b8) == sizeof(int));         /* suma dwóch uint8_t ma typ int */
    assert(a8 + b8 == 300);
    s8 = (uint8_t)(a8 + b8);
    assert(s8 == 44);                               /* 300 mod 256 */
    w_int = ~maska;                                 /* negacja działa na typie int */
    s8 = (uint8_t)~maska;
    assert(w_int == -16 && s8 == 0xF0);
    assert((uint8_t)(a8 - b8 - b8 - b8) == 156);    /* -100 mod 256 */

    /* 11.5 i 11.3: zapis przenośny daje to samo przy każdym rozmiarze int */
    assert((uint32_t)a16 + b16 == 80000UL);
    assert((uint32_t)a16 * b16 == 1600000000UL);
    assert((uint16_t)(a16 + b16) == 14464U);        /* tyle wychodzi przy int 16-bitowym */
    assert((uint16_t)((uint32_t)a16 * b16) == 4096U);
    u = (uint16_t)~a16;
    assert(u == 25535U && (uint16_t)(a16 << 4) == 50176U);

    /* 11.6: rzutowanie */
    assert((uint8_t)0x1234 == 0x34);                /* obcięcie: zostają młodsze bity */
    assert((uint8_t)300 == 44);
    assert((int8_t)200 == -56);                     /* zależne od implementacji */
    assert((uint16_t)(int8_t)-1 == 0xFFFF);         /* rozszerzenie znaku */
    assert((uint16_t)(uint8_t)0xFF == 0x00FF);      /* rozszerzenie zerami */
    assert((int16_t)(int8_t)0x80 == -128);
    assert((uint32_t)-1 == 0xFFFFFFFFUL);           /* liczba ujemna na typ bez znaku: modulo 2^n */

    /* 11.7: przepełnienie */
    for (a = 0; a < 65536; a += 251) {
        for (b = 0; b < 65536; b += 257) {
            assert(dodaj_u16((uint16_t)a, (uint16_t)b, &u) == (a + b > 65535));
            assert(u == (uint16_t)((a + b) & 0xFFFF));
        }
    }
    for (a = -32768; a < 32768; a += 251) {
        for (b = -32768; b < 32768; b += 257) {
            int blad = dodaj_i16((int16_t)a, (int16_t)b, &s);
            assert(blad == (a + b > 32767 || a + b < -32768));
            assert(blad || s == a + b);
        }
    }
    assert(modul(-5) == 5 && modul(7) == 7 && modul(INT16_MIN) == 32768U);

    /* 11.8: stałe */
    assert(sizeof(1) == sizeof(int) && sizeof(1L) == sizeof(long));
    assert(sizeof(1UL) == sizeof(long));
    assert((1UL << 15) == 32768UL && (1UL << 31) == 2147483648UL);
    assert((uint32_t)(int16_t)0x8000 == 0xFFFF8000UL);      /* 1 << 15 przy int 16-bitowym */

    /* 11.9: dzielenie */
    assert(-7 / 2 == -3 && -7 % 2 == -1 && 7 / -2 == -3 && 7 % -2 == 1);
    for (a = -100; a <= 100; a++) {
        for (b = 1; b <= 20; b++) {
            assert((a / b) * b + a % b == a);       /* tożsamość łącząca iloraz i resztę */
            assert(reszta_dodatnia((int16_t)a, (int16_t)b) >= 0);
            assert(reszta_dodatnia((int16_t)a, (int16_t)b) < b);
            s = reszta_dodatnia((int16_t)a, (int16_t)b);
            assert(dziel_w_dol((int16_t)a, (int16_t)b) * b + s == a);
        }
    }
    assert(reszta_dodatnia(-7, 2) == 1 && dziel_w_dol(-7, 2) == -4 && dziel_w_dol(-8, 4) == -2);
    assert(dziel_w_dol(-7, 2) == (-7 >> 1));        /* tu: przesunięcie arytmetyczne */

    printf("Wszystkie testy zaliczone.\n\n");
    printf("Na tym komputerze: char %u, short %u, int %u, long %u, long long %u bajtow\n",
           (unsigned)sizeof(char), (unsigned)sizeof(short), (unsigned)sizeof(int),
           (unsigned)sizeof(long), (unsigned)sizeof(long long));
    printf("INT_MAX = %d, UINT_MAX = %u, char ze znakiem: %d\n",
           INT_MAX, UINT_MAX, (char)0xFF < 0);
    return 0;
}
