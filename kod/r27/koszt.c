/* Rozdział 27: to samo działanie na czterech rdzeniach.
   Program mierzy timerem czas kilkunastu prostych działań i wypisuje go w jednostce właściwej
   dla układu: takty zegara (STC8H, ATmega328P, Blue Pill) albo cykle rozkazowe (PIC18F45K22).
   Na końcu wypisuje rozmiary typów i kolejność bajtów (tabela zbiorcza z podrozdziału 27.5). */
#include <limits.h>
#include <stdint.h>
#include "start.h"

/* ---------- część zależna od układu: dioda 0 linijki i stoper ---------------------------------- */
#if defined(__SDCC)                                     /* STC8H8K64U */
#include "stc8h.h"
#define OSOBNO
#define JEDNOSTKA           "takty zegara (symulator s51: cykle maszynowe)"
#define DIODA_WLACZ()       (P2_0 = 1)
#define DIODA_PRZELACZ()    (P2_0 = !P2_0)
#define STOPER_START()      do { TH0 = 0; TL0 = 0; TR0 = 1; } while (0)
#define STOPER_STOP()       (TR0 = 0)

static void stoper_init(void)
{
    TMOD = (TMOD & 0xF0) | 0x01;        /* Timer 0: tryb 1, licznik 16-bitowy */
    AUXR |= 0x80;                       /* Timer 0 liczy takty zegara, a nie zegar / 12 */
}

static uint16_t stoper_wynik(void)
{
    return ((uint16_t)TH0 << 8) | TL0;
}

#elif defined(__AVR__)                                  /* ATmega328P */
#include <avr/io.h>
#define OSOBNO              __attribute__((noinline, noclone))
#define JEDNOSTKA           "takty zegara"
#define DIODA_WLACZ()       (PORTB |= 0x01)
#define DIODA_PRZELACZ()    (PINB = 0x01)
#define STOPER_START()      do { TCNT1 = 0; TCCR1B = 0x01; } while (0)
#define STOPER_STOP()       do { stoper_t = TCNT1; TCCR1B = 0x00; } while (0)

static uint16_t stoper_t;

static void stoper_init(void)
{
    TCCR1A = 0x00;                      /* Timer 1: tryb zwykły, zegar bez preskalera */
}

static uint16_t stoper_wynik(void)
{
    return stoper_t;
}

#elif defined(__XC8)                                    /* PIC18F45K22 */
#include <xc.h>
#define OSOBNO
#define JEDNOSTKA           "cykle rozkazowe (1 cykl = 4 takty zegara)"
#define DIODA_WLACZ()       (LATD |= 0x01)
#define DIODA_PRZELACZ()    (LATD ^= 0x01)
#define STOPER_START()      do { TMR1H = 0; TMR1L = 0; T1CONbits.TMR1ON = 1; } while (0)
#define STOPER_STOP()       (T1CONbits.TMR1ON = 0)

static void stoper_init(void)
{
    T1CON = 0x02;                       /* Timer 1: zegar Fosc/4, dostęp 16-bitowy, zatrzymany */
}

static uint16_t stoper_wynik(void)
{
    uint8_t l = TMR1L;                  /* odczyt młodszego bajtu zatrzaskuje starszy */
    return ((uint16_t)TMR1H << 8) | l;
}

#else                                                   /* Blue Pill */
#include "stm32f103xb.h"
#define OSOBNO              __attribute__((noinline, noclone))
#define JEDNOSTKA           "takty zegara"
#define DIODA_WLACZ()       (GPIOA->BSRR = 0x01)
#define DIODA_PRZELACZ()    (GPIOA->ODR ^= 0x01)
#define STOPER_START()      (stoper_t0 = SysTick->VAL)
#define STOPER_STOP()       (stoper_t0 = (stoper_t0 - SysTick->VAL) & 0xFFFFFFU)

static uint32_t stoper_t0;

static void stoper_init(void)
{
    SysTick->LOAD = 0xFFFFFF;           /* SysTick liczy w dół takty zegara rdzenia; okres 2^24 */
    SysTick->VAL = 0;                   /* po tej zmianie czekaj_ms() przestaje odmierzać 1 ms */
}

static uint16_t stoper_wynik(void)
{
    return (uint16_t)stoper_t0;
}
#endif

/* ---------- mierzone działania ------------------------------------------------------------------
   Argumenty i wyniki są zmiennymi volatile w pamięci RAM: kompilator musi je odczytać, policzyć
   i zapisać, tak jak w zwykłym programie. */
static volatile uint8_t  a8 = 200, b8 = 100, c8, n = 5;
static volatile uint16_t a16 = 50000U, b16 = 123, c16;
static volatile uint32_t a32 = 123456789UL, b32 = 1000, c32;

static void pusta(void) OSOBNO;
static void dioda_wlacz(void) OSOBNO;
static void dioda_przelacz(void) OSOBNO;
static void dodaj8(void) OSOBNO;
static void dodaj16(void) OSOBNO;
static void dodaj32(void) OSOBNO;
static void przesun32_o_1(void) OSOBNO;
static void przesun32_o_n(void) OSOBNO;
static void mnoz8(void) OSOBNO;
static void mnoz16(void) OSOBNO;
static void mnoz32(void) OSOBNO;
static void dziel16(void) OSOBNO;
static void dziel32(void) OSOBNO;
static void porownaj32(void) OSOBNO;

static void pusta(void)             { }
static void dioda_wlacz(void)       { DIODA_WLACZ(); }
static void dioda_przelacz(void)    { DIODA_PRZELACZ(); }
static void dodaj8(void)            { c8 = a8 + b8; }
static void dodaj16(void)           { c16 = a16 + b16; }
static void dodaj32(void)           { c32 = a32 + b32; }
static void przesun32_o_1(void)     { c32 = a32 << 1; }
static void przesun32_o_n(void)     { c32 = a32 << n; }
static void mnoz8(void)             { c16 = a8 * b8; }
static void mnoz16(void)            { c16 = a16 * b16; }
static void mnoz32(void)            { c32 = a32 * b32; }
static void dziel16(void)           { c16 = a16 / b16; }
static void dziel32(void)           { c32 = a32 / b32; }
static void porownaj32(void)        { c8 = (a32 < b32); }

#if defined(__arm__)                /* trzy drogi do tego samego bitu, tylko Blue Pill */
#define ALIAS_BITU(adres, bit) \
    (*(volatile uint32_t *)(0x42000000UL + ((uint32_t)(adres) - 0x40000000UL) * 32U + (bit) * 4U))
static void bit_przez_odr(void) OSOBNO;
static void bit_przez_alias(void) OSOBNO;
static void bit_przez_odr(void)     { GPIOA->ODR |= 0x01; }
static void bit_przez_alias(void)   { ALIAS_BITU(&GPIOA->ODR, 0) = 1; }
#endif

/* ---------- pomiar -------------------------------------------------------------------------------
   Stoper obejmuje wywołanie funkcji i powrót z niej. Ten sam narzut ma funkcja pusta,
   więc odejmujemy jej czas i zostaje czas samego działania. */
static uint16_t czas_pustej;

static uint16_t mierz(void (*dzialanie)(void)) OSOBNO;
static uint16_t mierz(void (*dzialanie)(void))
{
    STOPER_START();
    dzialanie();
    STOPER_STOP();
    return stoper_wynik();
}

static void liczba(const char *przed, uint32_t x)
{
    char cyfry[10];
    uint8_t ile = 0;
    wyslij_tekst(przed);
    do {
        cyfry[ile++] = (char)('0' + (uint8_t)(x % 10U));
        x /= 10U;
    } while (x != 0);
    while (ile > 0) {
        wyslij_znak(cyfry[--ile]);
    }
}

static void wiersz(const char *nazwa, void (*dzialanie)(void))
{
    uint16_t t = mierz(dzialanie);
    liczba(nazwa, (uint16_t)(t - czas_pustej));
    wyslij_tekst("\r\n");
}

static void hex8(uint8_t x)
{
    static const char cyfry[] = "0123456789ABCDEF";
    wyslij_znak(cyfry[x >> 4]);
    wyslij_znak(cyfry[x & 0x0F]);
}

int main(void)
{
    static volatile uint32_t wzor = 0x12345678UL;
    static volatile int16_t ujemna = -8;
    const volatile uint8_t *bajt = (const volatile uint8_t *)&wzor;
    uint8_t i;

    start_init();
    czekaj_ms(1);
    stoper_init();
    wyslij_tekst("jednostka: " JEDNOSTKA "\r\n");
    czas_pustej = mierz(pusta);
    liczba("wywolanie pustej funkcji   ", czas_pustej);
    wyslij_tekst("\r\n");

    wiersz("wlacz diode                ", dioda_wlacz);
    wiersz("przelacz diode             ", dioda_przelacz);
#if defined(__arm__)
    wiersz("  to samo: ODR |= 1        ", bit_przez_odr);
    wiersz("  to samo: alias bitu      ", bit_przez_alias);
#endif
    wiersz("c8  = a8  + b8             ", dodaj8);
    wiersz("c16 = a16 + b16            ", dodaj16);
    wiersz("c32 = a32 + b32            ", dodaj32);
    wiersz("c32 = a32 << 1             ", przesun32_o_1);
    wiersz("c32 = a32 << n   (n = 5)   ", przesun32_o_n);
    wiersz("c16 = a8  * b8             ", mnoz8);
    wiersz("c16 = a16 * b16            ", mnoz16);
    wiersz("c32 = a32 * b32            ", mnoz32);
    wiersz("c16 = a16 / b16            ", dziel16);
    wiersz("c32 = a32 / b32            ", dziel32);
    wiersz("c8  = a32 < b32            ", porownaj32);

    liczba("wyniki: ", c8);
    liczba(" ", c16);
    liczba(" ", c32);
    wyslij_tekst("\r\n");

    liczba("sizeof: char ", sizeof(char));
    liczba(", short ", sizeof(short));
    liczba(", int ", sizeof(int));
    liczba(", long ", sizeof(long));
    liczba(", long long ", sizeof(long long));
    liczba(", wskaznik ", sizeof(uint8_t *));
    wyslij_tekst("\r\n");

    wyslij_tekst("bajty liczby 0x12345678 od najnizszego adresu:");
    for (i = 0; i < 4; i++) {
        wyslij_znak(' ');
        hex8(bajt[i]);
    }
    wyslij_tekst("\r\n");
#if CHAR_MIN < 0
    wyslij_tekst("char: ze znakiem");
#else
    wyslij_tekst("char: bez znaku");
#endif
    wyslij_tekst((ujemna >> 1) == -4 ? ", -8 >> 1 = -4\r\n" : ", -8 >> 1 nie daje -4\r\n");

    pokaz_bajt((uint8_t)(sizeof(int) * 8));
    for (;;) {
    }
}
