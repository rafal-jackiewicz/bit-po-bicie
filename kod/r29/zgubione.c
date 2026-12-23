/* Rozdział 29.9: zgubione przerwanie przy kasowaniu flagi.
   Część 1 liczy na modelu: rejestr flag jest zmienną, a funkcja po_zapisie() mówi, co w nim
   zostanie po zapisie, zależnie od rodzaju bitów (-> 15.7). Wynik jest ten sam na każdym układzie.
   Część 2 robi to samo na prawdziwych flagach dwóch źródeł z zrodla.h: oba zgłaszają się przy
   wyłączonych przerwaniach, kasujemy flagę źródła 1 i sprawdzamy, czy flaga źródła 2 przetrwała.
   Uwaga: symulatory simavr i Renode nie odwzorowują kasowania flag zapisem jedynki,
   więc część 2 dla ATmega328P i Blue Pill ma sens tylko na płytce. */
#include <stdint.h>
#include "start.h"
#include "zrodla.h"

static volatile uint8_t maska_1;        /* maska flagi źródła 1; volatile: kompilator jej nie zna */

#if defined(__SDCC)                     /* IE0 = TCON.1, IE1 = TCON.3: zwykłe bity */
#define MASKA_1             0x02
#define KASUJ_1_ZLE()       (TCON &= ~maska_1)
#define KASUJ_1_DOBRZE()    (IE0 = 0)
#define CZEKA_2()           (IE1)
#define KASUJ_OBIE()        do { IE0 = 0; IE1 = 0; } while (0)
#elif defined(__AVR__)                  /* EIFR: INTF1 = bit 1, INTF0 = bit 0; jedynka kasuje */
#define MASKA_1             0x02
#define KASUJ_1_ZLE()       (EIFR |= maska_1)
#define KASUJ_1_DOBRZE()    (EIFR = maska_1)
#define CZEKA_2()           (EIFR & 0x01)
#define KASUJ_OBIE()        (EIFR = 0x03)
#elif defined(__XC8)                    /* INT1IF = INTCON3.0, INT0IF = INTCON.1: zwykłe bity */
#define MASKA_1             0x01
#define KASUJ_1_ZLE()       (INTCON3 &= ~maska_1)
#define KASUJ_1_DOBRZE()    (INTCON3bits.INT1IF = 0)
#define CZEKA_2()           (INTCONbits.INT0IF)
#define KASUJ_OBIE()        do { INTCON3bits.INT1IF = 0; INTCONbits.INT0IF = 0; } while (0)
#else                                   /* EXTI->PR: bit 0 i bit 1; kasuje zapis jedynki */
#define MASKA_1             0x01
#define KASUJ_1_ZLE()       (EXTI->PR |= maska_1)
#define KASUJ_1_DOBRZE()    (EXTI->PR = maska_1)
#define CZEKA_2()           (EXTI->PR & 0x02)
#define KASUJ_OBIE()        (EXTI->PR = 0x03)
#endif

/* ---------- część 1: model rejestru flag ---------- */
#define ZWYKLY      0       /* bit przyjmuje to, co zapisano */
#define KASUJE_1    1       /* zapis jedynki kasuje, zapis zera nic nie zmienia */
#define KASUJE_0    2       /* zapis zera kasuje, zapis jedynki nic nie zmienia */

static uint8_t po_zapisie(uint8_t rodzaj, uint8_t stan, uint8_t zapis)
{
    if (rodzaj == KASUJE_1) {
        return stan & (uint8_t)~zapis;
    }
    if (rodzaj == KASUJE_0) {
        return stan & zapis;
    }
    return zapis;
}

static void hex(uint8_t x)
{
    static const char cyfry[] = "0123456789ABCDEF";
    wyslij_tekst("0x");
    wyslij_znak(cyfry[x >> 4]);
    wyslij_znak(cyfry[x & 0x0F]);
}

/* Kasujemy flagę z bitu 0. Przed zapisem czekają flagi "stan"; między odczytem a zapisem
   sprzęt ustawia jeszcze flagi "nowe". Operacja: '|' to r |= m, '&' to r &= ~m,
   '=' to r = m, '~' to r = ~m. */
static void proba(const char *opis, uint8_t rodzaj, char operacja, uint8_t nowe)
{
    const uint8_t m = 0x01;
    uint8_t stan = 0x03, odczyt, zapis;

    odczyt = stan;                      /* odczyt rejestru (dla '=' i '~' niepotrzebny) */
    stan |= nowe;                       /* sprzęt ustawia nową flagę */
    switch (operacja) {
    case '|': zapis = odczyt | m; break;
    case '&': zapis = odczyt & (uint8_t)~m; break;
    case '=': zapis = m; break;
    default:  zapis = (uint8_t)~m; break;
    }
    stan = po_zapisie(rodzaj, stan, zapis);
    wyslij_tekst(opis);
    hex(stan);
    wyslij_tekst("\r\n");
}

static void model(void)
{
    wyslij_tekst("czekaja flagi 0x03, kasujemy bit 0; poprawny wynik 0x02 (z nowa flaga 0x06)\r\n");
    proba("jedynka kasuje, r |= m:              ", KASUJE_1, '|', 0x00);
    proba("jedynka kasuje, r = m:               ", KASUJE_1, '=', 0x00);
    proba("jedynka kasuje, r = m, nowa flaga:   ", KASUJE_1, '=', 0x04);
    proba("zero kasuje, r &= ~m:                ", KASUJE_0, '&', 0x00);
    proba("zero kasuje, r &= ~m, nowa flaga:    ", KASUJE_0, '&', 0x04);
    proba("zero kasuje, r = ~m, nowa flaga:     ", KASUJE_0, '~', 0x04);
    proba("zwykly bit, r &= ~m:                 ", ZWYKLY, '&', 0x00);
    proba("zwykly bit, r &= ~m, nowa flaga:     ", ZWYKLY, '&', 0x04);
}

/* ---------- część 2: prawdziwe flagi ---------- */
OBSLUGA_1
{
    KASUJ_1();
}

OBSLUGA_2
{
    KASUJ_2();
}

static void wynik(const char *opis)
{
    wyslij_tekst(opis);
    wyslij_tekst(CZEKA_2() ? "flaga 2 czeka\r\n" : "flaga 2 ZGUBIONA\r\n");
    KASUJ_OBIE();
}

int main(void)
{
    start_init();
    model();
    ZRODLA_INIT();
    PRZERWANIA_WYLACZ();                /* przerwania wyłączone: flagi czekają */
    maska_1 = MASKA_1;

    WYZWOL_1();
    WYZWOL_2();
    KASUJ_1_ZLE();
    wynik("sprzet, odczyt-modyfikacja-zapis: ");

    WYZWOL_1();
    WYZWOL_2();
    KASUJ_1_DOBRZE();
    wynik("sprzet, zapis samej maski:        ");
    for (;;) {
    }
}
