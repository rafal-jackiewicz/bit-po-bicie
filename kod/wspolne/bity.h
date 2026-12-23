/* Funkcje bitowe używane w książce (Dodatek D).
   Każda funkcja jest wersją wybraną w rozdziale, w którym została omówiona; numer rozdziału
   podano w komentarzu. Wszystkie działają na typach bez znaku i nie zależą od szerokości int.
   Plik zawiera tylko funkcje static inline: wystarczy go dołączyć, niczego nie trzeba linkować. */
#ifndef BITY_H
#define BITY_H
#include <stdint.h>

/* --- maski i pola (rozdział 13) -------------------------------------------------------------- */

/* Maska pola o szerokości szer (1..32) na pozycji poz. Poprawna także dla szer = 32. */
static inline uint32_t maska_pola(uint8_t szer, uint8_t poz)
{
    return (0xFFFFFFFFUL >> (32U - szer)) << poz;
}

static inline uint8_t pole_odczytaj8(uint8_t r, uint8_t maska, uint8_t poz)
{
    return (uint8_t)((r & maska) >> poz);
}

static inline uint8_t pole_zapisz8(uint8_t r, uint8_t maska, uint8_t poz, uint8_t wartosc)
{
    return (uint8_t)((r & (uint8_t)~maska) | (((unsigned)wartosc << poz) & maska));
}

static inline uint32_t pole_odczytaj32(uint32_t r, uint32_t maska, uint8_t poz)
{
    return (r & maska) >> poz;
}

static inline uint32_t pole_zapisz32(uint32_t r, uint32_t maska, uint8_t poz, uint32_t wartosc)
{
    return (r & ~maska) | ((wartosc << poz) & maska);
}

/* --- pojedyncze jedynki (rozdziały 14.1 i 14.2) ---------------------------------------------- */

static inline uint8_t czy_potega2(uint16_t x)
{
    return (uint8_t)(x != 0 && (x & (uint16_t)(x - 1U)) == 0);
}

static inline uint8_t zeruj_najmlodszy(uint8_t x)   /* 0101 1000 -> 0101 0000 */
{
    return (uint8_t)(x & (uint8_t)(x - 1U));
}

static inline uint8_t izoluj_najmlodszy(uint8_t x)  /* 0101 1000 -> 0000 1000 */
{
    return (uint8_t)(x & (uint8_t)(0U - x));
}

/* --- zliczanie i szukanie (rozdziały 14.3 i 14.4) -------------------------------------------- */

static inline uint8_t jedynki8(uint8_t x)           /* liczba jedynek, metoda równoległa */
{
    x = (uint8_t)((x & 0x55U) + ((x >> 1) & 0x55U));
    x = (uint8_t)((x & 0x33U) + ((x >> 2) & 0x33U));
    x = (uint8_t)((x & 0x0FU) + (x >> 4));
    return x;
}

static inline uint8_t jedynki32(uint32_t x)
{
    x = x - ((x >> 1) & 0x55555555UL);
    x = (x & 0x33333333UL) + ((x >> 2) & 0x33333333UL);
    x = (x + (x >> 4)) & 0x0F0F0F0FUL;
    x = x + (x >> 8);
    x = x + (x >> 16);
    return (uint8_t)(x & 0x3FU);
}

static inline uint8_t parzystosc8(uint8_t x)        /* 1, gdy liczba jedynek jest nieparzysta */
{
    x ^= (uint8_t)(x >> 4);
    x ^= (uint8_t)(x >> 2);
    x ^= (uint8_t)(x >> 1);
    return (uint8_t)(x & 1U);
}

static inline uint8_t log2_16(uint16_t x)           /* numer najstarszej jedynki; dla 0 wynik 0 */
{
    uint8_t n = 0;
    if (x & 0xFF00U) { x >>= 8; n = 8; }
    if (x & 0x00F0U) { x >>= 4; n = (uint8_t)(n + 4); }
    if (x & 0x000CU) { x >>= 2; n = (uint8_t)(n + 2); }
    if (x & 0x0002U) {          n = (uint8_t)(n + 1); }
    return n;
}

static inline uint16_t w_gore_do_potegi2(uint16_t x)        /* 5 -> 8, 8 -> 8; x od 1 do 32768 */
{
    x--;
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    return (uint16_t)(x + 1U);
}

/* --- zmiana kolejności (rozdział 14.5) ------------------------------------------------------- */

static inline uint8_t odwroc8(uint8_t x)            /* bit 7 <-> bit 0, bit 6 <-> bit 1, ... */
{
    x = (uint8_t)(((x & 0xF0U) >> 4) | ((x & 0x0FU) << 4));
    x = (uint8_t)(((x & 0xCCU) >> 2) | ((x & 0x33U) << 2));
    x = (uint8_t)(((x & 0xAAU) >> 1) | ((x & 0x55U) << 1));
    return x;
}

static inline uint16_t zamien_bajty16(uint16_t x)
{
    return (uint16_t)((x << 8) | (x >> 8));
}

static inline uint32_t zamien_bajty32(uint32_t x)
{
    return (x << 24) | ((x << 8) & 0x00FF0000UL) | ((x >> 8) & 0x0000FF00UL) | (x >> 24);
}

/* --- rotacje (rozdział 14.6); n dowolne, liczy się n modulo szerokość ------------------------ */

static inline uint8_t rotl8(uint8_t x, uint8_t n)
{
    n &= 7;
    return (uint8_t)((x << n) | (x >> ((8U - n) & 7U)));
}

static inline uint8_t rotr8(uint8_t x, uint8_t n)
{
    n &= 7;
    return (uint8_t)((x >> n) | (x << ((8U - n) & 7U)));
}

static inline uint32_t rotl32(uint32_t x, uint8_t n)
{
    n &= 31;
    return (x << n) | (x >> ((32U - n) & 31U));
}

static inline uint32_t rotr32(uint32_t x, uint8_t n)
{
    n &= 31;
    return (x >> n) | (x << ((32U - n) & 31U));
}

#endif
