/* Rozdział 48: liczba <-> tekst bez printf.
   Każda funkcja „na tekst” dostaje tablicę znaków, kończy napis zerem i zwraca jego długość. */
#ifndef TEKST_H
#define TEKST_H
#include <stdint.h>

#define U16_ZNAKOW   6      /* 65535 i zero na końcu */
#define I16_ZNAKOW   7      /* -32768 i zero */
#define U32_ZNAKOW  11      /* 4294967295 i zero */
#define I32_ZNAKOW  12      /* -2147483648 i zero */

#define ZNAK_DZIESIETNY ','

/* ---------- 48.2: liczba na tekst dziesiętny ---------- */

/* Kolejne dzielenia przez 10: reszty to cyfry od najmłodszej, więc odkładamy je i odwracamy. */
static inline uint8_t u16_na_tekst(uint16_t x, char *t)
{
    char cyfry[5];
    uint8_t n = 0, i = 0;

    do {
        cyfry[n++] = (char)('0' + (uint8_t)(x % 10U));
        x /= 10U;
    } while (x != 0);
    while (n > 0) {
        t[i++] = cyfry[--n];
    }
    t[i] = '\0';
    return i;
}

/* To samo bez instrukcji dzielenia: iloraz z mnożenia przez odwrotność (-> 7.7). */
static inline uint8_t u16_na_tekst_mnoz(uint16_t x, char *t)
{
    char cyfry[5];
    uint8_t n = 0, i = 0;
    uint16_t q;

    do {
        q = (uint16_t)(((uint32_t)x * 52429UL) >> 19);      /* q = x / 10 */
        cyfry[n++] = (char)('0' + (uint8_t)(x - q * 10U));  /* reszta = x - 10q */
        x = q;
    } while (x != 0);
    while (n > 0) {
        t[i++] = cyfry[--n];
    }
    t[i] = '\0';
    return i;
}

/* Odejmowanie potęg dziesiątki: cyfry powstają od najstarszej, nie ma mnożenia ani dzielenia. */
static inline uint8_t u16_na_tekst_odejm(uint16_t x, char *t)
{
    static const uint16_t potegi[4] = { 10000U, 1000U, 100U, 10U };
    uint8_t i = 0, k, cyfra;

    for (k = 0; k < 4; k++) {
        cyfra = 0;
        while (x >= potegi[k]) {
            x -= potegi[k];
            cyfra++;
        }
        if (cyfra != 0 || i != 0) {             /* zera wiodące pomijamy */
            t[i++] = (char)('0' + cyfra);
        }
    }
    t[i++] = (char)('0' + (uint8_t)x);          /* jedności wypisujemy zawsze */
    t[i] = '\0';
    return i;
}

/* Liczba ze znakiem: znak osobno, potem moduł jako liczba bez znaku. */
static inline uint8_t i16_na_tekst(int16_t x, char *t)
{
    uint16_t m = (uint16_t)x;

    if (x < 0) {
        *t++ = '-';
        m = (uint16_t)(0U - m);                 /* moduł; poprawny także dla -32768 (-> 4.6) */
        return (uint8_t)(1U + u16_na_tekst(m, t));
    }
    return u16_na_tekst(m, t);
}

/* 32 bity wprost: dziesięć dzieleń 32-bitowych. */
static inline uint8_t u32_na_tekst(uint32_t x, char *t)
{
    char cyfry[10];
    uint8_t n = 0, i = 0;

    do {
        cyfry[n++] = (char)('0' + (uint8_t)(x % 10UL));
        x /= 10UL;
    } while (x != 0);
    while (n > 0) {
        t[i++] = cyfry[--n];
    }
    t[i] = '\0';
    return i;
}

/* Dokładnie cztery cyfry liczby 0...9999, z zerami wiodącymi. */
static inline void cztery_cyfry(uint16_t x, char *t)
{
    uint8_t k;

    for (k = 4; k > 0; k--) {
        t[k - 1U] = (char)('0' + (uint8_t)(x % 10U));
        x /= 10U;
    }
}

/* 32 bity w kawałkach po cztery cyfry: dwa dzielenia 32-bitowe, reszta w 16 bitach. */
static inline uint8_t u32_na_tekst_czesci(uint32_t x, char *t)
{
    uint16_t dol, srodek, gora;
    uint8_t n;

    if (x < 10000UL) {
        return u16_na_tekst((uint16_t)x, t);
    }
    dol = (uint16_t)(x % 10000UL);
    x /= 10000UL;                               /* najwyżej 429496 */
    if (x < 10000UL) {
        n = u16_na_tekst((uint16_t)x, t);
    } else {
        srodek = (uint16_t)(x % 10000UL);
        gora = (uint16_t)(x / 10000UL);         /* najwyżej 42 */
        n = u16_na_tekst(gora, t);
        cztery_cyfry(srodek, t + n);
        n = (uint8_t)(n + 4U);
    }
    cztery_cyfry(dol, t + n);
    n = (uint8_t)(n + 4U);
    t[n] = '\0';
    return n;
}

static inline uint8_t i32_na_tekst(int32_t x, char *t)
{
    uint32_t m = (uint32_t)x;

    if (x < 0) {
        *t++ = '-';
        m = 0UL - m;
        return (uint8_t)(1U + u32_na_tekst_czesci(m, t));
    }
    return u32_na_tekst_czesci(m, t);
}

/* Pole stałej szerokości: napis dosunięty do prawej, z lewej znak wypełnienia.
   Gdy napis jest dłuższy niż pole, pole wypełniają znaki '#'. */
static inline void do_prawej(const char *napis, uint8_t dlugosc, char *pole, uint8_t szerokosc,
                             char wypelnienie)
{
    uint8_t i, luka;

    if (dlugosc > szerokosc) {
        for (i = 0; i < szerokosc; i++) {
            pole[i] = '#';
        }
    } else {
        luka = (uint8_t)(szerokosc - dlugosc);
        for (i = 0; i < luka; i++) {
            pole[i] = wypelnienie;
        }
        for (i = 0; i < dlugosc; i++) {
            pole[luka + i] = napis[i];
        }
    }
    pole[szerokosc] = '\0';
}

/* ---------- 48.3: droga przez BCD ---------- */

/* Double dabble (-> 10.2) z każdą cyfrą w osobnym bajcie; potem do cyfr dodajemy '0'. */
static inline uint8_t u16_na_tekst_bcd(uint16_t x, char *t)
{
    uint8_t c[5] = { 0, 0, 0, 0, 0 };           /* c[0] to dziesiątki tysięcy */
    uint8_t i, k, przen, n = 0;

    for (i = 0; i < 16; i++) {
        przen = (uint8_t)(x >> 15);             /* kolejny bit liczby, od najstarszego */
        x <<= 1;
        for (k = 5; k > 0; k--) {               /* podwój liczbę dziesiętną, od jedności */
            c[k - 1U] = (uint8_t)((c[k - 1U] << 1) | przen);
            przen = 0;
            if (c[k - 1U] >= 10U) {
                c[k - 1U] = (uint8_t)(c[k - 1U] - 10U);
                przen = 1;
            }
        }
    }
    for (k = 0; k < 4 && c[k] == 0; k++) {      /* pomiń zera wiodące */
    }
    for (; k < 5; k++) {
        t[n++] = (char)('0' + c[k]);
    }
    t[n] = '\0';
    return n;
}

/* Liczba, która już jest w BCD (zegar RTC, -> 40.2): półbajt to gotowa cyfra. */
static inline void bcd_na_tekst(uint8_t bcd, char *t)
{
    t[0] = (char)('0' + (bcd >> 4));
    t[1] = (char)('0' + (bcd & 0x0FU));
    t[2] = '\0';
}

/* ---------- 48.4: tekst szesnastkowy i dwójkowy ---------- */

static inline char hex_cyfra(uint8_t p)         /* p = 0...15 */
{
    return (char)((p < 10U) ? ('0' + p) : ('A' - 10 + p));
}

/* Podana liczba cyfr szesnastkowych (1...8), od najstarszej. */
static inline uint8_t na_hex(uint32_t x, uint8_t cyfr, char *t)
{
    uint8_t i;

    for (i = cyfr; i > 0; i--) {
        t[i - 1U] = hex_cyfra((uint8_t)(x & 0x0FUL));
        x >>= 4;
    }
    t[cyfr] = '\0';
    return cyfr;
}

static inline uint8_t u8_na_hex(uint8_t x, char *t)
{
    t[0] = hex_cyfra((uint8_t)(x >> 4));
    t[1] = hex_cyfra((uint8_t)(x & 0x0FU));
    t[2] = '\0';
    return 2;
}

/* Podana liczba bitów (1...32), od najstarszego; co cztery bity odstęp, jeśli grupy != 0. */
static inline uint8_t na_dwojkowy(uint32_t x, uint8_t bitow, uint8_t grupy, char *t)
{
    uint8_t i, n = 0;

    for (i = bitow; i > 0; i--) {
        t[n++] = (char)('0' + (uint8_t)((x >> (i - 1U)) & 1UL));
        if (grupy && i > 1U && ((i - 1U) & 3U) == 0) {
            t[n++] = ' ';
        }
    }
    t[n] = '\0';
    return n;
}

/* ---------- 48.5: liczby stałoprzecinkowe ---------- */

static const uint16_t potega10[5] = { 1U, 10U, 100U, 1000U, 10000U };

/* Część całkowita, przecinek i ułamek uzupełniony zerami do podanej liczby miejsc (0...4). */
static inline uint8_t zloz_z_przecinkiem(uint8_t ujemna, uint32_t calosc, uint16_t ulamek,
                                         uint8_t miejsc, char *t)
{
    uint8_t n = 0, k;

    if (ujemna) {
        t[n++] = '-';
    }
    n = (uint8_t)(n + u32_na_tekst_czesci(calosc, t + n));
    if (miejsc != 0) {
        t[n++] = ZNAK_DZIESIETNY;
        for (k = miejsc; k > 0; k--) {
            t[n + k - 1U] = (char)('0' + (uint8_t)(ulamek % 10U));
            ulamek /= 10U;
        }
        n = (uint8_t)(n + miejsc);
    }
    t[n] = '\0';
    return n;
}

/* Liczba całkowita w jednostkach 10^-miejsc (-> 8.9): 2506 przy miejsc = 2 daje "25,06". */
static inline uint8_t dziesietne_na_tekst(int32_t x, uint8_t miejsc, char *t)
{
    uint32_t m = (uint32_t)x;
    uint8_t ujemna = (uint8_t)(x < 0);

    if (ujemna) {
        m = 0UL - m;
    }
    return zloz_z_przecinkiem(ujemna, m / potega10[miejsc], (uint16_t)(m % potega10[miejsc]),
                              miejsc, t);
}

/* Format Q z q bitami ułamka (1...16), wynik zaokrąglony do podanej liczby miejsc (0...4). */
static inline uint8_t q_na_tekst(int32_t x, uint8_t q, uint8_t miejsc, char *t)
{
    uint32_t m = (uint32_t)x, calosc, u;
    uint8_t ujemna = (uint8_t)(x < 0);

    if (ujemna) {
        m = 0UL - m;
    }
    calosc = m >> q;
    u = m & ((1UL << q) - 1UL);                             /* ułamek: licznik nad 2^q */
    u = (u * potega10[miejsc] + (1UL << (q - 1U))) >> q;    /* ułamek * 10^miejsc, zaokrąglony */
    if (u >= potega10[miejsc]) {                            /* 0,996 -> 1,00: przeniesienie */
        u -= potega10[miejsc];
        calosc++;
    }
    if (calosc == 0 && u == 0) {
        ujemna = 0;                                         /* nie wypisujemy "-0,00" */
    }
    return zloz_z_przecinkiem(ujemna, calosc, (uint16_t)u, miejsc, t);
}

/* Ułamek 16-bitowy (licznik nad 65536) cyfra po cyfrze, bez zaokrąglania: mnożymy przez 10,
   część całkowita iloczynu to kolejna cyfra. Po 16 cyfrach rozwinięcie jest dokładne. */
static inline void ulamek_na_cyfry(uint16_t u, uint8_t cyfr, char *t)
{
    uint32_t p;
    uint8_t i;

    for (i = 0; i < cyfr; i++) {
        p = (uint32_t)u * 10UL;
        t[i] = (char)('0' + (uint8_t)(p >> 16));
        u = (uint16_t)p;
    }
    t[cyfr] = '\0';
}

/* ---------- 48.6: tekst na liczbę ---------- */

#define TN_DOBRY    0U      /* napis zamieniony, wynik zapisany */
#define TN_PUSTY    1U      /* nie było ani jednej cyfry */
#define TN_ZNAK     2U      /* znak, który nie jest cyfrą */
#define TN_ZAKRES   3U      /* liczba nie mieści się w typie */

/* Cały napis musi być liczbą dziesiętną 0...65535. Wynik zapisujemy tylko przy powodzeniu. */
static inline uint8_t tekst_na_u16(const char *t, uint16_t *wynik)
{
    uint16_t x = 0;
    uint8_t c;

    if (*t == '\0') {
        return TN_PUSTY;
    }
    while (*t != '\0') {
        c = (uint8_t)((uint8_t)*t++ - (uint8_t)'0');    /* cyfra 0...9, każdy inny znak > 9 */
        if (c > 9U) {
            return TN_ZNAK;
        }
        if (x > 6553U || (x == 6553U && c > 5U)) {      /* x * 10 + c wyszłoby ponad 65535 */
            return TN_ZAKRES;
        }
        x = (uint16_t)(x * 10U + c);
    }
    *wynik = x;
    return TN_DOBRY;
}

static inline uint8_t tekst_na_u32(const char *t, uint32_t *wynik)
{
    uint32_t x = 0;
    uint8_t c;

    if (*t == '\0') {
        return TN_PUSTY;
    }
    while (*t != '\0') {
        c = (uint8_t)((uint8_t)*t++ - (uint8_t)'0');
        if (c > 9U) {
            return TN_ZNAK;
        }
        if (x > 429496729UL || (x == 429496729UL && c > 5U)) {
            return TN_ZAKRES;
        }
        x = x * 10UL + c;
    }
    *wynik = x;
    return TN_DOBRY;
}

/* Liczba ze znakiem: opcjonalny '+' albo '-', potem moduł. Zakres -32768...32767. */
static inline uint8_t tekst_na_i16(const char *t, int16_t *wynik)
{
    uint16_t m;
    uint8_t ujemna = 0, kod;

    if (*t == '-') {
        ujemna = 1;
        t++;
    } else if (*t == '+') {
        t++;
    }
    kod = tekst_na_u16(t, &m);
    if (kod != TN_DOBRY) {
        return kod;
    }
    if (m > (ujemna ? 32768U : 32767U)) {
        return TN_ZAKRES;
    }
    *wynik = (int16_t)(ujemna ? (uint16_t)(0U - m) : m);
    return TN_DOBRY;
}

/* Wartość cyfry szesnastkowej albo 0xFF, gdy znak nią nie jest. */
static inline uint8_t hex_wartosc(char z)
{
    uint8_t c = (uint8_t)z;

    if (c >= (uint8_t)'0' && c <= (uint8_t)'9') {
        return (uint8_t)(c - (uint8_t)'0');
    }
    c |= 0x20U;                                 /* bit 5 zamienia wielką literę na małą (-> 10.5) */
    if (c >= (uint8_t)'a' && c <= (uint8_t)'f') {
        return (uint8_t)(c - (uint8_t)'a' + 10U);
    }
    return 0xFFU;
}

static inline uint8_t hex_na_u16(const char *t, uint16_t *wynik)
{
    uint16_t x = 0;
    uint8_t c;

    if (*t == '\0') {
        return TN_PUSTY;
    }
    while (*t != '\0') {
        c = hex_wartosc(*t++);
        if (c > 15U) {
            return TN_ZNAK;
        }
        if (x > 0x0FFFU) {                      /* najstarszy półbajt wypadłby przy przesunięciu */
            return TN_ZAKRES;
        }
        x = (uint16_t)((x << 4) | c);
    }
    *wynik = x;
    return TN_DOBRY;
}

/* Tekst z przecinkiem (albo kropką) na liczbę całkowitą w jednostkach 10^-miejsc:
   "-12,5" przy miejsc = 2 daje -1250. Więcej cyfr ułamka niż miejsc to błąd TN_ZNAK. */
static inline uint8_t tekst_na_dziesietne(const char *t, uint8_t miejsc, int32_t *wynik)
{
    uint32_t x = 0;
    uint8_t c, ujemna = 0, cyfr = 0, po_przecinku = 0, ulamkowych = 0;

    if (*t == '-') {
        ujemna = 1;
        t++;
    } else if (*t == '+') {
        t++;
    }
    for (;;) {
        if (*t == '\0') {
            if (ulamkowych == miejsc) {
                break;
            }
            c = 0;                              /* brakujące miejsca ułamka dopełniamy zerami */
            po_przecinku = 1;
        } else if ((*t == ',' || *t == '.') && !po_przecinku) {
            po_przecinku = 1;
            t++;
            continue;
        } else {
            c = (uint8_t)((uint8_t)*t++ - (uint8_t)'0');
            if (c > 9U || (po_przecinku && ulamkowych == miejsc)) {
                return TN_ZNAK;
            }
            cyfr++;
        }
        if (po_przecinku) {
            ulamkowych++;
        }
        if (x > 214748364UL || (x == 214748364UL && c > (ujemna ? 8U : 7U))) {
            return TN_ZAKRES;
        }
        x = x * 10UL + c;
    }
    if (cyfr == 0) {
        return TN_PUSTY;
    }
    *wynik = (int32_t)(ujemna ? 0UL - x : x);
    return TN_DOBRY;
}

#endif
