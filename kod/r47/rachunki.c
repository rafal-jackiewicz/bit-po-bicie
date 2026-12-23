/* Rozdział 47.1–47.5: rejestry LFSR, generator, kod Manchester i kod Hamminga.
   Wydruk przez UART. Druga połowa rachunków rozdziału jest w pliku ramki.c: napisy obu
   programów razem nie zmieściłyby się w 2 KB pamięci RAM układu ATmega328P. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "lfsr.h"
#include "manchester.h"
#include "hamming.h"
#include "nadajniki.h"

static uint16_t odstepy[40];

/* --- 47.1: rejestr 4-bitowy w obu postaciach ------------------------------------------------ */

static void rejestr4(void)
{
    static const uint16_t maska = LFSR4_MASKA;  /* przez zmienną: funkcje wbudowywane */
    static const uint8_t bitow = 4;             /* ze stałymi dają w SDCC ostrzeżenia */
    uint16_t f = 1, g = 1;
    uint16_t odczepy = lfsr_odczepy(maska, bitow);
    uint8_t i;

    wyslij_tekst("rejestr 4-bitowy, x^4 + x^3 + 1; kolumny: krok, stan i bit wyjscia\r\n");
    wyslij_tekst("    (Fibonacci), stan i bit wyjscia (Galois)\r\n");
    for (i = 0; i < 16U; i++) {
        liczba(i);
        wyslij_tekst("  ");
        dwojkowo((uint8_t)f, 4);
        liczba(f & 1U);
        wyslij_tekst("  ");
        dwojkowo((uint8_t)g, 4);
        liczba(g & 1U);
        nowy_wiersz();
        f = lfsr_fib(f, odczepy, bitow);
        g = lfsr_galois(g, maska);
    }
}

/* --- 47.2: okresy --------------------------------------------------------------------------- */

static void okresy(void)
{
    static const uint16_t maski[] = {
        0x0006U, 0x000CU, 0x0014U, 0x0030U, 0x0060U, 0x00B8U, 0x0110U, 0x0240U,
        0x0500U, 0x0829U, 0x100DU, 0x2015U, 0x6000U, 0xB400U };
    static const uint16_t druga16 = 0xD008U;
    static const uint16_t zle[] = { 0x0008U, 0x000AU, 0x000FU, 0x00A8U, 0x8000U, 0xA001U };
    uint16_t x;
    uint32_t n, jedynki = 0;
    uint8_t i;

    wyslij_tekst("okres ciagu; kolumny: liczba bitow n, maska, okres, 2^n - 1\r\n");
    for (i = 0; i < 14U; i++) {
        liczba(i + 3UL);
        hex16(maski[i]);
        liczba(lfsr_okres(maski[i]));
        liczba((1UL << (i + 3U)) - 1UL);
        nowy_wiersz();
    }
    liczba(16);                     /* druga maska 16-bitowa: odczepy 16, 15, 13, 4 */
    hex16(druga16);
    liczba(lfsr_okres(druga16));
    liczba(65535UL);
    nowy_wiersz();
    wyslij_tekst("maski, ktore nie daja pelnego okresu; kolumny: maska, okres\r\n");
    for (i = 0; i < 6U; i++) {
        hex16(zle[i]);
        liczba(lfsr_okres(zle[i]));
        nowy_wiersz();
    }
    x = 1;                          /* jeden pełny okres rejestru 16-bitowego */
    for (n = 0; n < 65535UL; n++) {
        jedynki += x & 1U;
        x = lfsr_galois(x, LFSR16_MASKA);
    }
    wyslij_tekst("16 bitow, jeden okres: liczba jedynek na wyjsciu:");
    liczba(jedynki);
    nowy_wiersz();
}

/* --- 47.3: generator ------------------------------------------------------------------------ */

static void losowe(void)
{
    uint16_t x, ile0 = 0, ile55 = 0, ileff = 0, n;
    uint16_t rzuty[6];
    uint8_t i, b, seria = 0, poprzedni = 2, max1 = 0, max0 = 0;
    uint32_t k, jedynki = 0;

    wyslij_tekst("generator: pierwsze bajty po ziarnie 0xACE1:");
    los_ziarno(0xACE1U);
    for (i = 0; i < 10U; i++) {
        wyslij_tekst("  ");
        wyslij_hex8(los_bajt());
    }
    nowy_wiersz();

    los_ziarno(0xACE1U);
    for (k = 0; k < 65535UL; k++) {             /* pełny okres bitów */
        b = los_bit();
        jedynki += b;
        seria = (uint8_t)((b == poprzedni) ? seria + 1U : 1U);
        poprzedni = b;
        if (b && seria > max1) { max1 = seria; }
        if (!b && seria > max0) { max0 = seria; }
    }
    wyslij_tekst("  65535 bitow: jedynek, najdluzsza seria jedynek, najdluzsza seria zer:");
    liczba(jedynki);
    liczba(max1);
    liczba(max0);
    nowy_wiersz();

    los_ziarno(0xACE1U);
    for (n = 0; n < 65535U; n++) {              /* 65 535 bajtów: też pełny okres */
        b = los_bajt();
        if (b == 0x00U) { ile0++; }
        if (b == 0x55U) { ile55++; }
        if (b == 0xFFU) { ileff++; }
    }
    wyslij_tekst("  65535 bajtow: ile razy 0x00, 0x55, 0xFF:");
    liczba(ile0);
    liczba(ile55);
    liczba(ileff);
    nowy_wiersz();

    for (i = 0; i < 6U; i++) {
        rzuty[i] = 0;
    }
    los_ziarno(0xACE1U);
    for (n = 0; n < 6000U; n++) {
        rzuty[los_ponizej(6)]++;
    }
    wyslij_tekst("  6000 rzutow kostka, liczba wynikow 1..6:");
    for (i = 0; i < 6U; i++) {
        liczba(rzuty[i]);
    }
    nowy_wiersz();

    x = 1;
    k = 0;
    do {
        x = xorshift16(x);
        k++;
    } while (x != 1U && k < 70000UL);
    wyslij_tekst("  okres generatora xorshift16 (7, 9, 8):");
    liczba(k);
    nowy_wiersz();
}

/* --- 47.4: Manchester ----------------------------------------------------------------------- */

static uint16_t proba_man(int8_t zegar)      /* ile z 200 ramek odebrano poprawnie */
{
    man_dek_t d;
    uint16_t dobre = 0, n;
    uint8_t ile, i, blad;
    uint32_t bity;

    los_ziarno(0x1234U);
    nad_zegar = zegar;
    nad_drganie = 50;
    for (n = 0; n < 200U; n++) {
        bity = 0x10000UL | ((uint32_t)los_bajt() << 8);     /* bit startu i 16 bitów danych */
        bity |= los_bajt();
        ile = man_nadaj(bity, 17, 500, odstepy);
        man_start(&d, 500, 1);
        blad = 0;
        for (i = 0; i < ile && !blad; i++) {
            blad = (uint8_t)(man_zbocze(&d, odstepy[i]) == MAN_BLAD);
        }
        if (!blad && d.ile == 17U && d.dane == bity) {
            dobre++;
        }
    }
    return dobre;
}

static void manchester(void)
{
    static const uint8_t proby[] = { 0x00, 0xFF, 0xA5, 0x3C, 0x01 };
    static const int8_t zegary[] = { -30, -20, -10, 0, 10, 20, 30 };
    uint16_t w;
    uint8_t i, b, dobry;

    wyslij_tekst("Manchester; kolumny: bajt, 16 polowek, bajt zdekodowany\r\n");
    for (i = 0; i < 5U; i++) {
        w = man_koduj(proby[i]);
        dobry = man_dekoduj(w, &b);
        wyslij_tekst("  ");
        wyslij_hex8(proby[i]);
        hex16(w);
        wyslij_tekst("  ");
        wyslij_hex8((uint8_t)(dobry ? b : 0xEEU));
        nowy_wiersz();
    }
    w = (uint16_t)(man_koduj(proby[2]) ^ 0x0100U);
    b = 0;
    wyslij_tekst("  slowo z jedna przeklamana polowka:");
    hex16(w);
    wyslij_tekst(man_dekoduj(w, &b) ? "  przyjete\r\n" : "  odrzucone\r\n");
    wyslij_tekst("dekoder ze zboczy, T = 500 us, drganie zboczy +-50 us, 200 ramek\r\n");
    wyslij_tekst("  kolumny: blad zegara nadajnika [%], ramki odebrane poprawnie\r\n");
    for (i = 0; i < 7U; i++) {
        procent(zegary[i]);
        liczba(proba_man(zegary[i]));
        nowy_wiersz();
    }
}

/* --- 47.5: Hamming -------------------------------------------------------------------------- */

static uint8_t waga(uint8_t x)
{
    uint8_t n = 0;

    while (x) {
        x &= (uint8_t)(x - 1U);
        n++;
    }
    return n;
}

static void hamming(void)
{
    static const uint8_t przyklad = 0x0B;
    uint8_t d, w, s, wynik, i, j, min = 7, dane;
    uint16_t poprawione = 0, zle2 = 0, wykryte2 = 0, bez = 0, z_kodem = 0, n;

    wyslij_tekst("kod Hamminga (7,4); kolumny: dane, slowo kodowe (pozycje 7..1), waga\r\n");
    for (d = 0; d < 16U; d++) {
        w = ham74_koduj(d);
        wyslij_tekst("  ");
        dwojkowo(d, 4);
        wyslij_tekst("  ");
        dwojkowo(w, 7);
        liczba(waga(w));
        nowy_wiersz();
        if (d != 0U && waga(w) < min) {
            min = waga(w);
        }
    }
    wyslij_tekst("  najmniejsza waga niezerowego slowa:");
    liczba(min);
    nowy_wiersz();

    w = (uint8_t)(ham74_koduj(przyklad) ^ 0x10U);          /* błąd na pozycji 5 */
    wynik = ham74_dekoduj(w, &s);
    wyslij_tekst("  dane 1011, blad na pozycji 5: odebrane ");
    dwojkowo(w, 7);
    wyslij_tekst(", syndrom");
    liczba(s);
    wyslij_tekst(", dane po korekcji ");
    dwojkowo(wynik, 4);
    nowy_wiersz();

    for (d = 0; d < 16U; d++) {
        for (i = 0; i < 7U; i++) {
            w = (uint8_t)(ham74_koduj(d) ^ (uint8_t)(1U << i));
            if (ham74_dekoduj(w, &s) == d && s == i + 1U) {
                poprawione++;
            }
            for (j = (uint8_t)(i + 1U); j < 7U; j++) {  /* dwa błędy w kodzie (7,4) */
                w = (uint8_t)(ham74_koduj(d) ^ (uint8_t)(1U << i) ^ (uint8_t)(1U << j));
                if (ham74_dekoduj(w, &s) != d) {
                    zle2++;
                }
            }
        }
        for (i = 0; i < 8U; i++) {                      /* dwa błędy w kodzie (8,4) */
            for (j = (uint8_t)(i + 1U); j < 8U; j++) {
                w = (uint8_t)(ham84_koduj(d) ^ (uint8_t)(1U << i) ^ (uint8_t)(1U << j));
                if (ham84_dekoduj(w, &dane) == HAM_PODWOJNY) {
                    wykryte2++;
                }
            }
        }
    }
    wyslij_tekst("  (7,4): pojedyncze bledy poprawione:");
    liczba(poprawione);
    wyslij_tekst(" ze 112; podwojne bledy zdekodowane zle:");
    liczba(zle2);
    wyslij_tekst(" z 336\r\n  (8,4): podwojne bledy wykryte:");
    liczba(wykryte2);
    wyslij_tekst(" z 448\r\n");

    /* Kanał z zakłóceniami: każdy bit odwrócony z prawdopodobieństwem 1/64. */
    los_ziarno(0xBEEFU);
    for (n = 0; n < 4000U; n++) {
        d = (uint8_t)(los_bajt() & 0x0FU);
        w = d;
        for (i = 0; i < 4U; i++) {
            if (los_ponizej(64) == 0U) { w ^= (uint8_t)(1U << i); }
        }
        if (w != d) { bez++; }
        w = ham74_koduj(d);
        for (i = 0; i < 7U; i++) {
            if (los_ponizej(64) == 0U) { w ^= (uint8_t)(1U << i); }
        }
        if (ham74_dekoduj(w, &s) != d) { z_kodem++; }
    }
    wyslij_tekst("  4000 polbajtow, bit przeklamany z prawdopodobienstwem 1/64:\r\n");
    wyslij_tekst("    blednych bez kodu, blednych z kodem (7,4):");
    liczba(bez);
    liczba(z_kodem);
    nowy_wiersz();
}

int main(void)
{
    start_init();
    rejestr4();
    okresy();
    losowe();
    manchester();
    hamming();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
