/* Rozdział 53.2: kiedy ufać kompilatorowi. Dziesięć działań zapisanych na dwa sposoby:
   „zwyczajnie” (a) i „ręcznie”, operacjami bitowymi (b). Program mierzy stoperem czas obu
   wersji i sprawdza, czy dają ten sam wynik. Jednostka czasu zależy od układu (stoper.h). */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "stoper.h"
#include "pamiec.h"

#if defined(__GNUC__) && !defined(__XC8)
#define OSOBNO  __attribute__((noinline, noclone))
#else
#define OSOBNO
#endif

/* Argumenty i wynik są zmiennymi volatile: kompilator nie policzy niczego zawczasu */
static volatile uint16_t x16 = 51234U;
static volatile int16_t  s16 = -1234;
static volatile uint8_t  x8 = 0xB5, n = 5;
static volatile uint16_t w;

static const W_FLASH uint8_t maska_bitu[8] = { 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80 };
static const W_FLASH uint8_t jedynek_w_polbajcie[16] = {
    0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4
};

static void razy8_a(void) OSOBNO;
static void razy8_b(void) OSOBNO;
static void przez8_a(void) OSOBNO;
static void przez8_b(void) OSOBNO;
static void reszta16_a(void) OSOBNO;
static void reszta16_b(void) OSOBNO;
static void znak_przez8_a(void) OSOBNO;
static void znak_przez8_b(void) OSOBNO;
static void razy10_a(void) OSOBNO;
static void razy10_b(void) OSOBNO;
static void przez10_a(void) OSOBNO;
static void przez10_b(void) OSOBNO;
static void maska_a(void) OSOBNO;
static void maska_b(void) OSOBNO;
static void bajty_a(void) OSOBNO;
static void bajty_b(void) OSOBNO;
static void jedynki_a(void) OSOBNO;
static void jedynki_b(void) OSOBNO;
static void obrot_a(void) OSOBNO;
static void obrot_b(void) OSOBNO;

static void razy8_a(void)       { w = (uint16_t)(x16 * 8U); }
static void razy8_b(void)       { w = (uint16_t)(x16 << 3); }

static void przez8_a(void)      { w = x16 / 8U; }
static void przez8_b(void)      { w = x16 >> 3; }

static void reszta16_a(void)    { w = x16 % 16U; }
static void reszta16_b(void)    { w = x16 & 15U; }

/* Liczba ze znakiem: dzielenie zaokrągla do zera, przesunięcie w dół – wyniki są różne */
static void znak_przez8_a(void) { w = (uint16_t)(s16 / 8); }
static void znak_przez8_b(void) { w = (uint16_t)(s16 >> 3); }

static void razy10_a(void)      { w = (uint16_t)(x16 * 10U); }
static void razy10_b(void)      { uint16_t x = x16; w = (uint16_t)((x << 3) + (x << 1)); }

/* Dzielenie przez 10 mnożeniem przez odwrotność: 52429 / 2^19 = 0,10000038 (-> 19.4) */
static void przez10_a(void)     { w = x16 / 10U; }
static void przez10_b(void)     { w = (uint16_t)(((uint32_t)x16 * 52429UL) >> 19); }

static void maska_a(void)       { w = (uint8_t)(1U << n); }
static void maska_b(void)       { w = maska_bitu[n]; }

static void bajty_a(void)       { uint16_t x = x16; w = (uint16_t)((x << 8) | (x >> 8)); }
static void bajty_b(void)
{
    uint16_t x = x16;
    uint8_t st = (uint8_t)(x >> 8), ml = (uint8_t)x;

    w = (uint16_t)(((uint16_t)ml << 8) | st);
}

static void jedynki_a(void)                     /* pętla po ośmiu bitach */
{
    uint8_t x = x8, ile = 0, i;

    for (i = 0; i < 8; i++) {
        if (x & 1U) {
            ile++;
        }
        x >>= 1;
    }
    w = ile;
}

static void jedynki_b(void)                     /* dwa odczyty z tablicy (-> 14.3) */
{
    uint8_t x = x8;

    w = (uint8_t)(jedynek_w_polbajcie[x >> 4] + jedynek_w_polbajcie[x & 0x0FU]);
}

static void obrot_a(void)                       /* obrót w lewo o n: idiom z 14.6 */
{
    uint8_t x = x8, k = n;

    w = (uint8_t)((x << k) | (x >> (8U - k)));
}

static void obrot_b(void)                       /* to samo bit po bicie */
{
    uint8_t x = x8, k = n;

    while (k--) {
        x = (uint8_t)((x << 1) | (x >> 7));
    }
    w = x;
}

static uint32_t narzut;

static uint32_t mierz(void (*dzialanie)(void)) OSOBNO;
static uint32_t mierz(void (*dzialanie)(void))
{
    STOPER_START();
    dzialanie();
    STOPER_STOP();
    return stoper_wynik() - narzut;
}

static void pusta(void) OSOBNO;
static void pusta(void)         { }

static void para(const char *nazwa, void (*a)(void), void (*b)(void))
{
    uint32_t ta, tb;
    uint16_t wa, wb;

    ta = mierz(a);
    wa = w;
    tb = mierz(b);
    wb = w;
    wyslij_tekst(nazwa);
    wyslij_liczbe(ta, 6);
    wyslij_liczbe(tb, 6);
    wyslij_liczbe(wa, 7);
    wyslij_liczbe(wb, 7);
    wyslij_tekst((wa == wb) ? "\r\n" : "  rozne wyniki\r\n");
}

int main(void)
{
    start_init();
    stoper_init();
    wyslij_tekst("jednostka: " STOPER_JEDNOSTKA "\r\n");
    narzut = mierz(pusta);
    wyslij_tekst("dzialanie            czas a czas b wynik a wynik b\r\n");
    para("x * 8    | x << 3   ", razy8_a, razy8_b);
    para("x / 8    | x >> 3   ", przez8_a, przez8_b);
    para("x % 16   | x & 15   ", reszta16_a, reszta16_b);
    para("s / 8    | s >> 3   ", znak_przez8_a, znak_przez8_b);
    para("x * 10   | przesun. ", razy10_a, razy10_b);
    para("x / 10   | odwrotn. ", przez10_a, przez10_b);
    para("1 << n   | tablica  ", maska_a, maska_b);
    para("bajty    | recznie  ", bajty_a, bajty_b);
    para("jedynki  | tablica  ", jedynki_a, jedynki_b);
    para("obrot    | petla    ", obrot_a, obrot_b);
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
