/* Rozdział 49: ile trwa jeden krok automatu. Czas mierzy licznik przerwań 1 ms.
   Każda funkcja ma własne opakowanie (-> 45.9); wariant zerowy to sama pętla z wywołaniem
   pustego opakowania i odejmujemy go od pozostałych. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "sekcja.h"
#include "tyk.h"
#include "schody.h"
#include "kody.h"
#include "enkoder.h"
#include "zbocza.h"
#include "odbiornik.h"
#include "drgania.h"                /* filtr z licznikiem z rozdziału 28 */

#define WYWOLAN     20000U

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

static enkoder_t enk;
static filtr8_t filtr;
static filtr_licznik_t filtry[8];
static filtr_przesuwny_t przesuwne[8];
static odbiornik_t odb;
static uint8_t nr_znaku;
static const char RAMKA[] =
    "$GPGGA,092725.00,4717.11399,N,00833.91590,E,1,8,1.01,499.6,M,48.0,M,,0*5B\r\n";
/* te same cztery stany zapisane numerem i kodem 1 z n; w RAM, żeby kompilator ich nie znał */
static uint8_t numery[4] = { ST_WYLACZONE, ST_SWIECI, ST_OSTRZEGA, ST_STALE };
static uint8_t kody_1zn[4] = { H_WYLACZONE, H_SWIECI, H_OSTRZEGA, H_STALE };

/* Argumenty: a = 0..3 (stan), b = 0..2 (zdarzenie), c = bajt zmieniany co 8 wywołań */
static uint8_t f_pusta(uint8_t a, uint8_t b, uint8_t c)
{
    (void)b;                            /* nic nie liczy: zostaje sam koszt wywołania */
    (void)c;
    return a;
}

static uint8_t f_switch(uint8_t a, uint8_t b, uint8_t c)
{
    (void)c;
    return przejscie_switch(a, b);
}

static uint8_t f_tablica(uint8_t a, uint8_t b, uint8_t c)
{
    (void)c;
    return przejscie_tablica(a, b);
}

static uint8_t f_zlaczenie(uint8_t a, uint8_t b, uint8_t c)
{
    (void)c;
    return przejscie_zlaczenie(a, b);
}

static uint8_t f_wskazniki(uint8_t a, uint8_t b, uint8_t c)
{
    (void)c;
    return przejscie_wskazniki(a, b);
}

static uint8_t f_grupa_bin(uint8_t a, uint8_t b, uint8_t c)
{
    (void)b;
    (void)c;
    return pelna_moc_bin(numery[a]);
}

static uint8_t f_grupa_1zn(uint8_t a, uint8_t b, uint8_t c)
{
    (void)b;
    (void)c;
    return pelna_moc_1zn(kody_1zn[a]);
}

static uint8_t f_enkoder(uint8_t a, uint8_t b, uint8_t c)
{
    (void)b;
    (void)c;
    return (uint8_t)(enkoder_probka(&enk, (uint8_t)(a ^ (a >> 1))) + enk.bledy);
}

static uint8_t f_filtr8(uint8_t a, uint8_t b, uint8_t c)
{
    (void)a;
    (void)b;
    return filtr8(&filtr, (uint8_t)(c & 0xF0U));
}

static uint8_t f_osiem_filtrow(uint8_t a, uint8_t b, uint8_t c)
{
    uint8_t i, wynik = 0, probka = (uint8_t)(c & 0xF0U);

    (void)a;
    (void)b;
    for (i = 0; i < 8U; i++) {
        wynik |= (uint8_t)(filtr_licznik(&filtry[i], (uint8_t)((probka >> i) & 1U)) << i);
    }
    return wynik;
}

static uint8_t f_osiem_przesuwnych(uint8_t a, uint8_t b, uint8_t c)
{
    uint8_t i, wynik = 0, probka = (uint8_t)(c & 0xF0U);

    (void)a;
    (void)b;
    for (i = 0; i < 8U; i++) {
        wynik |= (uint8_t)(filtr_przesuwny(&przesuwne[i], (uint8_t)((probka >> i) & 1U)) << i);
    }
    return wynik;
}

static uint8_t f_odbiornik(uint8_t a, uint8_t b, uint8_t c)
{
    uint8_t w;

    (void)a;
    (void)b;
    (void)c;
    w = odbiornik_znak(&odb, RAMKA[nr_znaku]);
    if (RAMKA[++nr_znaku] == '\0') {
        nr_znaku = 0;
    }
    return (uint8_t)(w + odb.suma);
}

#define WARIANTOW 12U

static uint8_t licz(uint8_t wariant, uint16_t n)
{
    static const uint8_t zdarzenia[4] = { ZD_KROTKIE, ZD_CZAS, ZD_DLUGIE, ZD_CZAS };
    uint8_t a = (uint8_t)(n & 3U), b = zdarzenia[(uint8_t)(n >> 2) & 3U];
    uint8_t c = (uint8_t)(n >> 3);      /* zmienia się co 8 wywołań: przebieg dla filtrów */

    switch (wariant) {
    case 0:  return f_pusta(a, b, c);
    case 1:  return f_switch(a, b, c);
    case 2:  return f_tablica(a, b, c);
    case 3:  return f_zlaczenie(a, b, c);
    case 4:  return f_wskazniki(a, b, c);
    case 5:  return f_grupa_bin(a, b, c);
    case 6:  return f_grupa_1zn(a, b, c);
    case 7:  return f_enkoder(a, b, c);
    case 8:  return f_filtr8(a, b, c);
    case 9:  return f_osiem_filtrow(a, b, c);
    case 10: return f_osiem_przesuwnych(a, b, c);
    default: return f_odbiornik(a, b, c);
    }
}

int main(void)
{
    static const char *const nazwy[WARIANTOW] = {
        "pusta petla         ", "przejscie_switch    ", "przejscie_tablica   ",
        "przejscie_zlaczenie ", "przejscie_wskazniki ", "pelna_moc_bin       ",
        "pelna_moc_1zn       ", "enkoder_probka      ", "filtr8              ",
        "8 x filtr_licznik   ", "8 x filtr_przesuwny ", "odbiornik_znak      " };
    uint8_t wariant, i;
    uint16_t n, start, czas, suma;

    start_init();
    tyk_init();
    PRZERWANIA_WLACZ();
    enkoder_init(&enk, 0);
    filtr8_init(&filtr, 0);
    for (i = 0; i < 8U; i++) {
        filtry[i].stan = 0;
        filtry[i].licznik = 0;
        przesuwne[i].stan = 0;
        przesuwne[i].historia = 0;
    }
    odbiornik_init(&odb);
    wyslij_tekst("kolumny: funkcja, liczba wywolan, czas [ms], suma kontrolna\r\n");
    for (wariant = 0; wariant < WARIANTOW; wariant++) {
        suma = 0;
        start = teraz();
        for (n = 0; n < WYWOLAN; n++) {
            suma = (uint16_t)(suma + licz(wariant, n));
        }
        czas = (uint16_t)(teraz() - start);     /* różnica modulo 2^16 (-> 16.5) */
        wyslij_tekst("  ");
        wyslij_tekst(nazwy[wariant]);
        liczba(WYWOLAN);
        liczba(czas);
        liczba(suma);
        nowy_wiersz();
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
