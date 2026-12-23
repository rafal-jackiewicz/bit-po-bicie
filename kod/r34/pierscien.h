/* Rozdział 34.1–34.3: SPI jako dwa rejestry przesuwne połączone w pierścień.
   Model w zwykłym C, bez sprzętu. */
#ifndef PIERSCIEN_H
#define PIERSCIEN_H
#include <stdint.h>

typedef struct {
    uint8_t nadrzedny;                  /* rejestr przesuwny układu nadrzędnego */
    uint8_t podrzedny;                  /* rejestr przesuwny układu podrzędnego */
} pierscien_t;

/* Jeden takt zegara, najstarszy bit pierwszy: z każdego rejestru wypada bit 7
   i wchodzi do drugiego rejestru na miejsce bitu 0 */
static void pierscien_takt(pierscien_t *p)
{
    uint8_t mosi = (uint8_t)(p->nadrzedny >> 7);    /* bit wychodzący z nadrzędnego */
    uint8_t miso = (uint8_t)(p->podrzedny >> 7);    /* bit wychodzący z podrzędnego */

    p->nadrzedny = (uint8_t)((p->nadrzedny << 1) | miso);
    p->podrzedny = (uint8_t)((p->podrzedny << 1) | mosi);
}

/* To samo, najmłodszy bit pierwszy: przesuwamy w prawo */
static void pierscien_takt_lsb(pierscien_t *p)
{
    uint8_t mosi = (uint8_t)(p->nadrzedny & 1U);
    uint8_t miso = (uint8_t)(p->podrzedny & 1U);

    p->nadrzedny = (uint8_t)((p->nadrzedny >> 1) | (uint8_t)(miso << 7));
    p->podrzedny = (uint8_t)((p->podrzedny >> 1) | (uint8_t)(mosi << 7));
}

/* Odwrócenie kolejności bitów w bajcie: bit 0 <-> bit 7, 1 <-> 6 itd. */
static uint8_t odwroc_bity(uint8_t x)
{
    x = (uint8_t)(((x & 0xF0U) >> 4) | ((x & 0x0FU) << 4));    /* zamień połówki */
    x = (uint8_t)(((x & 0xCCU) >> 2) | ((x & 0x33U) << 2));    /* zamień pary */
    x = (uint8_t)(((x & 0xAAU) >> 1) | ((x & 0x55U) << 1));    /* zamień sąsiadów */
    return x;
}

#endif
