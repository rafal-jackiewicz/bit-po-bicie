/* Rozdział 50.8: ile trwają kroki termostatu. Czas mierzy licznik przerwań 1 ms.
   Każda funkcja ma własne opakowanie (-> 45.9); wariant zerowy to sama pętla z wywołaniem
   pustego opakowania i odejmujemy go od pozostałych. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "sekcja.h"
#include "tyk.h"
#include "przeliczenia.h"
#include "termostat.h"
#include "ramka.h"

static volatile uint16_t milisekundy;

void tyk_przerwanie(void)               /* wykonuje się w przerwaniu, co 1 ms */
{
    milisekundy++;
}

static uint16_t teraz(void)
{
    sekcja_t s;
    uint16_t t;

    SEKCJA_START(s);                    /* 16 bitów na rdzeniu 8-bitowym: atomowo (-> 17.6) */
    t = milisekundy;
    SEKCJA_KONIEC(s);
    return t;
}

static const int16_t zadana_start = 6000;    /* stała w pamięci, nie w wywołaniu (-> 45.9) */
static const uint16_t kod_start = 16384;
static termostat_t termostat;
static char ramka[RAMKA_MAX];
static const uint16_t moc_wzorcowa = 13500;      /* 41,2% w Q15 */

/* Argument: kod czujnika w Q15, od 3000 do 19383 (od 86 do 17 st. C) */
static uint16_t f_pusta(uint16_t kod)
{
    return kod;                         /* nic nie liczy: zostaje sam koszt wywołania */
}

static uint16_t f_adc_filtr(uint16_t kod)       /* praca wykonywana co 1 ms */
{
    return (uint16_t)wykl_krok(&termostat.filtr, (int16_t)adc_na_q15(kod >> 5, 10));
}

static uint16_t f_temperatura(uint16_t kod)
{
    return (uint16_t)termostat_temp(kod);
}

static uint16_t f_pid(uint16_t kod)
{
    return (uint16_t)pid_krok(&termostat.reg, 6000, (int16_t)(kod >> 2));
}

static uint16_t f_krok(uint16_t kod)            /* cały krok regulacji, co 0,5 s */
{
    termostat.filtr.stan = (int32_t)kod << T_FILTR_K;
    (void)termostat_krok(&termostat);
    return (uint16_t)(termostat.temp + termostat.moc);
}

static uint16_t f_nastawa(uint16_t kod)
{
    return q15_na_nastawe(kod, 1000);
}

static uint16_t f_ramka(uint16_t kod)
{
    return ramka_zloz(ramka, kod, 6000, (int16_t)(kod >> 2), kod, T_PRACA);
}

static uint16_t f_kontrola(uint16_t kod)
{
    (void)kod;
    return ramka_dobra(ramka);
}

#define WARIANTOW 8U

static uint16_t licz(uint8_t wariant, uint16_t n)
{
    uint16_t kod = (uint16_t)(3000U + ((n * 7U) & 0x3FFFU));

    switch (wariant) {
    case 0:  return f_pusta(kod);
    case 1:  return f_adc_filtr(kod);
    case 2:  return f_temperatura(kod);
    case 3:  return f_nastawa(kod);
    case 4:  return f_pid(kod);
    case 5:  return f_krok(kod);
    case 6:  return f_ramka(kod);
    default: return f_kontrola(kod);
    }
}

int main(void)
{
    static const char *const nazwy[WARIANTOW] = {
        "pusta petla      ", "adc_na_q15+filtr ", "termostat_temp   ", "q15_na_nastawe   ",
        "pid_krok         ", "termostat_krok   ", "ramka_zloz       ", "ramka_dobra      " };
    /* krótkie funkcje wołamy 20 000 razy, długie 2000 razy */
    static const uint16_t wywolan[WARIANTOW] = { 20000, 20000, 20000, 20000,
                                                 2000, 2000, 2000, 2000 };
    uint8_t wariant;
    uint16_t n, start, czas, suma;

    start_init();
    tyk_init();
    PRZERWANIA_WLACZ();
    wyslij_tekst("kolumny: funkcja, liczba wywolan, czas [ms], suma kontrolna\r\n");
    for (wariant = 0; wariant < WARIANTOW; wariant++) {
        termostat_init(&termostat, zadana_start, kod_start);
        (void)ramka_zloz(ramka, 125, 6000, 5987, moc_wzorcowa, T_PRACA);
        suma = 0;
        start = teraz();
        for (n = 0; n < wywolan[wariant]; n++) {
            suma = (uint16_t)(suma + licz(wariant, n));
        }
        czas = (uint16_t)(teraz() - start);     /* różnica modulo 2^16 (-> 16.5) */
        wyslij_tekst("  ");
        wyslij_tekst(nazwy[wariant]);
        liczba(wywolan[wariant]);
        liczba(czas);
        liczba(suma);
        nowy_wiersz();
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
