/* Rozdział 26: przyczyna resetu, częstotliwość zegara odczytana z rejestrów i zmiana zegara
   w trakcie pracy programu. Po zmianie program przelicza dzielnik UART, ale celowo nie poprawia
   funkcji czekaj_ms: zmianę tempa migania diod widać gołym okiem. */
#include "start.h"
#include "zegar.h"

static void liczba(uint32_t x)
{
    char bufor[11];
    uint8_t i = 10;

    bufor[10] = '\0';
    do {
        bufor[--i] = (char)('0' + x % 10U);
        x /= 10U;
    } while (x != 0);
    wyslij_tekst(&bufor[i]);
}

static void hex8(uint8_t x)
{
    static const char CYFRY[] = "0123456789ABCDEF";

    wyslij_znak(CYFRY[x >> 4]);
    wyslij_znak(CYFRY[x & 0x0FU]);
}

static void wypisz_przyczyne(uint8_t p)
{
    if (p & RESET_ZASILANIE) { wyslij_tekst(" zasilanie"); }
    if (p & RESET_SPADEK)    { wyslij_tekst(" spadek-napiecia"); }
    if (p & RESET_PIN)       { wyslij_tekst(" pin"); }
    if (p & RESET_WATCHDOG)  { wyslij_tekst(" watchdog"); }
    if (p & RESET_PROGRAM)   { wyslij_tekst(" program"); }
    if (p & RESET_INNY)      { wyslij_tekst(" nierozpoznana"); }
    wyslij_tekst("\r\n");
}

/* === STC8H8K64U ========================================================================== */
#if defined(__SDCC)
#include "stc8h.h"
#define F_GLOWNY    24000000UL      /* częstotliwość ustawiona w programie wgrywającym */

static uint8_t rejestr_pcon, rejestr_wdt;

static void zapamietaj_reset(void)
{
    rejestr_pcon = PCON;
    rejestr_wdt = WDT_CONTR;
    PCON &= ~0x30;                  /* skasuj POF i LVDF */
    WDT_CONTR &= 0x7F;              /* skasuj WDT_FLAG */
    P_SW2 |= EAXFR;                 /* odsłoń rejestry rozszerzone, w tym CLKDIV */
}

static uint8_t przyczyna(void)
{
    wyslij_tekst("PCON=0x");
    hex8(rejestr_pcon);
    wyslij_tekst(" WDT_CONTR=0x");
    hex8(rejestr_wdt);
    wyslij_tekst(":");
    return stc8h_przyczyna(rejestr_pcon, rejestr_wdt);
}

static uint32_t zegar_hz(void)
{
    wyslij_tekst("CLKDIV=");
    liczba(CLKDIV);
    return stc8h_zegar_hz(F_GLOWNY, CLKDIV);
}

static void zmien_zegar(void)
{
    CLKDIV = 2;                     /* 24 MHz / 2 = 12 MHz */
    TL1 = 0xC8;                     /* 65536 - 12 000 000 / (4 * 9600) = 65223,5; bierzemy 65224 */
    TH1 = 0xFE;
}

/* === ATmega328P ========================================================================== */
#elif defined(__AVR__)
#include <avr/io.h>
#define F_ZRODLA    16000000UL      /* kwarc na płytce */

static uint8_t rejestr_mcusr;

static void zapamietaj_reset(void)
{
    rejestr_mcusr = MCUSR;
    MCUSR = 0;                      /* skasuj flagi, żeby następny reset był rozpoznawalny */
}

static uint8_t przyczyna(void)
{
    wyslij_tekst("MCUSR=0x");
    hex8(rejestr_mcusr);
    wyslij_tekst(":");
    return avr_przyczyna(rejestr_mcusr);
}

static uint32_t zegar_hz(void)
{
    wyslij_tekst("CLKPR=0x");
    hex8(CLKPR);
    return avr_zegar_hz(F_ZRODLA, CLKPR);
}

static void zmien_zegar(void)
{
    CLKPR = 0x80;                   /* krok 1: sam bit CLKPCE */
    CLKPR = 0x01;                   /* krok 2, najdalej 4 takty później: podział przez 2 */
    UBRR0 = 51;                     /* 8 000 000 / (16 * 9600) - 1 = 51,08 */
}

/* === PIC18F45K22 ========================================================================= */
#elif defined(__XC8)
#include <xc.h>

static uint8_t rejestr_rcon;

static void zapamietaj_reset(void)
{
    rejestr_rcon = RCON;
    RCON |= 0x13;                   /* ustaw RI, POR i BOR: jedynka znaczy „nie wystąpił” */
    CLRWDT();                       /* bit TO wraca do jedynki tylko po CLRWDT */
}

static uint8_t przyczyna(void)
{
    wyslij_tekst("RCON=0x");
    hex8(rejestr_rcon);
    wyslij_tekst(":");
    return pic_przyczyna(rejestr_rcon);
}

static uint32_t zegar_hz(void)
{
    wyslij_tekst("OSCCON=0x");
    hex8(OSCCON);
    wyslij_tekst(" OSCTUNE=0x");
    hex8(OSCTUNE);
    return pic_zegar_hz(OSCCON, OSCTUNE);
}

static void zmien_zegar(void)
{
    uint16_t limit = 20000;

    OSCTUNEbits.PLLEN = 1;          /* 16 MHz * 4 = 64 MHz */
    while (!OSCCON2bits.PLLRDY && --limit) {    /* czekaj na pętlę PLL, ale nie w nieskończoność */
    }
    SPBRGH1 = 0x06;                 /* 64 000 000 / (4 * 9600) - 1 = 1665,7; bierzemy 1666 */
    SPBRG1 = 0x82;
}

/* === Blue Pill (STM32F103C8T6) =========================================================== */
#else
#include "stm32f103xb.h"
#define F_HSE       8000000UL       /* kwarc na płytce */

static uint32_t rejestr_csr;

static void zapamietaj_reset(void)
{
    rejestr_csr = RCC->CSR;
    RCC->CSR |= RCC_CSR_RMVF;       /* skasuj wszystkie flagi przyczyny */
}

static uint8_t przyczyna(void)
{
    wyslij_tekst("RCC_CSR=0x");
    hex8((uint8_t)(rejestr_csr >> 24));
    hex8((uint8_t)(rejestr_csr >> 16));
    hex8((uint8_t)(rejestr_csr >> 8));
    hex8((uint8_t)rejestr_csr);
    wyslij_tekst(":");
    return stm32_przyczyna(rejestr_csr);
}

static uint32_t zegar_hz(void)
{
    zegary_t z;

    f103_zegary(RCC->CFGR, F_HSE, &z);
    wyslij_tekst("HCLK ");
    liczba(z.hclk);
    wyslij_tekst(", PCLK1 ");
    liczba(z.pclk1);
    wyslij_tekst(", PCLK2 ");
    liczba(z.pclk2);
    wyslij_tekst(", timery ");
    liczba(z.tim_apb1);
    return z.sysclk;
}

/* Czeka, aż bity wskazane maską przyjmą żądaną wartość. Zwraca 0, gdy się nie doczekała. */
static uint8_t doczekaj(volatile uint32_t *rejestr, uint32_t maska, uint32_t wartosc)
{
    uint32_t limit = 100000;

    while ((*rejestr & maska) != wartosc) {
        if (--limit == 0) {
            return 0;
        }
    }
    return 1;
}

/* Przejście z generatora HSI 8 MHz na kwarc 8 MHz i pętlę PLL: 8 MHz * 9 = 72 MHz */
static uint8_t zegar_72mhz(void)
{
    RCC->CR |= RCC_CR_HSEON;                                    /* 1. włącz generator kwarcowy */
    if (!doczekaj(&RCC->CR, RCC_CR_HSERDY, RCC_CR_HSERDY)) {
        return 0;                                               /* kwarc nie ruszył: zostaje HSI */
    }
    FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY)              /* 2. pamięć Flash: dwa cykle */
               | FLASH_ACR_LATENCY_1;                           /*    oczekiwania (pole = 010) */
    RCC->CFGR = (RCC->CFGR & ~(RCC_CFGR_PLLMULL | RCC_CFGR_PLLXTPRE
                               | RCC_CFGR_PPRE1 | RCC_CFGR_ADCPRE))
              | RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9             /* 3. PLL: kwarc razy 9 */
              | RCC_CFGR_PPRE1_DIV2                             /*    APB1: 72 / 2 = 36 MHz */
              | RCC_CFGR_ADCPRE_DIV6;                           /*    ADC: 72 / 6 = 12 MHz */
    RCC->CR |= RCC_CR_PLLON;                                    /* 4. włącz PLL i czekaj */
    if (!doczekaj(&RCC->CR, RCC_CR_PLLRDY, RCC_CR_PLLRDY)) {
        return 0;
    }
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;   /* 5. przełącz zegar systemowy */
    return doczekaj(&RCC->CFGR, RCC_CFGR_SWS, RCC_CFGR_SWS_PLL);
}

static void zmien_zegar(void)
{
    if (zegar_72mhz()) {
        USART1->BRR = 7500;         /* 72 000 000 / 9600 = 7500; USART1 leży na APB2 */
    } else {
        wyslij_tekst("zmiana zegara nieudana\r\n");
    }
}
#endif

static void migaj(uint8_t ile)
{
    while (ile--) {
        pokaz_bajt(0x0F);
        czekaj_ms(250);
        pokaz_bajt(0x00);
        czekaj_ms(250);
    }
}

static void pokaz_zegar(const char *opis)
{
    uint32_t f;

    wyslij_tekst(opis);
    f = zegar_hz();                 /* wypisuje rejestry i zwraca częstotliwość */
    wyslij_tekst(" -> ");
    liczba(f);
    wyslij_tekst(" Hz\r\n");
}

int main(void)
{
    zapamietaj_reset();             /* najpierw odczyt flag: dalszy kod mógłby je zatrzeć */
    start_init();

    wyslij_tekst("przyczyna resetu: ");
    wypisz_przyczyne(przyczyna());

    pokaz_zegar("zegar: ");
    migaj(4);
    czekaj_ms(5);                   /* pozwól nadajnikowi wysłać ostatni znak */

    zmien_zegar();
    pokaz_zegar("zegar po zmianie: ");

    for (;;) {
        migaj(1);                   /* to samo czekaj_ms(250), a tempo inne */
    }
}
