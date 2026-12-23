/* Rozdział 18: ile stosu zużywa program.
   Wolny obszar stosu zamalowujemy wzorcem 0xA5, wykonujemy badany fragment i sprawdzamy,
   dokąd wzorzec został zniszczony. Mierzymy cztery rzeczy: samo wywołanie pomiaru,
   łańcuch trzech funkcji, rekurencję o ośmiu poziomach i przerwanie co 1 ms.
   Stos jest w każdej rodzinie zbudowany inaczej, więc funkcje pomiarowe mają cztery wersje. */
#include "start.h"
#include "tyk.h"
#include "sekcja.h"

#define WZORZEC     0xA5U
#if defined(__GNUC__)
#define OSOBNO      __attribute__((noinline))   /* nie wklejaj funkcji w miejsce wywołania */
#else
#define OSOBNO
#endif
#define MARGINES    2U              /* tylu bajtów za wierzchołkiem stosu nie zamalowujemy */

#if defined(__SDCC)                 /* --- 8051: stos w pamięci wewnętrznej, rośnie w górę --- */
#define REKURENCJA  __reentrant     /* bez tego słowa SDCC trzyma zmienne lokalne poza stosem */
static void stos_zamaluj(void)
{
    __idata uint8_t *p = (__idata uint8_t *)(SP + MARGINES);
    while (p != (__idata uint8_t *)0xFF) {
        *p++ = WZORZEC;
    }
    *p = WZORZEC;
}
static uint16_t stos_uzyty(void)    /* najwyższy zniszczony bajt liczony od początku stosu */
{
    extern __idata uint8_t _start__stack;
    __idata uint8_t *p = (__idata uint8_t *)0xFF;
    while (*p == WZORZEC) {
        p--;
    }
    return (uint16_t)(p - &_start__stack + 1);
}

#elif defined(__AVR__)              /* --- AVR: stos na końcu RAM, rośnie w dół --- */
#define REKURENCJA
extern uint8_t __heap_start;        /* pierwszy bajt za zmiennymi */
static void stos_zamaluj(void)
{
    uint8_t *p = &__heap_start;
    while (p < (uint8_t *)(SP - MARGINES)) {
        *p++ = WZORZEC;
    }
}
static uint16_t stos_uzyty(void)    /* od najniższego zniszczonego bajtu do końca RAM */
{
    uint8_t *p = &__heap_start;
    while (*p == WZORZEC) {
        p++;
    }
    return (uint16_t)(RAMEND + 1U - (uint16_t)p);
}

#elif defined(__XC8)                /* --- PIC18: sprzętowy stos powrotów, bez stosu danych --- */
#define BEZ_REKURENCJI
static uint8_t najglebiej;          /* największa zaobserwowana wartość wskaźnika STKPTR */
static void stos_zamaluj(void)
{
    najglebiej = 0;
}
static uint16_t stos_uzyty(void)    /* liczba zajętych poziomów stosu powrotów (z 31) */
{
    return najglebiej;
}

#else                               /* --- Cortex-M: stos na końcu RAM, rośnie w dół --- */
#define REKURENCJA
extern uint32_t _ebss, _estack;     /* symbole ze skryptu linkera */
static void stos_zamaluj(void)
{
    uint8_t *p = (uint8_t *)&_ebss;
    while (p < (uint8_t *)(__get_MSP() - MARGINES)) {
        *p++ = WZORZEC;
    }
}
static uint16_t stos_uzyty(void)
{
    uint8_t *p = (uint8_t *)&_ebss;
    while (*p == WZORZEC) {
        p++;
    }
    return (uint16_t)((uint8_t *)&_estack - p);
}
#endif

/* Wstawiane w najgłębszym miejscu badanego fragmentu. Potrzebne tylko w PIC18:
   stosu sprzętowego nie da się zamalować, więc zapamiętujemy największą wartość STKPTR. */
#if defined(__XC8)
#define ZANOTUJ()   do { \
        if ((STKPTR & 0x1FU) > najglebiej) { najglebiej = STKPTR & 0x1FU; } \
    } while (0)
#else
#define ZANOTUJ()   do { } while (0)
#endif

/* --- badane fragmenty ------------------------------------------------------------------------ */

static volatile uint8_t pochlaniacz;        /* żeby kompilator nie usunął obliczeń */
static volatile uint16_t tykniecia;

void tyk_przerwanie(void)
{
    tykniecia++;
    ZANOTUJ();
}

static OSOBNO uint8_t trzecia(uint8_t x)
{
    volatile uint8_t bufor[8];              /* osiem bajtów zmiennych lokalnych */
    uint8_t i;
    for (i = 0; i < 8; i++) {
        bufor[i] = (uint8_t)(x + i);
    }
    ZANOTUJ();
    return bufor[x & 7U];
}

static OSOBNO uint8_t druga(uint8_t x)
{
    volatile uint8_t bufor[8];
    bufor[0] = trzecia((uint8_t)(x + 1U));
    return (uint8_t)(bufor[0] + x);
}

static OSOBNO uint8_t pierwsza(uint8_t x)
{
    volatile uint8_t bufor[8];
    bufor[0] = druga((uint8_t)(x + 1U));
    return (uint8_t)(bufor[0] + x);
}

#ifndef BEZ_REKURENCJI
static OSOBNO uint16_t suma_do(uint8_t n) REKURENCJA     /* 1 + 2 + ... + n, rekurencyjnie */
{
    volatile uint8_t kopia = n;
    if (n == 0) {
        ZANOTUJ();
        return 0;
    }
    return (uint16_t)(suma_do((uint8_t)(n - 1U)) + kopia);
}
#endif

/* --- wypisywanie ----------------------------------------------------------------------------- */

static void wyslij_liczbe(uint16_t x)
{
    char cyfry[5];
    uint8_t n = 0;
    do {
        cyfry[n++] = (char)('0' + x % 10U);
        x /= 10U;
    } while (x != 0);
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

static void wynik(const char *opis, uint16_t ile)
{
    wyslij_tekst(opis);
    wyslij_liczbe(ile);
    wyslij_tekst("\r\n");
}

int main(void)
{
    uint16_t t;

    start_init();
    pokaz_bajt(0xFF);                       /* próba diod; ostatnie użycie czekaj_ms() */
    czekaj_ms(200);

#if defined(__XC8)
    wyslij_tekst("jednostka: poziomy sprzetowego stosu powrotow (z 31)\r\n");
#else
    wyslij_tekst("jednostka: bajty stosu\r\n");
#endif
    stos_zamaluj();
    ZANOTUJ();
    wynik("sama funkcja main:        ", stos_uzyty());

    stos_zamaluj();
    pochlaniacz = pierwsza(1);
    wynik("lancuch trzech funkcji:   ", stos_uzyty());

#ifndef BEZ_REKURENCJI
    stos_zamaluj();
    pochlaniacz = (uint8_t)suma_do(8);
    wynik("rekurencja, 8 poziomow:   ", stos_uzyty());
    stos_zamaluj();
    pochlaniacz = (uint8_t)suma_do(16);
    wynik("rekurencja, 16 poziomow:  ", stos_uzyty());
#else
    wyslij_tekst("rekurencja:               niedostepna w tym modelu pamieci\r\n");
#endif

    stos_zamaluj();
    tyk_init();
    do {                                    /* poczekaj na kilka przerwań */
        PRZERWANIA_WYLACZ();
        t = tykniecia;
        PRZERWANIA_WLACZ();
    } while (t < 5);
    wynik("przerwanie w petli main:  ", stos_uzyty());

    pokaz_bajt(0x0F);
    while (1) {
    }
}
