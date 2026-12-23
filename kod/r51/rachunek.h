/* Rozdział 51.3–51.4: rachunki miernika częstotliwości. Same liczby całkowite, żadnych
   rejestrów: wszystko można sprawdzić na komputerze PC.
     czest_mhz()     – częstotliwość w milihercach z liczby okresów i czasu ich trwania
     na_wskazanie()  – cztery cyfry znaczące, miejsce kropki i przedrostek (Hz, kHz, MHz) */
#ifndef RACHUNEK_H
#define RACHUNEK_H
#include <stdint.h>

#define F_LICZNIKA      2000000UL       /* licznik czasu: 2 MHz, czyli 0,5 us na zliczenie */
#define DN_MAX          2147U           /* największa liczba okresów: 2147 * F_LICZNIKA < 2^32 */
#define MHZ_ZA_DUZO     0xFFFFFFFFUL    /* wynik nie mieści się w 32 bitach */

/* f [mHz] = 1000 * dn * F_LICZNIKA / dt, gdzie dn okresów trwało dt zliczeń.
   Iloczyn 1000 * dn * F_LICZNIKA nie mieści się w 32 bitach, więc dzielimy pisemnie:
   najpierw część całkowita w hercach, potem trzy razy „dopisz zero do reszty i dziel”.
   Warunki: dn <= DN_MAX, dt < 2^32 / 10. Wynik zaokrąglony do najbliższego milihertza. */
static inline uint32_t czest_mhz(uint16_t dn, uint32_t dt)
{
    uint32_t a = (uint32_t)dn * F_LICZNIKA;     /* dzielna pierwszego dzielenia */
    uint32_t q, r;
    uint8_t i, cyfra;

    if (dt == 0) {
        return 0;
    }
    q = a / dt;                         /* herce */
    r = a - q * dt;                     /* reszta: zawsze mniejsza od dt */
    if (q > 4294966UL) {
        return MHZ_ZA_DUZO;             /* ponad 4,29 MHz: milihercom brakuje bitów */
    }
    for (i = 0; i < 3; i++) {           /* dziesiąte, setne i tysięczne części herca */
        r *= 10UL;
        cyfra = 0;
        while (r >= dt) {               /* cyfra ilorazu 0...9: odejmowanie zamiast dzielenia */
            r -= dt;
            cyfra++;
        }
        q = q * 10UL + cyfra;
    }
    if (r >= dt - r) {                  /* reszta >= pół dzielnika: zaokrąglij w górę */
        q++;
    }
    return q;
}

/* ---------- 51.4: od liczby do czterech cyfr ---------- */

#define WYKL_MHZ    0U                  /* wartość w milihercach */
#define WYKL_HZ     3U                  /* wartość w hercach */

typedef struct {
    uint8_t cyfra[4];                   /* cyfra[0] to cyfra najmłodsza (prawa) */
    uint8_t kropka;                     /* numer cyfry, za którą świeci kropka: 1, 2 albo 3 */
    uint8_t przedrostek;                /* 0 – Hz, 1 – kHz, 2 – MHz */
} wskazanie_t;

/* Wartość v w jednostce 10^(wykl - 3) Hz zamienia na cztery cyfry znaczące.
   Zaokrąglamy raz, jednym dzieleniem przez właściwą potęgę dziesiątki; zaokrąglanie
   po jednej cyfrze dawałoby błędy (51.4). */
static inline void na_wskazanie(uint32_t v, uint8_t wykl, wskazanie_t *w)
{
    uint32_t d = 1, g = v / 10000UL, m32, r;
    uint16_t m;
    uint8_t k = 0, i;

    while (g >= d) {                    /* v >= 10000 * d: jeszcze za dużo cyfr */
        d *= 10UL;
        k++;
    }
    m32 = v / d;
    r = v - m32 * d;
    m = (uint16_t)m32;                  /* 0...9999 */
    if (r >= d - r) {                   /* odrzucona część >= pół jednostki ostatniej cyfry */
        m++;
    }
    if (m == 10000U) {                  /* 9999,5 i więcej: przybyła cyfra */
        m = 1000U;
        k++;
    }
    k = (uint8_t)(k + wykl);            /* wykładnik pierwszej cyfry: 10^k Hz */
    for (i = 0; i < 4; i++) {
        w->cyfra[i] = (uint8_t)(m % 10U);
        m /= 10U;
    }
    w->przedrostek = (uint8_t)(k / 3U);
    w->kropka = (uint8_t)(3U - k % 3U);
}

#endif
