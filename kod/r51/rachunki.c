/* Rozdział 51.3–51.4: wydruki do tekstu rozdziału. Program nie używa sprzętu poza UART-em
   zestawu, więc wynik jest taki sam na każdym układzie.
     A – częstotliwość z liczby okresów i czasu: rachunek naiwny w 32 bitach i dwa poprawne
     B – starsza część znacznika czasu z różnicy ze znakiem
     C – cztery cyfry znaczące: zaokrąglenie jednym dzieleniem i (błędne) po jednej cyfrze */
#include <stdint.h>
#include "start.h"
#include "pamiec.h"
#include "rachunek.h"
#include "rachunek_inne.h"

static void wyslij_liczbe(uint32_t x, uint8_t szerokosc)        /* dziesiętnie, do prawej */
{
    char cyfry[10];
    uint8_t n = 0;

    do {
        cyfry[n++] = (char)('0' + (uint8_t)(x % 10UL));
        x /= 10UL;
    } while (x != 0);
    while (szerokosc > n) {
        wyslij_znak(' ');
        szerokosc--;
    }
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

static void wyslij_hex32(uint32_t x)
{
    uint8_t i;

    for (i = 0; i < 8; i++) {
        uint8_t c = (uint8_t)(x >> 28);
        wyslij_znak((char)(c < 10 ? '0' + c : 'A' + c - 10));
        x <<= 4;
    }
}

/* Rachunek naiwny: mnożymy przed dzieleniem, a iloczyn gubi starsze bity (-> 6.6) */
static uint32_t czest_naiwna(uint16_t dn, uint32_t dt)
{
    uint32_t iloczyn = (uint32_t)dn * (uint32_t)F_LICZNIKA;

    iloczyn *= (uint32_t)1000;          /* tu znikają starsze bity */
    return iloczyn / dt;
}

typedef struct {
    uint16_t dn;
    uint32_t dt;
} odcinek_t;

static const W_FLASH odcinek_t odcinki[] = {
    {    1, 2500000UL },    /* 0,8 Hz */
    {    1, 1000000UL },    /* 2 Hz: największy iloczyn, który jeszcze się mieści */
    {    2, 1000000UL },    /* 4 Hz */
    {   25, 1000000UL },    /* 50 Hz */
    {  220,  999999UL },    /* 440 Hz */
    {  500, 1000039UL },    /* 999,961 Hz */
    {  750,  999999UL },    /* 1500 Hz */
    { 2001, 1000500UL },    /* 4 kHz: najwięcej okresów w jednym oknie */
    {    3, 7000000UL },    /* 0,857 142 9 Hz: wynik z nieskończonym rozwinięciem */
    { 2147,     500UL }     /* 8,588 MHz: nie mieści się w milihercach */
};
#define ODCINKOW    (sizeof(odcinki) / sizeof(odcinki[0]))

/* Znacznik czasu: 32 bity z licznika programowego i 16 bitów zapisanych przez sprzęt */
static uint32_t znacznik(uint32_t czas, uint16_t przechwyt)
{
    return czas + (uint32_t)(int32_t)(int16_t)(uint16_t)(przechwyt - (uint16_t)czas);
}

typedef struct {
    uint32_t czas;
    uint16_t przechwyt;
} proba_t;

static const W_FLASH proba_t proby[] = {
    { 0x00012345UL, 0x2400U },      /* zbocze po odczycie licznika */
    { 0x00012345UL, 0x2300U },      /* zbocze przed odczytem */
    { 0x0002FFF0UL, 0x0010U },      /* zbocze już po przewinięciu licznika 16-bitowego */
    { 0x00030010UL, 0xFFF0U },      /* zbocze jeszcze przed przewinięciem */
    { 0xFFFFFFF0UL, 0x0010U },      /* przewija się także licznik 32-bitowy */
    { 0x00030000UL, 0x7FFFU },      /* najdalej do przodu: 16,4 ms */
    { 0x00030000UL, 0x8000U }       /* najdalej wstecz */
};
#define PROB    (sizeof(proby) / sizeof(proby[0]))

static const W_FLASH uint32_t wartosci[] = {
    0UL, 787UL, 999UL, 1000UL, 9999UL, 10000UL, 12345UL, 50000UL, 99994UL, 99995UL,
    123446UL, 440000UL, 999949UL, 999950UL, 999961UL, 1499950UL, 2499985UL, 4000000000UL
};
#define WARTOSCI    (sizeof(wartosci) / sizeof(wartosci[0]))

static void wyslij_wskazanie(const wskazanie_t *w)
{
    uint8_t i;

    for (i = 4; i > 0; i--) {
        wyslij_znak((char)('0' + w->cyfra[i - 1U]));
        if (i - 1U == w->kropka) {
            wyslij_znak('.');
        }
    }
    wyslij_tekst(w->przedrostek == 0 ? " Hz " : (w->przedrostek == 1U ? " kHz" : " MHz"));
}

/* Zaokrąglanie po jednej cyfrze: wygląda niewinnie, a zaokrągla dwa razy */
static uint16_t po_jednej_cyfrze(uint32_t v)
{
    while (v >= 10000UL) {
        v = (v + 5UL) / 10UL;
    }
    return (uint16_t)v;
}

int main(void)
{
    uint8_t i;
    wskazanie_t w;

    start_init();
    wyslij_tekst("A: okresy, zliczenia, naiwnie, pisemnie (odejmowanie), pisemnie (dzielenie)\r\n");
    for (i = 0; i < ODCINKOW; i++) {
        uint16_t dn = odcinki[i].dn;
        uint32_t dt = odcinki[i].dt;

        wyslij_liczbe(dn, 6);
        wyslij_liczbe(dt, 9);
        wyslij_liczbe(czest_naiwna(dn, dt), 12);
        wyslij_liczbe(czest_mhz(dn, dt), 12);
        wyslij_liczbe(czest_mhz_dziel(dn, dt), 12);
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("B: licznik programu, przechwycone 16 bitow, znacznik\r\n");
    for (i = 0; i < PROB; i++) {
        wyslij_tekst("  ");
        wyslij_hex32(proby[i].czas);
        wyslij_tekst("  ");
        wyslij_hex32(proby[i].przechwyt);
        wyslij_tekst("  ");
        wyslij_hex32(znacznik(proby[i].czas, proby[i].przechwyt));
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("C: wartosc [mHz], wskazanie, mantysa po jednej cyfrze\r\n");
    for (i = 0; i < WARTOSCI; i++) {
        uint32_t v = wartosci[i];
        uint16_t m;

        wyslij_liczbe(v, 12);
        wyslij_tekst("  ");
        na_wskazanie(v, WYKL_MHZ, &w);
        wyslij_wskazanie(&w);
        m = (uint16_t)(w.cyfra[3] * 1000U + w.cyfra[2] * 100U + w.cyfra[1] * 10U + w.cyfra[0]);
        wyslij_liczbe(po_jednej_cyfrze(v), 7);
        wyslij_tekst(m == po_jednej_cyfrze(v) ? "" : "  <- inaczej");
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
