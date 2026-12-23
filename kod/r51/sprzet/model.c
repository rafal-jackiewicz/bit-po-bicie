/* Rozdział 51.5: warstwa sprzętowa bez sprzętu. Generator wytwarza zbocza o zadanym okresie,
   licznik zboczy je liczy, a licznik czasu podaje ich chwile – wszystko w liczbach
   całkowitych, więc wynik jest taki sam na każdym układzie.
   Czas modelu wyznacza wyświetlacz: sprzet_segmenty() jest wywoływana co 1 ms.
   Model jest idealny: nie ma w nim opóźnień wejścia w przerwanie ani drgań zboczy. */
#include <stdint.h>
#include "pamiec.h"
#include "sprzet.h"
#include "model.h"

#define ZLICZEN_NA_MS   2000U           /* licznik czasu 2 MHz */

static uint32_t teraz;                  /* czas modelu w zliczeniach: koniec bieżącej milisekundy */
static uint32_t zb_czas;                /* chwila następnego zbocza: część całkowita */
static uint8_t zb_ulamek;               /* i ułamkowa, w 1/256 zliczenia */
static uint32_t okres_q8;               /* okres sygnału w 1/256 zliczenia; 0 = brak sygnału */
static uint16_t zbocza;                 /* licznik zboczy */
static uint8_t przechwyt_wl;

/* Plan próby: od której sekundy jaki okres. */
typedef struct {
    uint8_t sekunda;
    uint32_t okres_q8;
} etap_t;

static const W_FLASH etap_t plan[] = {
    {  0, 10240000UL },     /* 50 Hz */
    {  3, 640000000UL },    /* 0,8 Hz */
    {  9, 1163636UL },      /* 440,000 14 Hz */
    { 12, 512020UL },       /* 999,961 Hz: na wyświetlaczu już 1.000 kHz */
    { 15, 341333UL },       /* 1500,001 5 Hz: metoda zostaje */
    { 18, 204800UL },       /* 2500 Hz: przejście na bramkę */
    { 21, 341333UL },       /* 1500 Hz: bramka zostaje (histereza) */
    { 24, 15625UL },        /* 32 768 Hz */
    { 27, 512UL },          /* 1 MHz */
    { 30, 142UL },          /* 3 605 633,8 Hz */
    { 33, 10240000UL },     /* 50 Hz: powrót do pomiaru okresu */
    { 37, 512UL },          /* 1 MHz znienacka: zadławienie */
    { 40, 0UL },            /* brak sygnału */
    { 45, 10240000UL },     /* 50 Hz */
    { 48, 0UL }             /* koniec próby */
};
#define ETAPOW  (sizeof(plan) / sizeof(plan[0]))

static uint8_t etap;
static uint16_t ms_sekundy;
static uint8_t sekundy;

void model_sygnal(uint32_t okres)
{
    okres_q8 = okres;
    zb_czas = teraz + (okres >> 8);     /* pierwsze zbocze po jednym okresie */
    zb_ulamek = (uint8_t)okres;
}

static void model_plan_krok(void)       /* jedna milisekunda planu próby */
{
    if (ms_sekundy == 0 && etap < ETAPOW && plan[etap].sekunda == sekundy) {
        model_sygnal(plan[etap].okres_q8);
        etap++;
    }
    if (++ms_sekundy >= 1000U) {
        ms_sekundy = 0;
        sekundy++;
    }
}

uint8_t model_koniec(void)
{
    return (uint8_t)(etap >= ETAPOW);
}

static void model_ms(void)              /* jedna milisekunda sygnału */
{
    uint32_t d, n, s;

    teraz += ZLICZEN_NA_MS;
    while (okres_q8 != 0 && (int32_t)(zb_czas - teraz) < 0) {
        if (przechwyt_wl) {             /* każde zbocze osobno: sprzęt zgłasza przerwanie */
            zbocza++;
            miernik_zbocze((uint16_t)zb_czas);
            n = 1;
        } else {                        /* wszystkie zbocza tej milisekundy naraz */
            d = ((teraz - zb_czas) << 8) - zb_ulamek;
            n = (d - 1U) / okres_q8 + 1U;
            zbocza = (uint16_t)(zbocza + n);
        }
        s = n * okres_q8 + zb_ulamek;
        zb_czas += s >> 8;
        zb_ulamek = (uint8_t)s;
    }
}

void sprzet_init(void)
{
    teraz = 0;
    zbocza = 0;
    okres_q8 = 0;
    przechwyt_wl = 0;
    etap = 0;
    ms_sekundy = 0;
    sekundy = 0;
}

uint16_t sprzet_licznik_zboczy(void)
{
    return zbocza;
}

uint16_t sprzet_licznik_czasu(void)
{
    return (uint16_t)teraz;
}

void sprzet_przechwyt(uint8_t wlacz)
{
    przechwyt_wl = wlacz;
}

void sprzet_segmenty(uint8_t kod)
{
    (void)kod;
    model_plan_krok();
    model_ms();
}

void sprzet_cyfra(uint8_t maska)
{
    (void)maska;
}

void sprzet_przedrostek(uint8_t p)
{
    (void)p;
}
