/* Rozdział 50.5: próba całego termostatu w czasie wirtualnym. Pętla wykonuje milisekundę
   po milisekundzie bez czekania, a sprzęt zastępuje sprzet/model.c. Warstwa obliczeniowa
   jest ta sama, co w termostat.c. Scenariusz:
       0 s    nastawa 60 st. C, blok ma 25 st. C
       90 s   włącza się wentylator (zakłócenie)
       150 s  ktoś wyjmuje czujnik, po 3 s wkłada go z powrotem
       180 s  nastawa 45 st. C
   Wydruk: ramka co RAPORT_S sekund i przy każdej zmianie stanu. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "sprzet.h"
#include "model.h"
#include "termostat.h"
#include "ramka.h"

#ifndef CZAS_S
#define CZAS_S      300U                /* długość próby */
#endif
#ifndef RAPORT_S
#define RAPORT_S    10U
#endif

static const int16_t zadana_start = 6000;    /* stała w pamięci, nie w wywołaniu (-> 45.9) */
static const int16_t zadana_druga = 4500;
static termostat_t termostat;
static char ramka[RAMKA_MAX];

static void raport(uint16_t sekundy)
{
    (void)ramka_zloz(ramka, sekundy, termostat.zadana, termostat.temp,
                     (uint16_t)termostat.moc, termostat.stan);
    wyslij_tekst(ramka);
}

int main(void)
{
    uint16_t sekundy = 0, ms = 0;
    uint8_t stan_poprz = T_PRACA, do_raportu = 0;
    int16_t blad, blad_max = 0, prawda;

    start_init();
    sprzet_init();
    termostat_init(&termostat, zadana_start, sprzet_adc_q15());
    raport(0);
    while (sekundy < CZAS_S) {
        prawda = model_temperatura();   /* temperatura modelu z kończącego się okresu */
        if (termostat_ms(&termostat, sprzet_adc_q15())) {
            sprzet_grzalka_q15((uint16_t)termostat.moc);
            if (termostat.stan == T_PRACA && termostat.czujnik == T_CZ_DOBRY) {
                blad = (int16_t)(termostat.temp - prawda);
                if (blad < 0) {
                    blad = (int16_t)-blad;
                }
                if (blad > blad_max) {
                    blad_max = blad;    /* największa różnica: pomiar a prawda modelu */
                }
            }
        }
        if (++ms < 1000U) {
            continue;
        }
        ms = 0;
        sekundy++;
        if (sekundy == 90U) {
            model_zaklocenie(1500);     /* wentylator: jakby 15 st. C mniej */
        } else if (sekundy == 150U) {
            model_przerwa(1);
        } else if (sekundy == 153U) {
            model_przerwa(0);
        } else if (sekundy == 180U) {
            termostat_zadaj(&termostat, zadana_druga);
        }
        if (++do_raportu >= RAPORT_S) {
            do_raportu = 0;
            raport(sekundy);
        } else if (termostat.stan != stan_poprz) {
            raport(sekundy);            /* zmiana stanu: raport poza kolejnością */
        }
        stan_poprz = termostat.stan;
    }
    wyslij_tekst("najwieksza roznica pomiaru i modelu [0,01 st.]:");
    liczba((uint16_t)blad_max);
    wyslij_tekst("\r\nkoniec\r\n");
    while (1) {
    }
}
