/* Rozdział 24: rdzeń PIC18 od środka. Program tylko dla PIC18F45K22 (XC8).
   Pokazuje flagi rejestru STATUS po dodawaniu, banki pamięci danych i koszt dostępu do nich,
   sprzętowy stos powrotów, różnicę między rejestrami PORT i LAT, mnożenie sprzętowe
   i bity konfiguracyjne. Czas mierzy Timer 1 taktowany sygnałem Fosc/4:
   jedno zliczenie to jeden cykl rozkazowy. */
#include <xc.h>
#include "start.h"

/* --- 24.1: flagi po dodawaniu -------------------------------------------------------------------
   W C nie ma dostępu do flag, więc dodajemy w asemblerze i od razu kopiujemy rejestr STATUS.
   Słowo __near umieszcza zmienne w banku dostępowym; instrukcja movff nie zmienia flag. */
static __near uint8_t skladnik, stan;

static uint8_t status_po_dodaniu(uint8_t a, uint8_t b)
{
    skladnik = b;
    WREG = a;
    asm("addwf  _skladnik, w, c");      /* W := W + skladnik; w: wynik do W, c: bank dostępowy */
    asm("movff  STATUS, _stan");        /* stan := STATUS; movff nie zmienia flag */
    return stan;
}

/* --- 24.2: zmienne w banku dostępowym i poza nim ------------------------------------------------ */
static __near volatile uint8_t blisko;          /* bank dostępowy: adres poniżej 0x060 */
static volatile uint8_t w_banku __at(0x100);    /* początek banku 1 */

/* --- 24.2: sprzętowy stos powrotów ---------------------------------------------------------------- */
static uint8_t glebokosc_2(void) { return STKPTR & 0x1F; }
static uint8_t glebokosc_1(void) { return glebokosc_2(); }

/* --- 24.6: odczyt bajtu spod adresu w pamięci programu ----------------------------------------
   Bity konfiguracyjne leżą pod adresami od 0x300000. Kod XC8 zakłada, że najstarszy bajt wskaźnika
   tablicowego jest zerem (program mieści się w 64 KB), więc po odczycie trzeba go wyzerować. */
static uint8_t bajt_programu(uint32_t adres)
{
    TBLPTRU = (uint8_t)(adres >> 16);
    TBLPTRH = (uint8_t)(adres >> 8);
    TBLPTRL = (uint8_t)adres;
    asm("tblrd*");
    TBLPTRU = 0;
    return TABLAT;
}

/* --- pomiar czasu: Timer 1 z zegarem Fosc/4, bez preskalera --------------------------------------- */
#define START()     do { TMR1H = 0; TMR1L = 0; } while (0)
#define STOP()      (TMR1L)

volatile uint8_t  a8 = 200, b8 = 7;
volatile uint16_t a16 = 20000, b16 = 7;
volatile uint32_t a32 = 2000000000UL, b32 = 7;
volatile uint8_t  w8;
volatile uint16_t w16;
volatile uint32_t w32;

static void liczba(const char *przed, uint16_t x)
{
    char cyfry[5];
    uint8_t n = 0;
    wyslij_tekst(przed);
    do {
        cyfry[n++] = (char)('0' + x % 10U);
        x /= 10U;
    } while (x != 0);
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

static void hex8(const char *przed, uint8_t x)
{
    static const char cyfry[] = "0123456789ABCDEF";
    wyslij_tekst(przed);
    wyslij_znak(cyfry[x >> 4]);
    wyslij_znak(cyfry[x & 0x0F]);
}

static void hex16(const char *przed, uint16_t x)
{
    hex8(przed, (uint8_t)(x >> 8));
    hex8("", (uint8_t)x);
}

static void flagi(uint8_t a, uint8_t b)
{
    uint8_t s = status_po_dodaniu(a, b);
    hex8("0x", a);
    hex8(" + 0x", b);
    hex8(" = 0x", (uint8_t)(a + b));
    liczba(":  N=", (s >> 4) & 1);
    liczba(" OV=", (s >> 3) & 1);
    liczba(" Z=", (s >> 2) & 1);
    liczba(" DC=", (s >> 1) & 1);
    liczba(" C=", s & 1);
    wyslij_tekst("\r\n");
}

/* Czas od START() do odczytu licznika, w cyklach rozkazowych (liczy do 65 535) */
static uint16_t stop16(void)
{
    uint8_t l = TMR1L;                  /* odczyt młodszego bajtu zatrzaskuje starszy */
    return ((uint16_t)TMR1H << 8) | l;
}

int main(void)
{
    uint16_t puste, t;

    start_init();

    wyslij_tekst("flagi STATUS po dodawaniu\r\n");
    flagi(0x12, 0x34);
    flagi(0x7F, 0x01);
    flagi(0xFF, 0x01);
    flagi(0x80, 0x80);

    wyslij_tekst("adresy w pamieci danych\r\n");
    hex16("blisko 0x", (uint16_t)&blisko);
    hex16(", w_banku 0x", (uint16_t)&w_banku);
    hex16(", LATD 0x", (uint16_t)&LATD);
    hex16(", ANSELD 0x", (uint16_t)&ANSELD);
    wyslij_tekst("\r\n");

    wyslij_tekst("sprzetowy stos powrotow\r\n");
    liczba("STKPTR w main: ", STKPTR & 0x1F);
    liczba(", dwa wywolania glebiej: ", glebokosc_1());
    wyslij_tekst("\r\n");

    wyslij_tekst("PORT i LAT\r\n");
    ANSELD = 0xFF;                      /* stan po resecie: piny portu D analogowe */
    LATD = 0xF0;
    hex8("piny analogowe: LATD = 0x", LATD);
    hex8(", PORTD = 0x", PORTD);
    PORTDbits.RD0 = 1;                  /* odczyt PORTD, zmiana bitu, zapis */
    hex8("\r\npo PORTDbits.RD0 = 1: LATD = 0x", LATD);
    LATD = 0xF0;
    LATDbits.LATD0 = 1;                 /* odczyt LATD, zmiana bitu, zapis */
    hex8("\r\npo LATDbits.LATD0 = 1: LATD = 0x", LATD);
    wyslij_tekst("\r\n");
    ANSELD = 0x00;
    LATD = 0x00;

    wyslij_tekst("czas w cyklach rozkazowych\r\n");
    T1CON = 0x03;                       /* Timer 1: Fosc/4, preskaler 1, dostęp 16-bitowy, start */
    START(); puste = stop16();
    START(); LATD |= 0x02;          t = stop16(); liczba("LATD |= 0x02: ", t - puste);
    START(); ANSELD |= 0x02;        t = stop16(); liczba("\r\nANSELD |= 0x02: ", t - puste);
    START(); blisko |= 0x02;        t = stop16(); liczba("\r\nblisko |= 0x02: ", t - puste);
    START(); w_banku |= 0x02;       t = stop16(); liczba("\r\nw_banku |= 0x02: ", t - puste);
    START(); w16 = a8 * b8;         t = stop16(); liczba("\r\n8 x 8 bitow: ", t - puste);
    START(); w8 = a8 / b8;          t = stop16(); liczba("\r\n8 / 8 bitow: ", t - puste);
    START(); w16 = a16 * b16;       t = stop16(); liczba("\r\n16 x 16 bitow: ", t - puste);
    START(); w16 = a16 / b16;       t = stop16(); liczba("\r\n16 / 16 bitow: ", t - puste);
    START(); w32 = a32 * b32;       t = stop16(); liczba("\r\n32 x 32 bity: ", t - puste);
    START(); w32 = a32 / b32;       t = stop16(); liczba("\r\n32 / 32 bity: ", t - puste);
    wyslij_tekst("\r\n");
    T1CON = 0x00;
    ANSELD = 0x00;

    wyslij_tekst("mnozenie sprzetowe\r\n");
    w16 = a8 * 100;
    liczba("200 * 100 = ", w16);
    hex8(",  PRODH = 0x", PRODH);
    hex8(", PRODL = 0x", PRODL);
    wyslij_tekst("\r\n");

    wyslij_tekst("bity konfiguracyjne\r\n");
    hex8("CONFIG1H 0x", bajt_programu(0x300001UL));
    hex8(", CONFIG2L 0x", bajt_programu(0x300002UL));
    hex8(", CONFIG2H 0x", bajt_programu(0x300003UL));
    hex8(", CONFIG4L 0x", bajt_programu(0x300006UL));
    hex8("\r\nidentyfikator ukladu 0x", bajt_programu(0x3FFFFFUL));
    hex8("", bajt_programu(0x3FFFFEUL));
    wyslij_tekst("\r\n");

    for (;;) {
        pokaz_bajt(0x0F);
        czekaj_ms(500);
        pokaz_bajt(0x00);
        czekaj_ms(500);
    }
}
