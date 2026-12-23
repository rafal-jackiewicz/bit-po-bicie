/* Rozdział 51: testy miernika na komputerze PC (make pc).
     1 – czest_mhz() i dwa inne sposoby dają ten sam wynik co rachunek w 64 bitach
     2 – na_wskazanie(): wskazanie różni się od wartości najwyżej o pół jednostki ostatniej cyfry
     3 – znacznik czasu z różnicy ze znakiem
     4 – cały miernik na modelu sygnału: losowe częstotliwości od 0,5 Hz do 4 MHz
     5 – zadławienie: skok z 50 Hz na 3,6 MHz nie zgłasza więcej przerwań, niż pozwala limit */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdint.h>
#include "miernik.h"
#include "wyswietlacz.h"
#include "rachunek_inne.h"
#include "model.h"

static unsigned bledy;

#define SPRAWDZ(warunek, ...) \
    do { if (!(warunek)) { if (bledy < 20) { printf("BLAD: " __VA_ARGS__); printf("\n"); } bledy++; } } while (0)

static uint64_t los_stan = 88172645463325252ULL;

static uint64_t los(void)               /* xorshift64 */
{
    los_stan ^= los_stan << 13;
    los_stan ^= los_stan >> 7;
    los_stan ^= los_stan << 17;
    return los_stan;
}

static uint32_t wzorzec_mhz(uint16_t dn, uint32_t dt)
{
    uint64_t licznik = (uint64_t)dn * 2000000000ULL;
    uint64_t q = (2U * licznik + dt) / (2U * (uint64_t)dt);     /* zaokrąglenie do najbliższej */

    return q > 0xFFFFFFFFULL ? MHZ_ZA_DUZO : (uint32_t)q;
}

static void test_czest(void)
{
    uint32_t i, ile = 0;
    uint16_t dn;
    uint32_t dt, w;

    for (dn = 1; dn <= DN_MAX; dn++) {                  /* każda liczba okresów, kilka czasów */
        for (i = 0; i < 40; i++) {
            dt = (i < 8) ? (uint32_t)(dn * (500U + 37U * i))            /* blisko 4 kHz */
                         : (uint32_t)(1U + los() % 5000000U);
            w = wzorzec_mhz(dn, dt);
            if ((uint64_t)dn * 2000000ULL / dt > 4294966ULL) {
                w = MHZ_ZA_DUZO;
            }
            SPRAWDZ(czest_mhz(dn, dt) == w, "czest_mhz(%u, %u) = %u, wzorzec %u",
                    dn, dt, czest_mhz(dn, dt), w);
            SPRAWDZ(czest_mhz_dziel(dn, dt) == w, "czest_mhz_dziel(%u, %u)", dn, dt);
            if (w != MHZ_ZA_DUZO) {
                SPRAWDZ(czest_mhz_64(dn, dt) == w, "czest_mhz_64(%u, %u)", dn, dt);
            }
            ile++;
        }
    }
    for (i = 0; i < 5000000U; i++) {                    /* losowo, czasy do 200 s */
        dn = (uint16_t)(1U + los() % DN_MAX);
        dt = (uint32_t)(1U + los() % 400000000U);
        w = wzorzec_mhz(dn, dt);
        if ((uint64_t)dn * 2000000ULL / dt > 4294966ULL) {
            w = MHZ_ZA_DUZO;
        }
        SPRAWDZ(czest_mhz(dn, dt) == w, "czest_mhz(%u, %u) = %u, wzorzec %u",
                dn, dt, czest_mhz(dn, dt), w);
        ile++;
    }
    printf("1: czest_mhz: %u par (dn, dt)\n", ile);
}

static void sprawdz_wskazanie(uint32_t v, uint8_t wykl)
{
    wskazanie_t w;
    uint64_t m, jednostka = 1, wartosc, prawdziwa = v;
    uint8_t i, wykladnik;

    na_wskazanie(v, wykl, &w);
    m = w.cyfra[3] * 1000U + w.cyfra[2] * 100U + w.cyfra[1] * 10U + w.cyfra[0];
    SPRAWDZ(w.kropka >= 1 && w.kropka <= 3 && w.przedrostek <= 3, "kropka dla %u", v);
    SPRAWDZ(w.cyfra[3] <= 9 && w.cyfra[2] <= 9 && w.cyfra[1] <= 9 && w.cyfra[0] <= 9, "cyfry %u", v);
    /* jednostka ostatniej cyfry w milihercach: 10^(3 * przedrostek + 3 - kropka) */
    wykladnik = (uint8_t)(3U * w.przedrostek + 3U - w.kropka);
    for (i = 0; i < wykladnik; i++) {
        jednostka *= 10U;
    }
    wartosc = m * jednostka;
    if (wykl == WYKL_HZ) {
        prawdziwa *= 1000U;
    }
    SPRAWDZ(2U * (wartosc > prawdziwa ? wartosc - prawdziwa : prawdziwa - wartosc) <= jednostka,
            "wskazanie %u (wykl %u): %llu zamiast %llu", v, wykl,
            (unsigned long long)wartosc, (unsigned long long)prawdziwa);
    /* cztery cyfry znaczące: pierwsza cyfra niezerowa, chyba że wartość jest mniejsza od 1000 */
    if (v >= 1000U) {
        SPRAWDZ(w.cyfra[3] != 0, "zero wiodace dla %u", v);
    }
}

static void test_wskazanie(void)
{
    uint32_t v, ile = 0;

    for (v = 0; v < 12000000U; v++) {
        sprawdz_wskazanie(v, WYKL_MHZ);
        ile++;
    }
    for (v = 0; v < 12000000U; v += 7) {
        sprawdz_wskazanie(v, WYKL_HZ);
        ile++;
    }
    for (v = 0; v < 2000000U; v++) {
        sprawdz_wskazanie((uint32_t)los(), WYKL_MHZ);
        sprawdz_wskazanie((uint32_t)(los() % 100000000U), WYKL_HZ);
        ile += 2;
    }
    sprawdz_wskazanie(0xFFFFFFFFUL, WYKL_MHZ);
    printf("2: na_wskazanie: %u wartosci\n", ile + 1);
}

static void test_znacznik(void)
{
    uint32_t i, czas, prawda;
    int32_t odstep;

    for (i = 0; i < 2000000U; i++) {
        czas = (uint32_t)los();
        odstep = (int32_t)(los() % 65536U) - 32768;     /* -32768...32767 zliczeń */
        prawda = czas + (uint32_t)odstep;
        m_czas = czas;
        m_ile_okna = m_ile;
        miernik_zbocze((uint16_t)prawda);
        SPRAWDZ(m_ostatni == prawda, "znacznik: czas %08X, odstep %d", czas, odstep);
    }
    printf("3: znacznik czasu: %u prob\n", i);
}

static void tyk(void)                   /* 1 ms: to samo, co robi przerwanie w programie */
{
    wyswietlacz_krok();
    miernik_tyk();
}

static unsigned przerwan_zboczy(uint16_t ms)    /* ile przerwań zbocza w podanym czasie */
{
    uint16_t przed = m_ile;

    while (ms--) {
        tyk();
    }
    return (uint16_t)(m_ile - przed);
}

static void test_miernik(void)
{
    wynik_t w;
    wskazanie_t wsk;
    uint32_t i, okres_q8, ile_okres = 0, ile_bramka = 0;
    double f, blad, najw_ppm = 0, najw_mhz = 0, najw_hz = 0, wykl;
    uint16_t ms;
    uint8_t wynikow;

    sprzet_init();
    miernik_init();
    while (!model_koniec()) {           /* plan próby modelu musi się skończyć */
        tyk();
        (void)miernik_wynik(&w);
    }
    for (i = 0; i < 3000; i++) {
        wykl = (double)(los() % 1000000U) / 1000000.0;          /* log-równomiernie 0,5 Hz...4 MHz */
        f = 0.5 * exp(wykl * log(8.0e6));
        okres_q8 = (uint32_t)(512.0e6 / f + 0.5);
        f = 512.0e6 / okres_q8;         /* częstotliwość, którą model naprawdę wytwarza */
        model_sygnal(okres_q8);
        for (ms = 0; ms < 9000; ms++) { /* ustalanie: najwolniejszy sygnał potrzebuje 2 okresów */
            tyk();
            (void)miernik_wynik(&w);
        }
        wynikow = 0;
        for (ms = 0; ms < 4000 && wynikow < 2; ms++) {
            tyk();
            if (!miernik_wynik(&w)) {
                continue;
            }
            wynikow++;
            na_wskazanie(w.wartosc, w.wykl, &wsk);
            if (w.tryb == TRYB_OKRES) {
                blad = fabs(w.wartosc / 1000.0 - f);
                /* jedno zliczenie na cały odcinek i pół milihertza z zaokrąglenia */
                SPRAWDZ(blad <= f / w.dt + 0.00051, "okres: f = %.6f, wynik %u mHz (dn %u, dt %u)",
                        f, w.wartosc, w.dn, w.dt);
                SPRAWDZ(f < 2001.0, "okres przy f = %.3f", f);
                if (f >= 10.0 && blad / f * 1e6 > najw_ppm) {
                    najw_ppm = blad / f * 1e6;  /* poniżej 10 Hz rządzi zaokrąglenie do 1 mHz */
                }
                if (blad * 1000.0 > najw_mhz) {
                    najw_mhz = blad * 1000.0;
                }
                ile_okres++;
            } else {
                blad = fabs((double)w.wartosc - f);
                SPRAWDZ(blad <= 1.0, "bramka: f = %.3f, wynik %u Hz", f, w.wartosc);
                SPRAWDZ(f > 999.0, "bramka przy f = %.3f", f);
                if (blad > najw_hz) {
                    najw_hz = blad;
                }
                ile_bramka++;
            }
        }
        SPRAWDZ(wynikow == 2, "brak wyniku przy f = %.4f", f);
    }
    printf("4: miernik na modelu: %u wynikow metoda okresu, najwiekszy blad %.2f mHz,\n"
           "   a od 10 Hz w gore %.2f ppm;\n"
           "   %u wynikow metoda bramki, najwiekszy blad %.2f Hz\n",
           ile_okres, najw_mhz, najw_ppm, ile_bramka, najw_hz);

    /* 5: zadławienie */
    model_sygnal(10240000UL);           /* 50 Hz */
    (void)przerwan_zboczy(5000);
    SPRAWDZ(m_tryb == TRYB_OKRES, "50 Hz powinno byc mierzone metoda okresu");
    model_sygnal(142UL);                /* 3,6 MHz w środku okna */
    {
        unsigned n = przerwan_zboczy(3000);

        SPRAWDZ(n <= LIMIT_ZBOCZY + 1U, "przerwan zbocza: %u", n);
        SPRAWDZ(m_tryb == TRYB_BRAMKA, "po skoku powinna pracowac bramka");
        printf("5: skok z 50 Hz na 3,6 MHz: %u przerwan zbocza, potem metoda bramki\n", n);
    }
}

int main(void)
{
    test_czest();
    test_wskazanie();
    test_znacznik();
    test_miernik();
    if (bledy) {
        printf("BLEDOW: %u\n", bledy);
        return 1;
    }
    printf("wszystkie testy zaliczone\n");
    return 0;
}
