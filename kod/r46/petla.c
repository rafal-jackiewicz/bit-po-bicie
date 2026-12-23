/* Rozdział 46.8 i 46.9: pętla regulacji taktowana przerwaniem timera.
   Przerwanie co 1 ms odlicza okres próbkowania i ustawia flagę; regulator liczy pętla główna.
   Żeby próba trwała krótko, okres wynosi tu 10 ms zamiast 500 ms, a grzałkę zastępuje model. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "sekcja.h"
#include "tyk.h"
#include "pid.h"
#include "obiekt.h"

#define OKRES_MS    10U                 /* okres próbkowania regulatora */
#define KROKOW      100U
#define ZADANA      6000                /* 60,00 st. C */

static volatile uint8_t czas_na_krok;   /* flaga: minął okres próbkowania (-> 17.8) */
static volatile uint8_t spoznienia;     /* ile razy pętla główna nie zdążyła na czas */

void tyk_przerwanie(void)               /* wykonuje się w przerwaniu, co 1 ms */
{
    static uint8_t licznik;

    if (++licznik >= OKRES_MS) {
        licznik = 0;
        if (czas_na_krok) {
            spoznienia++;               /* poprzedni krok jeszcze nie został obsłużony */
        }
        czas_na_krok = 1;
    }
}

/* Nastawy z podrozdziału 46.9: Kp = 45 (w Q8.8), Ti = 35 s, Td = 5 s */
static const int16_t nastawa_kp = 11520;
static const uint32_t nastawa_ti = 35000UL, nastawa_td = 5000UL;

static regulator_t reg;
static obiekt_t grzalka;

/* Te dwie funkcje zastępują sprzęt. W prawdziwym urządzeniu pierwsza czyta przetwornik ADC
   i przelicza kod na temperaturę (-> 43.6), druga wpisuje wypełnienie do rejestru PWM (-> 32.6). */
static int16_t temperatura = 2500;

static int16_t czytaj_temperature(void)
{
    return temperatura;
}

static void ustaw_grzanie(int16_t wypelnienie_q15)
{
    temperatura = obiekt_krok(&grzalka, wypelnienie_q15);
}

int main(void)
{
    uint16_t krok = 0;
    int16_t y = 0, u = 0;
    uint8_t ile_spoznien;

    start_init();
    obiekt_init(&grzalka, 2500);
    pid_init(&reg, 0, 0, 0, czytaj_temperature());
    pid_nastawy(&reg, nastawa_kp, nastawa_ti, nastawa_td, 500);     /* T = 0,5 s */
    reg.d_k = 2;
    tyk_init();
    PRZERWANIA_WLACZ();

    while (krok < KROKOW) {
        if (czas_na_krok) {             /* jeden bajt: odczyt i zapis są atomowe (-> 17.3) */
            czas_na_krok = 0;
            y = czytaj_temperature();           /* 1. pomiar */
            u = pid_krok(&reg, ZADANA, y);      /* 2. regulator */
            ustaw_grzanie(u);                   /* 3. wyjście */
            krok++;
        }
        /* tutaj reszta programu: klawiatura, wyświetlacz, transmisja */
    }
    ile_spoznien = spoznienia;          /* odczyt przed wydrukiem: wydruk trwa wiele okresów */
    wyslij_tekst("krokow: ");
    wyslij_liczbe(krok);
    wyslij_tekst(", temperatura: ");
    wyslij_liczbe((uint16_t)y);
    wyslij_tekst(", wyjscie: ");
    wyslij_liczbe((uint16_t)u);
    wyslij_tekst(", spoznien: ");
    wyslij_liczbe(ile_spoznien);
    wyslij_tekst("\r\nkoniec\r\n");
    while (1) {
    }
}
