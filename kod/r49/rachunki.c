/* Rozdział 49.1–49.4: wydruki do tekstu. Automat oświetlenia schodów: tablica przejść,
   przebieg w czasie, zgodność czterech zapisów, porównanie z wersją na flagach
   i trzy sposoby kodowania stanów. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "schody.h"
#include "flagi.h"
#include "kody.h"

static const char *const STANY[ST_LICZBA] = { "WYLACZONE", "SWIECI   ", "OSTRZEGA ", "STALE    " };
static const char *const ZDARZENIA[ZD_LICZBA] = { "krotkie", "dlugie ", "czas   " };
static const char *const AKCJE[5] = { "nic         ", "zapal       ", "zapal stale ",
                                      "przygas     ", "zgas        " };

static void liczba3(uint8_t x)          /* liczba w polu trzech znaków */
{
    if (x < 100U) {
        wyslij_znak(' ');
    }
    if (x < 10U) {
        wyslij_znak(' ');
    }
    wyslij_liczbe(x);
}

/* --- 49.1: tablica przejść i przebieg --- */
static void tablica_przejsc(void)
{
    uint8_t s, z, p;

    wyslij_tekst("tablica przejsc; w komorce: nowy stan / akcja\r\n");
    for (s = 0; s < ST_LICZBA; s++) {
        for (z = 0; z < ZD_LICZBA; z++) {
            p = przejscie_tablica(s, z);
            wyslij_tekst("  ");
            wyslij_tekst(STANY[s]);
            wyslij_tekst(" + ");
            wyslij_tekst(ZDARZENIA[z]);
            wyslij_tekst(" -> ");
            wyslij_tekst(STANY[PARA_STAN(p)]);
            wyslij_tekst(" / ");
            wyslij_tekst(AKCJE[PARA_AKCJA(p)]);
            nowy_wiersz();
        }
    }
}

static void wiersz_przebiegu(uint8_t t, const char *co, const schody_t *a)
{
    wyslij_tekst("  ");
    liczba3(t);
    wyslij_tekst("  ");
    wyslij_tekst(co);
    wyslij_tekst("  ");
    wyslij_tekst(STANY[a->stan]);
    wyslij_tekst("  ");
    liczba3(a->jasnosc);
    nowy_wiersz();
}

static void przebieg(void)
{
    /* chwile naciśnięć w sekundach; 0xFF kończy listę */
    static const uint8_t kiedy[5] = { 2U, 29U, 70U, 110U, 0xFFU };
    static const uint8_t jakie[4] = { ZD_KROTKIE, ZD_KROTKIE, ZD_DLUGIE, ZD_KROTKIE };
    schody_t a;
    uint8_t t, nr = 0, przed;

    wyslij_tekst("przebieg; kolumny: sekunda, zdarzenie, stan, jasnosc [%]\r\n");
    schody_init(&a);
    for (t = 0; t < 120U; t++) {
        if (t == kiedy[nr]) {
            schody_zdarzenie(&a, jakie[nr]);
            wiersz_przebiegu(t, ZDARZENIA[jakie[nr]], &a);
            nr++;
        }
        przed = a.stan;
        schody_sekunda(&a);
        if (a.stan != przed) {                      /* zdarzenie ZD_CZAS zmieniło stan */
            wiersz_przebiegu((uint8_t)(t + 1U), ZDARZENIA[ZD_CZAS], &a);
        }
    }
}

/* --- 49.3, 49.4: cztery zapisy tej samej funkcji przejścia --- */
static void cztery_zapisy(void)
{
    uint8_t s, z, wzor, zgodne = 0, par = 0;

    for (s = 0; s < ST_LICZBA; s++) {
        for (z = 0; z < ZD_LICZBA; z++) {
            wzor = przejscie_switch(s, z);
            par++;
            if (przejscie_tablica(s, z) == wzor && przejscie_zlaczenie(s, z) == wzor
                && przejscie_wskazniki(s, z) == wzor) {
                zgodne++;
            }
        }
    }
    wyslij_tekst("switch, tablica, zlaczenie, wskazniki: zgodne pary (stan, zdarzenie):");
    liczba(zgodne);
    wyslij_tekst(" z");
    liczba(par);
    nowy_wiersz();
    wyslij_tekst("indeks zlaczony dla (OSTRZEGA, czas): (2 << 2) | 2 =");
    liczba((uint8_t)((ST_OSTRZEGA << ZD_BITOW) | ZD_CZAS));
    wyslij_tekst(", bajt z tablicy: 0x");
    wyslij_hex8(przejscie_zlaczenie(ST_OSTRZEGA, ZD_CZAS));
    nowy_wiersz();
}

/* --- 49.1: wersja z flagami --- */
static void flagi_kontra_automat(void)
{
    schody_t a;
    flagi_t f;
    uint8_t dl, i, z, kombinacje = 0, znalezione = 0, c;
    uint16_t k, ile, x;

    /* wszystkie ciągi zdarzeń o długości 1...6: numer ciągu zapisany w systemie trójkowym;
       "czas" oznacza: nikt nie naciska, aż odliczanie dojdzie do zera */
    for (dl = 1; dl <= 6U; dl++) {
        ile = 1;
        for (i = 0; i < dl; i++) {
            ile = (uint16_t)(ile * 3U);
        }
        for (k = 0; k < ile; k++) {
            schody_init(&a);
            flagi_init(&f);
            x = k;
            for (i = 0; i < dl; i++) {
                z = (uint8_t)(x % 3U);
                x /= 3U;
                /* zdarzenie ZD_CZAS przychodzi tylko wtedy, gdy trwa odliczanie */
                if (z != ZD_CZAS || a.czas != 0U) {
                    schody_zdarzenie(&a, z);
                }
                if (z != ZD_CZAS || f.czas != 0U) {
                    flagi_zdarzenie(&f, z);
                }
                c = (uint8_t)((f.stale << 2) | (f.ostrzega << 1) | f.swieci);
                kombinacje |= (uint8_t)(1U << c);
            }
            if (!znalezione && a.jasnosc != f.jasnosc) {
                znalezione = 1;
                wyslij_tekst("najkrotszy ciag zdarzen, po ktorym wersje sie roznia:");
                x = k;
                for (i = 0; i < dl; i++) {
                    wyslij_tekst(" ");
                    wyslij_tekst(ZDARZENIA[x % 3U]);
                    x /= 3U;
                }
                wyslij_tekst("\r\n  automat: ");
                wyslij_tekst(STANY[a.stan]);
                wyslij_tekst(" jasnosc");
                liczba(a.jasnosc);
                wyslij_tekst("\r\n  flagi:   stale=");
                wyslij_liczbe(f.stale);
                wyslij_tekst(" ostrzega=");
                wyslij_liczbe(f.ostrzega);
                wyslij_tekst(" swieci=");
                wyslij_liczbe(f.swieci);
                wyslij_tekst(" jasnosc");
                liczba(f.jasnosc);
                nowy_wiersz();
            }
        }
    }
    wyslij_tekst("kombinacje flag (stale, ostrzega, swieci), ktore wystapily:");
    for (c = 0; c < 8U; c++) {
        if (kombinacje & (uint8_t)(1U << c)) {
            wyslij_tekst(" ");
            dwojkowo(c, 3);
        }
    }
    nowy_wiersz();
}

/* --- 49.2: kodowanie stanów --- */
static void kodowanie(void)
{
    uint8_t s, nast, b, k, zly, wykryte_1zn = 0, wykryte_bin = 0, proby = 0;
    uint16_t h, poprawnych = 0;

    wyslij_tekst("kody stanow; kolumny: stan, dwojkowy, 1 z n, Graya, pelna moc (bin, 1 z n)\r\n");
    for (s = 0; s < ST_LICZBA; s++) {
        wyslij_tekst("  ");
        wyslij_tekst(STANY[s]);
        wyslij_tekst("  ");
        dwojkowo(s, 2);
        wyslij_tekst("  ");
        dwojkowo(na_1zn(s), 4);
        wyslij_tekst("  ");
        dwojkowo(na_gray(s), 2);
        liczba(pelna_moc_bin(s));
        liczba(pelna_moc_1zn(na_1zn(s)));
        nowy_wiersz();
    }
    wyslij_tekst("ile bitow zmienia przejscie w cyklu 0-1-2-3-0; kolumny: przejscie, ");
    wyslij_tekst("dwojkowy, 1 z n, Graya\r\n");
    for (s = 0; s < 4U; s++) {
        nast = (uint8_t)((s + 1U) & 3U);
        wyslij_tekst("  ");
        wyslij_liczbe(s);
        wyslij_tekst("->");
        wyslij_liczbe(nast);
        liczba(rozne_bity(s, nast));
        liczba(rozne_bity(na_1zn(s), na_1zn(nast)));
        liczba(rozne_bity(na_gray(s), na_gray(nast)));
        nowy_wiersz();
    }
    for (h = 0; h < 256U; h++) {
        poprawnych = (uint16_t)(poprawnych + poprawny_1zn((uint8_t)h));
    }
    wyslij_tekst("poprawne kody 1 z n wsrod 256 wartosci bajtu:");
    liczba(poprawnych);
    nowy_wiersz();
    /* przekłamanie jednego bitu zmiennej stanu: 4 stany razy 8 bitów */
    for (s = 0; s < ST_LICZBA; s++) {
        for (b = 0; b < 8U; b++) {
            k = (uint8_t)(1U << b);
            proby++;
            zly = (uint8_t)(na_1zn(s) ^ k);
            wykryte_1zn = (uint8_t)(wykryte_1zn + !poprawny_1zn(zly));
            zly = (uint8_t)(s ^ k);
            wykryte_bin = (uint8_t)(wykryte_bin + (zly >= ST_LICZBA));
        }
    }
    wyslij_tekst("przeklamanie jednego bitu stanu, prob:");
    liczba(proby);
    wyslij_tekst("; wykryte: 1 z n");
    liczba(wykryte_1zn);
    wyslij_tekst(", numer z kontrola zakresu");
    liczba(wykryte_bin);
    nowy_wiersz();
}

int main(void)
{
    start_init();
    tablica_przejsc();
    przebieg();
    cztery_zapisy();
    flagi_kontra_automat();
    kodowanie();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
