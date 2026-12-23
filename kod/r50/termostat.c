/* Rozdział 50: termostat – program główny, ten sam dla czterech rodzin.
   Sprzęt jest za interfejsem sprzet.h (50.3), rachunki w termostat.h (50.4), raport w ramka.h
   (50.7). Tutaj zostaje tylko rozkład zajęć: co 1 ms pomiar i filtr, co 0,5 s regulator,
   co 1 s ramka, co 2 ms jeden znak ramki do UART-u.

   Zbudowany z sprzet/model.c i z -DPROBA_S=6 pracuje sześć sekund na modelu grzałki,
   po czym wypisuje największą zaległość pętli i kończy. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "tyk.h"
#include "sekcja.h"
#include "sprzet.h"
#include "termostat.h"
#include "ramka.h"

#define ZADANA          6000            /* 60,00 st. C */
#define RAMKA_CO_MS     1000U
#define ZNAK_CO_MS      2U              /* znak przy 9600 b/s trwa 1,04 ms (-> 33.2) */

static volatile uint8_t tyki;           /* licznik przerwań 1 ms; jeden bajt: odczyt atomowy */

void tyk_przerwanie(void)               /* wykonuje się w przerwaniu, co 1 ms */
{
    tyki++;
}

static const int16_t zadana_start = ZADANA;    /* stała w pamięci, nie w wywołaniu (-> 45.9) */
static termostat_t termostat;
static char ramka[RAMKA_MAX];
static uint8_t do_wyslania, wyslane;    /* długość ramki i liczba znaków już nadanych */
static uint16_t ms_ramki, sekundy;
static uint8_t ms_znaku;
static uint8_t zaleglosc_max;

/* Wszystko, co program robi w jednej milisekundzie. Żaden krok nie czeka (-> 49.8). */
static void krok_ms(void)
{
    if (termostat_ms(&termostat, sprzet_adc_q15())) {
        sprzet_grzalka_q15((uint16_t)termostat.moc);
        pokaz_bajt((uint8_t)(1U << termostat.stan));    /* diody: który stan */
    }
    if (++ms_ramki >= RAMKA_CO_MS) {
        ms_ramki = 0;
        sekundy++;
        do_wyslania = ramka_zloz(ramka, sekundy, termostat.zadana, termostat.temp,
                                 (uint16_t)termostat.moc, termostat.stan);
        wyslane = 0;
    }
    if (++ms_znaku >= ZNAK_CO_MS) {     /* nadawanie po jednym znaku: UART nie blokuje pętli */
        ms_znaku = 0;
        if (wyslane < do_wyslania) {
            wyslij_znak(ramka[wyslane++]);
        }
    }
}

int main(void)
{
    uint8_t obsluzone = 0, zaleglosc;

    start_init();
    sprzet_init();                      /* grzałka wyłączona, zanim cokolwiek policzymy */
    termostat_init(&termostat, zadana_start, sprzet_adc_q15());
    tyk_init();
    PRZERWANIA_WLACZ();

#ifdef PROBA_S
    while (sekundy < PROBA_S || wyslane < do_wyslania) {
#else
    while (1) {
#endif
        zaleglosc = (uint8_t)(tyki - obsluzone);        /* różnica modulo 256 (-> 16.5) */
        if (zaleglosc == 0) {
            continue;                   /* nic nowego: czekamy na następne tyknięcie */
        }
        if (zaleglosc > zaleglosc_max) {
            zaleglosc_max = zaleglosc;  /* ile tyknięć naraz czekało na obsługę */
        }
        obsluzone++;                    /* jedno tyknięcie, jeden krok (-> 49.8) */
        krok_ms();
    }
#ifdef PROBA_S
    sprzet_grzalka_q15(0);
    wyslij_tekst("najwieksza zaleglosc petli [ms]:");
    liczba(zaleglosc_max);
    wyslij_tekst("\r\nkoniec\r\n");
    while (1) {
    }
#endif
}
