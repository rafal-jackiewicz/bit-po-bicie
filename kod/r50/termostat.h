/* Rozdział 50.4: warstwa obliczeniowa termostatu. Ten sam plik dla wszystkich rodzin:
   nie ma w nim ani jednego rejestru. Wejście: kod czujnika w Q15 co 1 ms.
   Wyjście: moc grzałki w Q15 co 0,5 s.

       kod Q15 -> filtr wykładniczy -> tablica NTC -> automat stanu -> PID -> moc Q15

   Klocki pochodzą z wcześniejszych rozdziałów: filtr (44.5), tablica z interpolacją (43.5),
   regulator PID (46.5-46.7), automat (49.1). */
#ifndef TERMOSTAT_H
#define TERMOSTAT_H
#include <stdint.h>
#include "tablica.h"            /* rozdział 43: interp_rowno */
#include "filtry.h"             /* rozdział 44: wykl_t */
#include "pid.h"                /* rozdział 46: regulator_t */
#include "ntc_q15.h"

#define T_OKRES_MS      500U    /* okres regulacji */
#define T_FILTR_K       6U      /* filtr: stała czasowa 2^6 próbek = 64 ms */
#define T_KP_Q8         11520   /* nastawy z 46.9: Kp = 45 w Q8.8 */
#define T_TI_MS         35000UL /* Ti = 35 s */
#define T_TD_MS         5000UL  /* Td = 5 s */
#define T_D_K           2U      /* filtr członu D: 4 próbki */

#define T_ZADANA_MIN    3000    /* zakres nastawy: 30,00 ... 80,00 st. C */
#define T_ZADANA_MAX    8000
#define T_ALARM         9500    /* od 95,00 st. C: przegrzanie, grzałka wyłączona */
#define T_POWROT        8500    /* poniżej 85,00 st. C: koniec przegrzania */
#define T_KOD_ZWARCIE   256U    /* kod poniżej: termistor zwarty (około 190 st. C) */
#define T_KOD_PRZERWA   32512U  /* kod powyżej: termistor odłączony (około -59 st. C) */
#define T_DOBRYCH       4U      /* tyle dobrych odczytów z rzędu kończy awarię czujnika */
#define T_ADC_BLAD      0xFFFFU /* taki kod oznacza, że przetwornik nie odpowiedział */

/* Nastawy jako stałe w pamięci, nie jako liczby wpisane w wywołanie: SDCC wstawia funkcje
   inline w miejsce wywołania i przy stałych argumentach ostrzega o martwym kodzie (-> 45.9). */
static const int16_t t_kp_q8 = T_KP_Q8;
static const uint32_t t_ti_ms = T_TI_MS, t_td_ms = T_TD_MS;
static const uint16_t t_okres_ms = T_OKRES_MS;

enum { T_PRACA, T_CZUJNIK, T_PRZEGRZANIE };             /* stany automatu */
enum { T_CZ_DOBRY, T_CZ_ZWARCIE, T_CZ_PRZERWA, T_CZ_ADC };  /* stan czujnika */

typedef struct {
    wykl_t filtr;               /* filtr kodu czujnika */
    regulator_t reg;
    int16_t zadana;             /* temperatura zadana, 0,01 st. C */
    int16_t temp;               /* ostatnia temperatura, 0,01 st. C */
    int16_t moc;                /* moc grzałki, Q15 */
    uint16_t ms;                /* licznik milisekund w okresie regulacji */
    uint8_t stan;               /* T_PRACA, T_CZUJNIK, T_PRZEGRZANIE */
    uint8_t czujnik;            /* T_CZ_... z ostatniego kroku */
    uint8_t dobrych;            /* licznik dobrych odczytów w stanie T_CZUJNIK */
    uint8_t blad_adc;           /* w tym okresie przetwornik choć raz nie odpowiedział */
} termostat_t;

/* Kod Q15 po filtrze -> temperatura w setnych częściach stopnia. */
static inline int16_t termostat_temp(uint16_t kod)
{
    return interp_rowno(ntc_q15_temp, NTC_Q15_PUNKTOW, NTC_Q15_KOD0, NTC_Q15_PRZES, (int16_t)kod);
}

static inline uint8_t termostat_czujnik(uint16_t kod, uint8_t blad_adc)
{
    if (blad_adc) {
        return T_CZ_ADC;
    }
    if (kod < T_KOD_ZWARCIE) {
        return T_CZ_ZWARCIE;
    }
    if (kod > T_KOD_PRZERWA) {
        return T_CZ_PRZERWA;
    }
    return T_CZ_DOBRY;
}

static inline void termostat_zadaj(termostat_t *t, int16_t zadana)
{
    t->zadana = (int16_t)pid_ogranicz(zadana, T_ZADANA_MIN, T_ZADANA_MAX);
}

/* Powrót do pracy po awarii: człon D zaczyna od zera, bo różnica pomiarów z czasu postoju
   nic nie znaczy. Całka zostaje: pamięta moc, przy której temperatura była ustalona. */
static inline void termostat_wznow(termostat_t *t)
{
    t->reg.d_stan = 0;
    t->reg.y_poprz = t->temp;
}

/* kod: pierwszy pomiar czujnika, od którego zaczyna filtr. */
static inline void termostat_init(termostat_t *t, int16_t zadana, uint16_t kod)
{
    if (kod == T_ADC_BLAD) {
        kod = 0x4000U;                  /* środek zakresu; błąd i tak wykryje pierwszy krok */
        t->blad_adc = 1;
    } else {
        t->blad_adc = 0;
    }
    wykl_init(&t->filtr, T_FILTR_K, (int16_t)kod);
    t->temp = termostat_temp(kod);
    pid_init(&t->reg, 0, 0, 0, t->temp);
    (void)pid_nastawy(&t->reg, t_kp_q8, t_ti_ms, t_td_ms, t_okres_ms);
    t->reg.d_k = T_D_K;
    termostat_zadaj(t, zadana);
    t->moc = 0;
    t->ms = 0;
    t->stan = T_PRACA;
    t->czujnik = T_CZ_DOBRY;
    t->dobrych = 0;
}

/* Krok regulacji, co T_OKRES_MS: temperatura, automat stanu, regulator. Wynik: moc w Q15. */
static inline int16_t termostat_krok(termostat_t *t)
{
    uint16_t kod = (uint16_t)(t->filtr.stan >> T_FILTR_K);

    t->czujnik = termostat_czujnik(kod, t->blad_adc);
    t->blad_adc = 0;
    if (t->czujnik == T_CZ_DOBRY) {
        t->temp = termostat_temp(kod);
    }

    switch (t->stan) {
    case T_PRACA:
        if (t->czujnik != T_CZ_DOBRY) {
            t->stan = T_CZUJNIK;
            t->dobrych = 0;
        } else if (t->temp >= T_ALARM) {
            t->stan = T_PRZEGRZANIE;
        }
        break;
    case T_CZUJNIK:
        if (t->czujnik != T_CZ_DOBRY) {
            t->dobrych = 0;
        } else if (++t->dobrych >= T_DOBRYCH) {
            t->stan = (uint8_t)((t->temp >= T_ALARM) ? T_PRZEGRZANIE : T_PRACA);
            termostat_wznow(t);
        }
        break;
    default:                            /* T_PRZEGRZANIE */
        if (t->czujnik != T_CZ_DOBRY) {
            t->stan = T_CZUJNIK;
            t->dobrych = 0;
        } else if (t->temp < T_POWROT) {
            t->stan = T_PRACA;
            termostat_wznow(t);
        }
        break;
    }

    if (t->stan == T_PRACA) {
        t->moc = pid_krok(&t->reg, t->zadana, t->temp);
    } else {
        t->moc = 0;                     /* każdy stan poza pracą wyłącza grzałkę */
    }
    return t->moc;
}

/* Wywoływana co 1 ms z nowym kodem czujnika. Zwraca 1, gdy właśnie policzyła nową moc
   (pole moc), czyli co T_OKRES_MS. */
static inline uint8_t termostat_ms(termostat_t *t, uint16_t kod)
{
    if (kod == T_ADC_BLAD) {
        t->blad_adc = 1;                /* próbkę pomijamy, filtr zostaje bez zmian */
    } else {
        (void)wykl_krok(&t->filtr, (int16_t)kod);
    }
    if (++t->ms < T_OKRES_MS) {
        return 0;
    }
    t->ms = 0;
    (void)termostat_krok(t);
    return 1;
}

#endif
