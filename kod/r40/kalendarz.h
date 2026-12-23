/* Rozdział 40.2–40.4: data i czas w arytmetyce całkowitej. Bez sprzętu.
   Czas przechowujemy jako liczbę sekund od 1 stycznia 1970 r., godz. 0:00:00 (czas uniksowy),
   w zmiennej 32-bitowej bez znaku: zakres do 7 lutego 2106 r. */
#ifndef KALENDARZ_H
#define KALENDARZ_H
#include <stdint.h>

typedef struct {
    uint16_t rok;                       /* 1970..2106 */
    uint8_t miesiac;                    /* 1..12 */
    uint8_t dzien;                      /* 1..31 */
    uint8_t godzina;                    /* 0..23 */
    uint8_t minuta;                     /* 0..59 */
    uint8_t sekunda;                    /* 0..59 */
} data_t;

#define SEKUND_W_DOBIE  86400UL

/* --- kod BCD (-> 10.1): dwie cyfry dziesiętne w jednym bajcie -------------------------------- */

static inline uint8_t bcd_na_bin(uint8_t bcd)
{
    return (uint8_t)((bcd >> 4) * 10U + (bcd & 0x0FU));
}

static inline uint8_t bin_na_bcd(uint8_t x)             /* x = 0..99 */
{
    return (uint8_t)(((x / 10U) << 4) | (x % 10U));
}

/* --- kalendarz gregoriański ------------------------------------------------------------------ */

/* Rok przestępny: podzielny przez 4, ale nie przez 100 – chyba że przez 400 */
static inline uint8_t rok_przestepny(uint16_t rok)
{
    if (rok % 4U != 0) {
        return 0;
    }
    if (rok % 100U != 0) {
        return 1;
    }
    return (uint8_t)(rok % 400U == 0);
}

/* Ile lat przestępnych jest wśród lat 1..rok */
static inline uint16_t przestepnych_do(uint16_t rok)
{
    return (uint16_t)(rok / 4U - rok / 100U + rok / 400U);
}

static inline uint8_t dni_w_miesiacu(uint16_t rok, uint8_t miesiac)
{
    static const uint8_t dni[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    if (miesiac == 2 && rok_przestepny(rok)) {
        return 29;
    }
    return dni[miesiac - 1U];
}

/* Numer dnia: liczba dni od 1 stycznia 1970 r. Mieści się w 16 bitach do roku 2149. */
static inline uint16_t data_na_dni(uint16_t rok, uint8_t miesiac, uint8_t dzien)
{
    /* ile dni roku zwykłego mija przed pierwszym dniem miesiąca */
    static const uint16_t przed[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    uint16_t dni;

    dni = (uint16_t)((rok - 1970U) * 365U);
    dni = (uint16_t)(dni + przestepnych_do((uint16_t)(rok - 1U)) - 477U);   /* 477: do roku 1969 */
    dni = (uint16_t)(dni + przed[miesiac - 1U] + dzien - 1U);
    if (miesiac > 2 && rok_przestepny(rok)) {
        dni++;                          /* 29 lutego już minął */
    }
    return dni;
}

/* Dzień tygodnia z numeru dnia: 0 – niedziela, 1 – poniedziałek, ..., 6 – sobota.
   1 stycznia 1970 r. był czwartkiem, stąd przesunięcie o 4. */
static inline uint8_t dzien_tygodnia(uint16_t dni)
{
    return (uint8_t)((dni + 4U) % 7U);
}

/* --- data <-> licznik sekund ----------------------------------------------------------------- */

static inline uint32_t data_na_sekundy(const data_t *d)
{
    uint32_t t = (uint32_t)data_na_dni(d->rok, d->miesiac, d->dzien) * SEKUND_W_DOBIE;

    t += (uint32_t)d->godzina * 3600UL;
    t += (uint16_t)(d->minuta * 60U + d->sekunda);
    return t;
}

/* Zwraca numer dnia (przydaje się do dnia tygodnia) */
static inline uint16_t sekundy_na_date(uint32_t t, data_t *d)
{
    uint16_t dni = (uint16_t)(t / SEKUND_W_DOBIE);      /* jedyne dzielenia 32-bitowe */
    uint32_t w_dobie = t % SEKUND_W_DOBIE;
    uint16_t reszta, ile, wynik = dni;

    d->godzina = (uint8_t)(w_dobie / 3600UL);
    reszta = (uint16_t)(w_dobie % 3600UL);              /* dalej wystarcza 16 bitów */
    d->minuta = (uint8_t)(reszta / 60U);
    d->sekunda = (uint8_t)(reszta % 60U);

    d->rok = 1970;
    for (;;) {                                          /* odejmuj całe lata */
        ile = rok_przestepny(d->rok) ? 366U : 365U;
        if (dni < ile) {
            break;
        }
        dni = (uint16_t)(dni - ile);
        d->rok++;
    }
    d->miesiac = 1;
    for (;;) {                                          /* odejmuj całe miesiące */
        ile = dni_w_miesiacu(d->rok, d->miesiac);
        if (dni < ile) {
            break;
        }
        dni = (uint16_t)(dni - ile);
        d->miesiac++;
    }
    d->dzien = (uint8_t)(dni + 1U);
    return wynik;
}

#endif
