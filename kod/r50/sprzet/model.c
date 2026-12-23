/* Rozdział 50.5: warstwa sprzętowa bez sprzętu. Grzałkę z blokiem zastępuje model
   z rozdziału 46 (obiekt.h), termistor z dzielnikiem – tablica odwrotna, a przetwornik –
   obcięcie do 10 bitów z dodanym szumem i przydźwiękiem sieci. Wszystko w liczbach całkowitych,
   więc wynik jest taki sam na każdym układzie.
   Czas modelu wyznacza liczba pomiarów: sprzet_adc_q15() jest wywoływana co 1 ms. */
#include <stdint.h>
#include "sprzet.h"
#include "model.h"
#include "przeliczenia.h"
#include "tablica.h"
#include "ntc_q15.h"
#include "obiekt.h"

#define MODEL_ADC_BITY  10U
#define MODEL_OTOCZENIE 2500            /* 25,00 st. C */

static obiekt_t grzalka;
static int16_t moc;                     /* ostatnie wypełnienie, Q15 */
static int16_t temperatura;             /* prawdziwa temperatura czujnika */
static int16_t kod_idealny;             /* kod Q15 bez szumu i kwantyzacji */
static uint16_t ms;                     /* milisekundy w kroku modelu */
static uint8_t polokres;                /* licznik do 10 ms: połowa okresu sieci 50 Hz */
static uint8_t znak_sieci;
static uint8_t odlaczony;
static uint8_t pierwszy;
static uint16_t szum_stan;

static int16_t szum(void)               /* -8 ... +8, średnio zero (generator -> 44.1) */
{
    szum_stan ^= (uint16_t)(szum_stan << 7);
    szum_stan ^= (uint16_t)(szum_stan >> 9);
    szum_stan ^= (uint16_t)(szum_stan << 8);
    return (int16_t)((int16_t)(szum_stan & 0x0FU) - 8 + (int16_t)((szum_stan >> 8) & 1U));
}

static void nowa_temperatura(int16_t t)
{
    temperatura = t;
    kod_idealny = interp_punkty(ntc_q15_wezel_temp, ntc_q15_wezel_kod, NTC_Q15_WEZLOW, t);
}

void sprzet_init(void)
{
    obiekt_init(&grzalka, MODEL_OTOCZENIE);
    moc = 0;
    ms = 0;
    polokres = 0;
    znak_sieci = 0;
    odlaczony = 0;
    pierwszy = 1;
    szum_stan = 12345U;
    nowa_temperatura(MODEL_OTOCZENIE);
}

uint16_t sprzet_adc_q15(void)
{
    int16_t kod;

    if (pierwszy) {
        pierwszy = 0;                   /* pomiar początkowy nie przesuwa czasu modelu */
    } else {
        if (ms >= OB_KROK_MS) {         /* minęło 0,5 s: krok modelu grzałki z ostatnią mocą */
            ms = 0;
            nowa_temperatura(obiekt_krok(&grzalka, moc));
        }
        ms++;
        if (++polokres >= 10U) {
            polokres = 0;
            znak_sieci ^= 1U;
        }
    }
    if (odlaczony) {
        kod = 32767;                    /* rezystor dzielnika ciągnie wejście do U_ref */
    } else {
        kod = (int16_t)(kod_idealny + 6 * szum());              /* szum: do 1,5 kroku ADC */
        kod = (int16_t)(kod + (znak_sieci ? 64 : -64));         /* przydźwięk: 2 kroki ADC */
        if (kod < 0) {
            kod = 0;
        }
    }
    /* przetwornik 10-bitowy: zostaje 10 starszych bitów */
    return adc_na_q15((uint16_t)kod >> (15U - MODEL_ADC_BITY), MODEL_ADC_BITY);
}

void sprzet_grzalka_q15(uint16_t wypelnienie)
{
    moc = (int16_t)wypelnienie;
}

void model_zaklocenie(int16_t ochlodzenie)
{
    grzalka.zaklocenie = ochlodzenie;
}

void model_przerwa(uint8_t stan)
{
    odlaczony = stan;
}

int16_t model_temperatura(void)
{
    return temperatura;
}
