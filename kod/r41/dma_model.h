/* Rozdział 41.1–41.4: kanał DMA jako licznik i wskaźnik – model w zwykłym C oraz rachunki
   na pozycji w buforze kołowym. Bez sprzętu. */
#ifndef DMA_MODEL_H
#define DMA_MODEL_H
#include <stdint.h>

#define DMA_POLOWA  1U                  /* zdarzenie: zapełniona pierwsza połowa bufora (HT) */
#define DMA_KONIEC  2U                  /* zdarzenie: zapełniony cały bufor (TC) */

typedef struct {
    uint8_t *bufor;                     /* adres w pamięci (rejestr CMAR) */
    uint16_t rozmiar;                   /* liczba elementów wpisana do licznika na początku */
    uint16_t licznik;                   /* ile elementów zostało (rejestr CNDTR) */
    uint8_t kolowy;                     /* 1: po dojściu do zera licznik wraca do 'rozmiar' */
    uint8_t wlaczony;
} dma_t;

static inline void dma_start(dma_t *d, uint8_t *bufor, uint16_t rozmiar, uint8_t kolowy)
{
    d->bufor = bufor;
    d->rozmiar = rozmiar;
    d->licznik = rozmiar;
    d->kolowy = kolowy;
    d->wlaczony = 1;
}

/* Jedno żądanie układu peryferyjnego: przenieś jeden element i zmniejsz licznik.
   Zwraca zdarzenie, które w sprzęcie zgłosiłoby przerwanie, albo 0. */
static inline uint8_t dma_zadanie(dma_t *d, uint8_t dana)
{
    if (!d->wlaczony) {
        return 0;                       /* kanał skończył: żądanie przepada */
    }
    d->bufor[d->rozmiar - d->licznik] = dana;       /* pozycja = rozmiar - licznik */
    d->licznik--;
    if (d->licznik == d->rozmiar / 2U) {
        return DMA_POLOWA;
    }
    if (d->licznik == 0) {
        if (d->kolowy) {
            d->licznik = d->rozmiar;    /* tryb kołowy: od początku, bez udziału programu */
        } else {
            d->wlaczony = 0;
        }
        return DMA_KONIEC;
    }
    return 0;
}

/* --- strona programu: co nowego jest w buforze kołowym -------------------------------------- */

/* Pozycja zapisu DMA wyliczona z licznika pozostałych elementów */
static inline uint16_t dma_pozycja(uint16_t rozmiar, uint16_t licznik)
{
    return (uint16_t)(rozmiar - licznik);
}

/* Ile elementów przybyło od pozycji 'odczyt'. Rozmiar musi być potęgą dwójki (-> 16.4). */
static inline uint16_t dma_nowych(uint16_t rozmiar, uint16_t licznik, uint16_t odczyt)
{
    return (uint16_t)((dma_pozycja(rozmiar, licznik) - odczyt) & (rozmiar - 1U));
}

/* --- ADC z DMA: rachunek przepustowości (-> 36) ---------------------------------------------- */

/* Częstotliwość próbkowania ADC w STM32F103: jedna konwersja trwa (t_prob + 12,5) taktu.
   Czas próbkowania podajemy w połówkach taktu: 3 to 1,5 taktu, 479 to 239,5 taktu. */
static inline uint32_t adc_fs(uint32_t f_adc, uint16_t probkowanie_x2)
{
    return (2UL * f_adc) / (probkowanie_x2 + 25UL);
}

/* Najmniejszy bufor (potęga dwójki), którego połowa zapełnia się nie szybciej niż co okres_ms */
static inline uint16_t adc_bufor(uint32_t fs, uint16_t okres_ms)
{
    uint32_t trzeba = 2UL * ((fs * okres_ms + 999UL) / 1000UL);
    uint16_t n = 2;

    while (n < trzeba && n < 32768U) {
        n = (uint16_t)(n << 1);
    }
    return n;
}

#endif
