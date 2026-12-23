/* Rozdział 16: testy na komputerze PC.
   Bufory porównujemy z modelem, który nie zawija indeksów; różnice znaczników czasu
   z licznikiem 32-bitowym, który się w czasie testu nie przewija. */
#include <assert.h>
#include <stdio.h>
#include "bufor.h"
#include "czas.h"
#include "../bufor_n.h"

static uint32_t ziarno = 16;
static uint32_t los(void)
{
    ziarno = ziarno * 1103515245UL + 12345UL;
    return (ziarno >> 8) & 0xFFFFFFU;
}

static void test_buforow(void)
{
    static uint8_t model[400000];
    uint32_t wst = 0, pob = 0, i, pelny = 0, pusty = 0;
    uint32_t wst_n = 0, pob_n = 0;
    bufor_t b;
    bufor_n_t bn = { {0}, 0, 0 };
    uint8_t x;

    bufor_init(&b);
    for (i = 0; i < 300000; i++) {
        uint32_t r = los();
        uint8_t wstawiaj = (r % 100U) < ((i / 5000U) % 2U ? 65U : 35U);    /* na zmianę fazy */
        if (wstawiaj) {
            uint8_t v = (uint8_t)(r >> 8);
            uint8_t ok = bufor_wstaw(&b, v);
            assert(ok == (wst - pob < BUFOR_ROZMIAR));
            if (ok) {
                model[wst++] = v;
            } else {
                pelny++;
            }
            /* bufor o rozmiarze N zapisuje te same dane, ale mieści N - 1 elementów */
            ok = bufor_n_wstaw(&bn, (uint8_t)wst_n);
            assert(ok == (wst_n - pob_n < N - 1U));
            wst_n += ok;
        } else {
            uint8_t ok = bufor_pobierz(&b, &x);
            assert(ok == (wst != pob));
            if (ok) {
                assert(x == model[pob]);
                pob++;
            } else {
                pusty++;
            }
            ok = bufor_n_pobierz(&bn, &x);
            assert(ok == (wst_n != pob_n));
            if (ok) {
                assert(x == (uint8_t)pob_n);
                pob_n++;
            }
        }
        assert(bufor_ile(&b) == wst - pob);
        assert(bufor_pusty(&b) == (wst == pob) && bufor_pelny(&b) == (wst - pob == BUFOR_ROZMIAR));
        assert(bufor_n_ile(&bn) == wst_n - pob_n && bn.zapis < N && bn.odczyt < N);
    }
    printf("bufory: wstawiono %lu, pobrano %lu, odmowy: pelny %lu, pusty %lu\n",
           (unsigned long)wst, (unsigned long)pob, (unsigned long)pelny, (unsigned long)pusty);
    assert(wst > 1000 && pelny > 100 && pusty > 100);
}

static void test_czasu(void)
{
    uint32_t p, d;

    /* różnica bez znaku: poprawna dla każdego początku i każdego odstępu 0..65535 */
    for (p = 0; p < 65536UL; p += 1) {
        for (d = 0; d < 65536UL; d += 251) {
            assert(uplynelo16((uint16_t)(p + d), (uint16_t)p) == d);
        }
        assert(uplynelo16((uint16_t)(p + 65535UL), (uint16_t)p) == 65535U);
        assert(uplynelo16((uint16_t)(p + 65536UL + 7UL), (uint16_t)p) == 7U);  /* za długi odstęp */
        /* termin: minął, gdy teraz jest 0..32767 za nim; nie minął, gdy 1..32768 przed nim */
        for (d = 0; d < 32768UL; d += 113) {
            assert(termin_minal16((uint16_t)(p + d), (uint16_t)p) == 1);
            assert(termin_minal16((uint16_t)p, (uint16_t)(p + d + 1UL)) == 0);
        }
        assert(termin_minal16((uint16_t)(p + 32767UL), (uint16_t)p) == 1);
        assert(termin_minal16((uint16_t)(p + 32768UL), (uint16_t)p) == 0);     /* za daleko */
    }
}

static void test_timera(void)
{
    timer_prog_t t;
    uint32_t czas = 65000UL, koniec = 65000UL + 500000UL, n = 0, ostatni = czas;
    uint16_t start_dryf = (uint16_t)czas;           /* wersja z dryfem: start = teraz */
    uint32_t n_dryf = 0;

    timer_ustaw(&t, (uint16_t)czas, 100);
    while (czas < koniec) {
        czas += 1 + los() % 40U;                    /* sprawdzamy nieregularnie, co 1..40 tyknięć */
        if (timer_minal(&t, (uint16_t)czas)) {
            n++;
            assert(czas - (65000UL + n * 100UL) < 40UL);    /* spóźnienie nie narasta */
            ostatni = czas;
        }
        if ((uint16_t)((uint16_t)czas - start_dryf) >= 100U) {
            start_dryf = (uint16_t)czas;
            n_dryf++;
        }
    }
    printf("timer z dryfem (start = teraz): %lu okresow\n", (unsigned long)n_dryf);
    printf("timer: %lu okresow w 500000 tykniec, ostatni w chwili %lu\n",
           (unsigned long)n, (unsigned long)(ostatni - 65000UL));
    assert(n == 4999 || n == 5000);
}

static void test_numerow(void)
{
    unsigned a, b, sprzeczne = 0;

    for (a = 0; a < 256; a++) {
        for (b = 0; b < 256; b++) {
            uint8_t ab = nowszy8((uint8_t)a, (uint8_t)b), ba = nowszy8((uint8_t)b, (uint8_t)a);
            assert(ab == ((int8_t)(uint8_t)(a - b) > 0));       /* to samo co rzutowanie na znak */
            assert(!(ab && ba));
            if (a != b && !ab && !ba) {
                sprzeczne++;
                assert((uint8_t)(a - b) == 0x80U);
            }
            assert(nowszy16((uint16_t)(a << 8), (uint16_t)(b << 8)) == ab);
        }
    }
    printf("numery: %u par bez rozstrzygniecia (odleglosc 128)\n", sprzeczne);
    assert(sprzeczne == 256);
    assert(nowszy16(5, 65530U) && !nowszy16(65530U, 5) && !nowszy16(0x8000U, 0));
}

int main(void)
{
    test_buforow();
    test_czasu();
    test_timera();
    test_numerow();
    printf("rozdzial 16: wszystkie testy przeszly\n");
    return 0;
}
