/* Rozdział 52.2: pakowanie liczb do ramki i rozpakowywanie – bajt po bajcie, przesunięciami.
   Funkcje nie zależą od kolejności bajtów procesora ani od wyrównania struktur.
       _le – młodszy bajt pierwszy (little-endian): tak układamy pola naszej ramki
       _be – starszy bajt pierwszy (big-endian): tak układa wyniki pomiarów BMP280 i tak
             wysyłamy CRC ramki */
#ifndef POLA_H
#define POLA_H
#include <stdint.h>

static inline void wstaw16_le(uint8_t *b, uint16_t x)
{
    b[0] = (uint8_t)x;
    b[1] = (uint8_t)(x >> 8);
}

static inline void wstaw24_le(uint8_t *b, uint32_t x)      /* trzy młodsze bajty liczby */
{
    b[0] = (uint8_t)x;
    b[1] = (uint8_t)(x >> 8);
    b[2] = (uint8_t)(x >> 16);
}

static inline void wstaw16_be(uint8_t *b, uint16_t x)
{
    b[0] = (uint8_t)(x >> 8);
    b[1] = (uint8_t)x;
}

/* Rzutowanie przed przesunięciem jest konieczne: b[1] << 8 liczyłoby się w typie int,
   a przy 16-bitowym int bajt 0x80 dałby liczbę ujemną (-> 11.4). */
static inline uint16_t wez16_le(const uint8_t *b)
{
    return (uint16_t)((uint16_t)b[0] | ((uint16_t)b[1] << 8));
}

static inline uint32_t wez24_le(const uint8_t *b)
{
    return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16);
}

static inline uint16_t wez16_be(const uint8_t *b)
{
    return (uint16_t)(((uint16_t)b[0] << 8) | (uint16_t)b[1]);
}

/* Liczba ze znakiem: te same 16 bitów czytane w kodzie U2 (-> 4.5). */
static inline int16_t wez16s_le(const uint8_t *b)
{
    return (int16_t)wez16_le(b);
}

#endif
