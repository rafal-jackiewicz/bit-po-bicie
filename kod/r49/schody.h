/* Rozdział 49.1, 49.3, 49.4: automat oświetlenia schodów.
   Krótkie naciśnięcie zapala lampę na 30 s; przez ostatnie 5 s lampa jest przygaszona
   (ostrzeżenie). Długie naciśnięcie włącza światło na stałe, następne krótkie je gasi.
   Funkcja przejścia jest zapisana na cztery sposoby; wszystkie dają te same wyniki. */
#ifndef SCHODY_H
#define SCHODY_H
#include <stdint.h>
#include "pamiec.h"

enum { ST_WYLACZONE, ST_SWIECI, ST_OSTRZEGA, ST_STALE, ST_LICZBA };     /* stany */
enum { ZD_KROTKIE, ZD_DLUGIE, ZD_CZAS, ZD_LICZBA };                     /* zdarzenia */
enum { AK_NIC, AK_ZAPAL, AK_ZAPAL_STALE, AK_PRZYGAS, AK_ZGAS };         /* akcje */

#define CZAS_SWIECENIA      25U     /* sekundy pełnego światła */
#define CZAS_OSTRZEZENIA    5U      /* sekundy światła przygaszonego */
#define JASNO               100U    /* jasność w procentach */
#define PRZYGASZONE         30U

/* Wynik funkcji przejścia: dwie małe liczby w jednym bajcie (-> 13.4).
   Bity 0-3: nowy stan, bity 4-7: akcja. */
#define PARA(stan, akcja)   ((uint8_t)(((akcja) << 4) | (stan)))
#define PARA_STAN(p)        ((uint8_t)((p) & 0x0FU))
#define PARA_AKCJA(p)       ((uint8_t)((p) >> 4))

/* --- sposób 1: switch w switchu ------------------------------------------------------------ */
static inline uint8_t przejscie_switch(uint8_t stan, uint8_t zd)
{
    switch (stan) {
    case ST_WYLACZONE:
        switch (zd) {
        case ZD_KROTKIE: return PARA(ST_SWIECI, AK_ZAPAL);
        case ZD_DLUGIE:  return PARA(ST_STALE, AK_ZAPAL_STALE);
        default:         return PARA(ST_WYLACZONE, AK_NIC);
        }
    case ST_SWIECI:
        switch (zd) {
        case ZD_KROTKIE: return PARA(ST_SWIECI, AK_ZAPAL);          /* liczenie od nowa */
        case ZD_DLUGIE:  return PARA(ST_STALE, AK_ZAPAL_STALE);
        default:         return PARA(ST_OSTRZEGA, AK_PRZYGAS);
        }
    case ST_OSTRZEGA:
        switch (zd) {
        case ZD_KROTKIE: return PARA(ST_SWIECI, AK_ZAPAL);
        case ZD_DLUGIE:  return PARA(ST_STALE, AK_ZAPAL_STALE);
        default:         return PARA(ST_WYLACZONE, AK_ZGAS);
        }
    default:                                                        /* ST_STALE */
        switch (zd) {
        case ZD_KROTKIE: return PARA(ST_WYLACZONE, AK_ZGAS);
        default:         return PARA(ST_STALE, AK_NIC);
        }
    }
}

/* --- sposób 2: tablica dwuwymiarowa [stan][zdarzenie] -------------------------------------- */
static const W_FLASH uint8_t SCHODY_TAB[ST_LICZBA][ZD_LICZBA] = {
    /*                 ZD_KROTKIE                  ZD_DLUGIE                        ZD_CZAS */
    /* WYLACZONE */ { PARA(ST_SWIECI, AK_ZAPAL),    PARA(ST_STALE, AK_ZAPAL_STALE),
                      PARA(ST_WYLACZONE, AK_NIC) },
    /* SWIECI    */ { PARA(ST_SWIECI, AK_ZAPAL),    PARA(ST_STALE, AK_ZAPAL_STALE),
                      PARA(ST_OSTRZEGA, AK_PRZYGAS) },
    /* OSTRZEGA  */ { PARA(ST_SWIECI, AK_ZAPAL),    PARA(ST_STALE, AK_ZAPAL_STALE),
                      PARA(ST_WYLACZONE, AK_ZGAS) },
    /* STALE     */ { PARA(ST_WYLACZONE, AK_ZGAS),  PARA(ST_STALE, AK_NIC),
                      PARA(ST_STALE, AK_NIC) }
};

static inline uint8_t przejscie_tablica(uint8_t stan, uint8_t zd)
{
    return SCHODY_TAB[stan][zd];
}

/* --- sposób 3: tablica jednowymiarowa, indeks = złączenie (stan, zdarzenie) ---------------- */
#define ZD_BITOW    2U              /* zdarzenie zajmuje 2 bity indeksu: wiersz ma 4 pozycje */
#define BEZ_ZMIAN(stan)     PARA(stan, AK_NIC)      /* czwarta, nieużywana kolumna */

static const W_FLASH uint8_t SCHODY_ZLACZ[ST_LICZBA << ZD_BITOW] = {
    PARA(ST_SWIECI, AK_ZAPAL),   PARA(ST_STALE, AK_ZAPAL_STALE), PARA(ST_WYLACZONE, AK_NIC),
    BEZ_ZMIAN(ST_WYLACZONE),
    PARA(ST_SWIECI, AK_ZAPAL),   PARA(ST_STALE, AK_ZAPAL_STALE), PARA(ST_OSTRZEGA, AK_PRZYGAS),
    BEZ_ZMIAN(ST_SWIECI),
    PARA(ST_SWIECI, AK_ZAPAL),   PARA(ST_STALE, AK_ZAPAL_STALE), PARA(ST_WYLACZONE, AK_ZGAS),
    BEZ_ZMIAN(ST_OSTRZEGA),
    PARA(ST_WYLACZONE, AK_ZGAS), PARA(ST_STALE, AK_NIC),         PARA(ST_STALE, AK_NIC),
    BEZ_ZMIAN(ST_STALE)
};

static inline uint8_t przejscie_zlaczenie(uint8_t stan, uint8_t zd)
{
    return SCHODY_ZLACZ[(uint8_t)((stan << ZD_BITOW) | zd)];
}

/* --- sposób 4: tablica wskaźników do funkcji, jedna funkcja na stan ------------------------ */
static inline uint8_t w_wylaczone(uint8_t zd)
{
    if (zd == ZD_KROTKIE) {
        return PARA(ST_SWIECI, AK_ZAPAL);
    }
    if (zd == ZD_DLUGIE) {
        return PARA(ST_STALE, AK_ZAPAL_STALE);
    }
    return PARA(ST_WYLACZONE, AK_NIC);
}

static inline uint8_t w_swieci(uint8_t zd)
{
    if (zd == ZD_KROTKIE) {
        return PARA(ST_SWIECI, AK_ZAPAL);
    }
    if (zd == ZD_DLUGIE) {
        return PARA(ST_STALE, AK_ZAPAL_STALE);
    }
    return PARA(ST_OSTRZEGA, AK_PRZYGAS);
}

static inline uint8_t w_ostrzega(uint8_t zd)
{
    if (zd == ZD_KROTKIE) {
        return PARA(ST_SWIECI, AK_ZAPAL);
    }
    if (zd == ZD_DLUGIE) {
        return PARA(ST_STALE, AK_ZAPAL_STALE);
    }
    return PARA(ST_WYLACZONE, AK_ZGAS);
}

static inline uint8_t w_stale(uint8_t zd)
{
    if (zd == ZD_KROTKIE) {
        return PARA(ST_WYLACZONE, AK_ZGAS);
    }
    return PARA(ST_STALE, AK_NIC);
}

typedef uint8_t (*obsluga_stanu_t)(uint8_t zd);     /* wskaźnik do funkcji obsługi stanu */

static inline uint8_t przejscie_wskazniki(uint8_t stan, uint8_t zd)
{
    static const obsluga_stanu_t obsluga[ST_LICZBA] = {
        w_wylaczone, w_swieci, w_ostrzega, w_stale
    };

    return obsluga[stan](zd);
}

/* --- automat: stan, zmienne pomocnicze i wykonanie akcji ----------------------------------- */
typedef struct {
    uint8_t stan;           /* jeden z ST_... */
    uint8_t jasnosc;        /* wyjście: 0, PRZYGASZONE albo JASNO */
    uint8_t czas;           /* sekundy do zdarzenia ZD_CZAS; 0 = odliczanie zatrzymane */
} schody_t;

static inline void schody_init(schody_t *s)
{
    s->stan = ST_WYLACZONE;
    s->jasnosc = 0;
    s->czas = 0;
}

static inline void schody_wykonaj(schody_t *s, uint8_t akcja)
{
    switch (akcja) {
    case AK_ZAPAL:
        s->jasnosc = JASNO;
        s->czas = CZAS_SWIECENIA;
        break;
    case AK_ZAPAL_STALE:
        s->jasnosc = JASNO;
        s->czas = 0;
        break;
    case AK_PRZYGAS:
        s->jasnosc = PRZYGASZONE;
        s->czas = CZAS_OSTRZEZENIA;
        break;
    case AK_ZGAS:
        s->jasnosc = 0;
        s->czas = 0;
        break;
    default:                /* AK_NIC */
        break;
    }
}

#ifndef SCHODY_PRZEJSCIE
#define SCHODY_PRZEJSCIE    przejscie_tablica       /* program może wybrać inny sposób */
#endif

static inline void schody_zdarzenie(schody_t *s, uint8_t zd)
{
    uint8_t para = SCHODY_PRZEJSCIE(s->stan, zd);

    s->stan = PARA_STAN(para);
    schody_wykonaj(s, PARA_AKCJA(para));
}

/* Wywoływana co sekundę: odlicza czas i sama wytwarza zdarzenie ZD_CZAS. */
static inline void schody_sekunda(schody_t *s)
{
    if (s->czas != 0U) {
        s->czas--;
        if (s->czas == 0U) {
            schody_zdarzenie(s, ZD_CZAS);
        }
    }
}

#endif
