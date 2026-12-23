/* Rozdział 49.7: automat odbierający ramki tekstowe w formacie NMEA 0183:
       $treść*hh<CR><LF>
   hh to dwie cyfry szesnastkowe sumy XOR wszystkich znaków między '$' a '*'.
   Automat dostaje po jednym znaku i nigdy nie czeka. */
#ifndef ODBIORNIK_H
#define ODBIORNIK_H
#include <stdint.h>

#define ODB_MAX         80U         /* najdłuższa treść ramki */
#define ODB_LIMIT_MS    50U         /* najdłuższa przerwa między znakami jednej ramki */

enum { OD_CZEKA, OD_TRESC, OD_SUMA1, OD_SUMA2, OD_CR, OD_LF };      /* stany */

enum {                              /* wynik kroku */
    ODB_NIC,                        /* znak przyjęty, ramki jeszcze nie ma */
    ODB_RAMKA,                      /* jest poprawna ramka: treść w polu tresc[] */
    ODB_ZLA_SUMA,
    ODB_ZLY_ZNAK,
    ODB_ZA_DLUGA,
    ODB_PRZERWANA,                  /* nowy znak '$' albo cisza w środku ramki */
    ODB_SMIEC                       /* znak poza ramką (nie liczymy CR i LF) */
};

typedef struct {
    uint8_t stan;
    uint8_t n;                      /* liczba odebranych znaków treści */
    uint8_t suma;                   /* XOR znaków treści */
    uint8_t odebrana;               /* suma odczytana z ramki */
    uint8_t cisza;                  /* milisekundy od ostatniego znaku */
    char tresc[ODB_MAX + 1U];       /* treść zakończona zerem */
} odbiornik_t;

static inline void odbiornik_init(odbiornik_t *o)
{
    o->stan = OD_CZEKA;
    o->n = 0;
    o->suma = 0;
    o->odebrana = 0;
    o->cisza = 0;
    o->tresc[0] = '\0';
}

/* Cyfra szesnastkowa (tylko wielkie litery) -> 0..15; inny znak -> 0xFF (-> 48.6). */
static inline uint8_t odb_hex(char z)
{
    uint8_t c = (uint8_t)z;

    if (c >= (uint8_t)'0' && c <= (uint8_t)'9') {
        return (uint8_t)(c - (uint8_t)'0');
    }
    if (c >= (uint8_t)'A' && c <= (uint8_t)'F') {
        return (uint8_t)(c - (uint8_t)'A' + 10U);
    }
    return 0xFFU;
}

static inline uint8_t odbiornik_znak(odbiornik_t *o, char z)
{
    uint8_t c, poprzedni = o->stan;

    o->cisza = 0;
    if (z == '$') {                         /* początek ramki: ważny w każdym stanie */
        o->stan = OD_TRESC;
        o->n = 0;
        o->suma = 0;
        return (uint8_t)((poprzedni == OD_CZEKA) ? ODB_NIC : ODB_PRZERWANA);
    }
    switch (o->stan) {
    case OD_TRESC:
        if (z == '*') {
            o->tresc[o->n] = '\0';
            o->stan = OD_SUMA1;
            return ODB_NIC;
        }
        if ((uint8_t)z < 0x20U || (uint8_t)z > 0x7EU) {     /* tylko znaki drukowalne */
            o->stan = OD_CZEKA;
            return ODB_ZLY_ZNAK;
        }
        if (o->n >= ODB_MAX) {              /* sprawdzamy przed zapisem do tablicy */
            o->stan = OD_CZEKA;
            return ODB_ZA_DLUGA;
        }
        o->tresc[o->n++] = z;
        o->suma ^= (uint8_t)z;
        return ODB_NIC;
    case OD_SUMA1:
    case OD_SUMA2:
        c = odb_hex(z);
        if (c == 0xFFU) {
            o->stan = OD_CZEKA;
            return ODB_ZLY_ZNAK;
        }
        if (o->stan == OD_SUMA1) {
            o->odebrana = (uint8_t)(c << 4);
            o->stan = OD_SUMA2;
            return ODB_NIC;
        }
        o->odebrana |= c;
        if (o->odebrana != o->suma) {
            o->stan = OD_CZEKA;
            return ODB_ZLA_SUMA;
        }
        o->stan = OD_CR;
        return ODB_NIC;
    case OD_CR:
        o->stan = (uint8_t)((z == '\r') ? OD_LF : OD_CZEKA);
        return (uint8_t)((z == '\r') ? ODB_NIC : ODB_ZLY_ZNAK);
    case OD_LF:
        o->stan = OD_CZEKA;
        return (uint8_t)((z == '\n') ? ODB_RAMKA : ODB_ZLY_ZNAK);
    default:                                /* OD_CZEKA */
        return (uint8_t)((z == '\r' || z == '\n') ? ODB_NIC : ODB_SMIEC);
    }
}

/* Wywoływana co 1 ms. Ramka urwana w połowie nie może zatrzymać automatu na zawsze. */
static inline uint8_t odbiornik_tyk(odbiornik_t *o)
{
    if (o->stan != OD_CZEKA && ++o->cisza >= ODB_LIMIT_MS) {
        o->stan = OD_CZEKA;
        return ODB_PRZERWANA;
    }
    return ODB_NIC;
}

/* Przepisuje pole o podanym numerze (pola dzieli przecinek, pole 0 to nazwa ramki).
   Zwraca długość pola albo 0xFF, gdy pola nie ma lub nie mieści się w tablicy. */
static inline uint8_t odb_pole(const char *tresc, uint8_t numer, char *pole, uint8_t rozmiar)
{
    uint8_t n = 0;

    while (numer != 0U) {                   /* pomiń numer przecinków */
        if (*tresc == '\0') {
            return 0xFFU;
        }
        if (*tresc++ == ',') {
            numer--;
        }
    }
    while (*tresc != '\0' && *tresc != ',') {
        if ((uint8_t)(n + 1U) >= rozmiar) {
            return 0xFFU;
        }
        pole[n++] = *tresc++;
    }
    pole[n] = '\0';
    return n;
}

/* Czy treść zaczyna się od podanej nazwy i przecinka (albo na niej się kończy). */
static inline uint8_t odb_nazwa(const char *tresc, const char *nazwa)
{
    while (*nazwa != '\0') {
        if (*tresc++ != *nazwa++) {
            return 0;
        }
    }
    return (uint8_t)(*tresc == ',' || *tresc == '\0');
}

#endif
