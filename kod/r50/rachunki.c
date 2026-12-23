/* Rozdział 50.2-50.4 i 50.7: rachunki projektowe termostatu policzone tym samym kodem,
   który pracuje w urządzeniu. Bez sprzętu i bez modelu: same przeliczenia. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "przeliczenia.h"
#include "termostat.h"
#include "ramka.h"

static const uint16_t KODY10[] = { 0, 1, 512, 1023 };
static const uint16_t KODY12[] = { 0, 1, 2048, 4095 };
/* kody Q15 dla 25, 40, 60 i 80 st. C (z programu pc/ntc_q15.py) */
static const uint16_t KODY_T[] = { 16384, 11393, 6533, 3657 };
static const uint16_t MOCE[] = { 0, 8, 9, 16, 17, 8192, 16384, 32751, 32767 };
static const uint16_t KODY_AWARII[] = { 100, 255, 256, 16384, 32512, 32513, 0xFFFF };

static regulator_t reg;
static wykl_t filtr;
static char ramka[RAMKA_MAX];
static const uint16_t moc_wzorcowa = 13500;      /* 41,2% w Q15 */

static void setne(int16_t x)
{
    wyslij_tekst("  ");
    wyslij_setne(x);
}

int main(void)
{
    uint8_t i, dobra;
    uint16_t n, kod;
    int16_t y, y_min, y_max;

    start_init();

    wyslij_tekst("kod przetwornika -> Q15 (kolumny: kod, Q15)\r\n  10 bitow:");
    for (i = 0; i < 4U; i++) {
        liczba(KODY10[i]);
        liczba(adc_na_q15(KODY10[i], 10));
        wyslij_tekst(i < 3U ? ";" : "\r\n");
    }
    wyslij_tekst("  12 bitow:");
    for (i = 0; i < 4U; i++) {
        liczba(KODY12[i]);
        liczba(adc_na_q15(KODY12[i], 12));
        wyslij_tekst(i < 3U ? ";" : "\r\n");
    }

    wyslij_tekst("kod Q15 -> temperatura; kolumny: kod, temperatura,\r\n");
    wyslij_tekst("    zmiana o jeden kod 10-bitowy (32), zmiana o jeden kod 12-bitowy (8)\r\n");
    for (i = 0; i < 4U; i++) {
        kod = KODY_T[i];
        y = termostat_temp(kod);
        liczba(kod);
        setne(y);
        setne((int16_t)(termostat_temp((uint16_t)(kod - 32U)) - y));
        setne((int16_t)(termostat_temp((uint16_t)(kod - 8U)) - y));
        nowy_wiersz();
    }

    wyslij_tekst("stan czujnika (0 dobry, 1 zwarcie, 2 przerwa, 3 blad ADC); kolumny: kod, stan\r\n ");
    for (i = 0; i < 7U; i++) {
        kod = KODY_AWARII[i];
        liczba(kod);
        liczba(termostat_czujnik(kod, (uint8_t)(kod == T_ADC_BLAD)));
        wyslij_tekst(i < 6U ? ";" : "\r\n");
    }

    pid_init(&reg, 0, 0, 0, 2500);
    dobra = pid_nastawy(&reg, T_KP_Q8, T_TI_MS, T_TD_MS, T_OKRES_MS);
    wyslij_tekst("nastawy regulatora: kp (Q8.8), ki (Q4.12), kd (Q12.4), mieszcza sie:");
    liczba((uint16_t)reg.kp);
    liczba((uint16_t)reg.ki);
    liczba((uint16_t)reg.kd);
    liczba(dobra);
    nowy_wiersz();

    wyslij_tekst("moc Q15 -> nastawa PWM; kolumny: moc, okres 1000, okres 2000, promile\r\n");
    for (i = 0; i < 9U; i++) {
        liczba(MOCE[i]);
        liczba(q15_na_nastawe(MOCE[i], 1000));
        liczba(q15_na_nastawe(MOCE[i], 2000));
        liczba(q15_na_promile(MOCE[i]));
        nowy_wiersz();
    }

    /* Filtr: skok kodu z 16384 (25 st.) na 6533 (60 st.). Po ilu milisekundach wyjście
       różni się od nowej wartości o mniej niż jeden krok 10-bitowy (32)? */
    wykl_init(&filtr, T_FILTR_K, 16384);
    n = 0;
    do {
        y = wykl_krok(&filtr, 6533);
        n++;
    } while (y - 6533 >= 32);
    wyslij_tekst("filtr, skok 16384 -> 6533: do 32 kodow od celu po [ms]");
    liczba(n);
    nowy_wiersz();

    /* Filtr: przydźwięk 50 Hz jako prostokąt +-64 wokół 16384, półokres 10 ms.
       Rozpiętość wyjścia w drugiej sekundzie, gdy stan jest ustalony. */
    wykl_init(&filtr, T_FILTR_K, 16384);
    y_min = 32767;
    y_max = 0;
    for (n = 0; n < 2000U; n++) {
        y = wykl_krok(&filtr, (int16_t)(((n / 10U) & 1U) ? 16384 + 64 : 16384 - 64));
        if (n >= 1000U) {
            if (y < y_min) {
                y_min = y;
            }
            if (y > y_max) {
                y_max = y;
            }
        }
    }
    wyslij_tekst("filtr, przydzwiek +-64: wyjscie od");
    liczba((uint16_t)y_min);
    wyslij_tekst(" do");
    liczba((uint16_t)y_max);
    nowy_wiersz();

    n = ramka_zloz(ramka, 125, 6000, 5987, moc_wzorcowa, T_PRACA);
    wyslij_tekst("ramka (znakow:");
    liczba(n);
    wyslij_tekst("): ");
    wyslij_tekst(ramka);
    wyslij_tekst("  kontrola CRC:");
    liczba(ramka_dobra(ramka));
    ramka[11] = '6';                    /* 5987 -> 6987: jeden zmieniony znak */
    wyslij_tekst("; po zmianie jednego znaku:");
    liczba(ramka_dobra(ramka));
    ramka[11] = '8';                    /* 5987 -> 8957: dwie cyfry zamienione miejscami */
    ramka[13] = '5';
    wyslij_tekst("; po zamianie dwoch cyfr:");
    liczba(ramka_dobra(ramka));
    wyslij_tekst("\r\nkoniec\r\n");
    while (1) {
    }
}
