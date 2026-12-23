/* Rozdział 44: filtry cyfrowe na sygnałach próbnych – średnia, średnia krocząca,
   filtr wykładniczy, FIR, mediana, histereza, różnica i całka. Wydruk przez UART zestawu. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "filtry.h"
#include "fir_wsp.h"
#include "sygnal.h"

#if defined(__SDCC)
#define W_XDATA     __xdata
#else
#define W_XDATA
#endif

static void ze_znakiem(int32_t x)
{
    if (x < 0) {
        wyslij_znak('-');
        x = -x;
    }
    wyslij_liczbe((uint32_t)x);
}

static void odstep(void)
{
    wyslij_tekst("  ");
}

/* Miary szumu: wartość najmniejsza, największa i średni kwadrat odchyłki od wartości oczekiwanej */
typedef struct {
    int16_t min, max, srodek;
    uint32_t kwadraty;
    uint16_t n;
} rozrzut_t;

static void rozrzut_init(rozrzut_t *r, int16_t srodek)
{
    r->min = 32767;
    r->max = -32767;
    r->srodek = srodek;
    r->kwadraty = 0;
    r->n = 0;
}

static void rozrzut_dodaj(rozrzut_t *r, int16_t x)
{
    int16_t d = (int16_t)(x - r->srodek);

    if (x < r->min) {
        r->min = x;
    }
    if (x > r->max) {
        r->max = x;
    }
    r->kwadraty += (uint32_t)((int32_t)d * d);
    r->n++;
}

static void rozrzut_wypisz(const rozrzut_t *r)
{
    uint32_t s = r->kwadraty * 100UL / r->n;    /* średni kwadrat w setnych częściach */

    ze_znakiem(r->min);
    odstep();
    ze_znakiem(r->max);
    odstep();
    wyslij_liczbe(s / 100UL);
    wyslij_znak(',');
    wyslij_znak((char)('0' + (uint8_t)(s / 10UL % 10UL)));
    wyslij_znak((char)('0' + (uint8_t)(s % 10UL)));
    wyslij_tekst("\r\n");
}

static W_XDATA kroczaca_t kr;
static W_XDATA wykl_t wy;
static W_XDATA fir_t fi;
static W_XDATA uint16_t blok[64];

/* ---- 44.2 ---- */
static void srednia(void)
{
    uint8_t i, n;
    uint32_t suma = 0;

    wyslij_tekst("srednia z 8 probek:");
    szum_od_nowa();
    for (i = 0; i < 64U; i++) {
        blok[i] = (uint16_t)(1000 + szum());
    }
    for (i = 0; i < 8U; i++) {
        odstep();
        wyslij_liczbe(blok[i]);
        suma += blok[i];
    }
    wyslij_tekst("\r\n  suma ");
    wyslij_liczbe(suma);
    wyslij_tekst(", suma >> 3 = ");
    wyslij_liczbe(suma >> 3);
    wyslij_tekst(", (suma + 4) >> 3 = ");
    wyslij_liczbe(srednia_2n(blok, 3));
    wyslij_tekst("\r\nsrednia z 2, 4, 8, 16, 32, 64 probek:");
    for (n = 1; n <= 6U; n++) {
        odstep();
        wyslij_liczbe(srednia_2n(blok, n));
    }
    wyslij_tekst("\r\n");
}

/* ---- 44.3, 44.4, 44.6: odpowiedź na skok 1000 -> 2000 ---- */
static void skok(void)
{
    uint8_t n;

    wyslij_tekst("skok 1000 -> 2000; kolumny: n, kroczaca 8, wykladniczy k=3, FIR 7\r\n");
    kroczaca_init(&kr, 1000);
    wykl_init(&wy, 3, 1000);
    fir_init(&fi, 1000);
    for (n = 1; n <= 10U; n++) {
        odstep();
        wyslij_liczbe(n);
        odstep();
        wyslij_liczbe(kroczaca_krok(&kr, 2000));
        odstep();
        ze_znakiem(wykl_krok(&wy, 2000));
        odstep();
        ze_znakiem(fir_krok(&fi, fir_wsp, FIR_N, 2000));
        wyslij_tekst("\r\n");
    }
}

/* ---- 44.4: po ilu próbkach filtr wykładniczy przechodzi 63,2% skoku ---- */
static void stala_czasowa(void)
{
    uint8_t k;
    uint16_t n;

    wyslij_tekst("filtr wykladniczy, skok 0 -> 10000: liczba probek do 63,2% skoku\r\n ");
    for (k = 1; k <= 6U; k++) {
        wykl_init(&wy, k, 0);
        n = 0;
        do {
            n++;
        } while (wykl_krok(&wy, 10000) < 6321);
        wyslij_tekst(" k=");
        wyslij_liczbe(k);
        wyslij_tekst(": ");
        wyslij_liczbe(n);
    }
    wyslij_tekst("\r\n");
}

/* ---- 44.5: wersja prosta zatrzymuje się przed celem ---- */
static void precyzja(void)
{
    static const uint8_t kiedy[] = { 1, 2, 4, 8, 16, 32, 64, 100 };
    int16_t y = 1000;
    uint8_t n, i = 0;

    wyslij_tekst("skok 1000 -> 2000, k=3; kolumny: n, wersja prosta, stan w stalym przecinku\r\n");
    wykl_init(&wy, 3, 1000);
    for (n = 1; n <= 100U; n++) {
        int16_t z;

        y = wykl_prosty(y, 2000, 3);
        z = wykl_krok(&wy, 2000);
        if (n == kiedy[i]) {
            odstep();
            wyslij_liczbe(n);
            odstep();
            ze_znakiem(y);
            odstep();
            ze_znakiem(z);
            wyslij_tekst("\r\n");
            i++;
        }
    }
    wyslij_tekst("skok 2000 -> 1000, k=3, po 100 probkach: prosta ");
    y = 2000;
    wykl_init(&wy, 3, 2000);
    for (n = 1; n <= 100U; n++) {
        y = wykl_prosty(y, 1000, 3);
        (void)wykl_krok(&wy, 1000);
    }
    ze_znakiem(y);
    wyslij_tekst(", staly przecinek ");
    ze_znakiem(wykl_krok(&wy, 1000));
    wyslij_tekst("\r\nwartosc koncowa wersji prostej dla k = 1...6, skok w gore:");
    for (i = 1; i <= 6U; i++) {
        y = 1000;
        for (n = 0; n < 250U; n++) {
            y = wykl_prosty(y, 2000, i);
        }
        odstep();
        ze_znakiem(y);
    }
    wyslij_tekst("\r\n");
}

/* ---- 44.6: FIR ---- */
static void fir(void)
{
    uint8_t i;
    int32_t suma = 0;
    int16_t y = 0;

    wyslij_tekst("FIR, wspolczynniki Q15:");
    for (i = 0; i < FIR_N; i++) {
        odstep();
        ze_znakiem(fir_wsp[i]);
        suma += fir_wsp[i];
    }
    wyslij_tekst("\r\n  suma ");
    ze_znakiem(suma);
    wyslij_tekst("\r\n  sygnal staly 1000 -> ");
    fir_init(&fi, 0);
    for (i = 0; i < 16U; i++) {
        y = fir_krok(&fi, fir_wsp, FIR_N, 1000);
    }
    ze_znakiem(y);
    wyslij_tekst("\r\n  na przemian +1000 i -1000 ->");
    fir_init(&fi, 0);
    for (i = 0; i < 16U; i++) {
        y = fir_krok(&fi, fir_wsp, FIR_N, (int16_t)((i & 1U) ? -1000 : 1000));
        if (i >= 12U) {
            odstep();
            ze_znakiem(y);
        }
    }
    wyslij_tekst("\r\n  okres 8 probek (0, 707, 1000, 707, 0, -707, -1000, -707) ->");
    fir_init(&fi, 0);
    for (i = 0; i < 24U; i++) {
        static const int16_t sinus8[] = { 0, 707, 1000, 707, 0, -707, -1000, -707 };

        y = fir_krok(&fi, fir_wsp, FIR_N, sinus8[i & 7U]);
        if (i >= 16U) {
            odstep();
            ze_znakiem(y);
        }
    }
    wyslij_tekst("\r\n");
}

/* ---- 44.2-44.6: ile szumu zostaje ---- */
static void tlumienie(void)
{
    rozrzut_t r0, r1, r2, r3;
    uint16_t n;

    rozrzut_init(&r0, 1000);
    rozrzut_init(&r1, 1000);
    rozrzut_init(&r2, 1000);
    rozrzut_init(&r3, 1000);
    szum_od_nowa();
    kroczaca_init(&kr, 1000);
    wykl_init(&wy, 3, 1000);
    fir_init(&fi, 1000);
    for (n = 0; n < 4000U; n++) {
        int16_t x = (int16_t)(1000 + szum());

        rozrzut_dodaj(&r0, x);
        rozrzut_dodaj(&r1, (int16_t)kroczaca_krok(&kr, (uint16_t)x));
        rozrzut_dodaj(&r2, wykl_krok(&wy, x));
        rozrzut_dodaj(&r3, fir_krok(&fi, fir_wsp, FIR_N, x));
    }
    wyslij_tekst("szum, 4000 probek; kolumny: min, max, sredni kwadrat odchylki\r\n");
    wyslij_tekst("  wejscie        ");
    rozrzut_wypisz(&r0);
    wyslij_tekst("  kroczaca 8     ");
    rozrzut_wypisz(&r1);
    wyslij_tekst("  wykladniczy 3  ");
    rozrzut_wypisz(&r2);
    wyslij_tekst("  FIR 7          ");
    rozrzut_wypisz(&r3);
}

/* ---- 44.7: mediana ---- */
static void mediana(void)
{
    static const int16_t x[] = { 100, 101, 99, 900, 100, 102, 98, 100, 950, 940, 101, 99 };
    uint8_t i;

    wyslij_tekst("impulsy; kolumny: probka, srednia z 3, mediana z 3, mediana z 5\r\n");
    for (i = 4; i < sizeof x / sizeof x[0]; i++) {
        odstep();
        ze_znakiem(x[i]);
        odstep();
        ze_znakiem((int16_t)((x[i] + x[i - 1U] + x[i - 2U] + 1) / 3));
        odstep();
        ze_znakiem(mediana3(x[i], x[i - 1U], x[i - 2U]));
        odstep();
        ze_znakiem(mediana5(&x[i - 4U]));
        wyslij_tekst("\r\n");
    }
}

/* ---- 44.8: histereza ---- */
static void histereza(void)
{
    static const uint8_t szerokosc[] = { 0, 4, 8, 16 };
    uint8_t j;

    wyslij_tekst("sygnal rosnie od 450 do 550 i wraca, szum od -8 do 8; liczba przelaczen\r\n");
    for (j = 0; j < sizeof szerokosc; j++) {
        histereza_t h;
        uint16_t n, zmian = 0;
        uint8_t poprz = 0;

        h.prog_wl = (int16_t)(500 + szerokosc[j]);
        h.prog_wyl = (int16_t)(500 - szerokosc[j]);
        h.stan = 0;
        szum_od_nowa();
        for (n = 0; n < 800U; n++) {
            int16_t x = (int16_t)((n < 400U) ? 450 + (int16_t)(n / 4U)
                                             : 550 - (int16_t)((n - 400U) / 4U));
            uint8_t s;

            x = (int16_t)(x + szum());
            s = (szerokosc[j] == 0U) ? (uint8_t)(x > 500) : histereza_krok(&h, x);
            if (s != poprz) {
                zmian++;
                poprz = s;
            }
        }
        wyslij_tekst("  progi ");
        ze_znakiem(h.prog_wyl);
        wyslij_tekst(" i ");
        ze_znakiem(h.prog_wl);
        wyslij_tekst(": ");
        wyslij_liczbe(zmian);
        wyslij_tekst("\r\n");
    }
}

/* ---- 44.9: różnica i całka ---- */
static void pochodna(void)
{
    rozrzut_t r0, r1, r2;
    calka_t c;
    int16_t poprz = 1000, poprz_f = 1000;
    int32_t pole = 0;
    uint16_t n;

    rozrzut_init(&r0, 1000);
    rozrzut_init(&r1, 0);
    rozrzut_init(&r2, 0);
    szum_od_nowa();
    wykl_init(&wy, 3, 1000);
    for (n = 0; n < 1000U; n++) {
        int16_t x = (int16_t)(1000 + szum());
        int16_t f = wykl_krok(&wy, x);

        rozrzut_dodaj(&r0, x);
        rozrzut_dodaj(&r1, roznica(x, poprz));
        rozrzut_dodaj(&r2, roznica(f, poprz_f));
        poprz = x;
        poprz_f = f;
    }
    wyslij_tekst("roznica sygnalu stalego z szumem; kolumny jak wyzej\r\n");
    wyslij_tekst("  sygnal                 ");
    rozrzut_wypisz(&r0);
    wyslij_tekst("  roznica                ");
    rozrzut_wypisz(&r1);
    wyslij_tekst("  roznica po filtrze k=3 ");
    rozrzut_wypisz(&r2);
    wyslij_tekst("calka metoda trapezow: sygnal 0, 100, 200, ... 1000 (10 odstepow) -> ");
    calka_init(&c, 0, 2000000L);
    for (n = 1; n <= 10U; n++) {
        pole = calka_krok(&c, (int16_t)(100U * n));
    }
    ze_znakiem(pole);
    wyslij_tekst("\r\n  z ograniczeniem do 3000 -> ");
    calka_init(&c, 0, 6000L);
    for (n = 1; n <= 10U; n++) {
        pole = calka_krok(&c, (int16_t)(100U * n));
    }
    ze_znakiem(pole);
    wyslij_tekst("\r\n  blad stalego przesuniecia +1 po 10000 probek -> ");
    calka_init(&c, 1, 2000000L);
    for (n = 0; n < 10000U; n++) {
        pole = calka_krok(&c, 1);
    }
    ze_znakiem(pole);
    wyslij_tekst("\r\n");
}

int main(void)
{
    start_init();
    srednia();
    skok();
    stala_czasowa();
    precyzja();
    fir();
    tlumienie();
    mediana();
    histereza();
    pochodna();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
