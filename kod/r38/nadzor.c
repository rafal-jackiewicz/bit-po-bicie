/* Rozdział 38.1 i 38.7–38.10: watchdog o okresie około 1 s. Program odświeża go pięć razy,
   po czym celowo się zawiesza. Po resecie rozpoznaje przyczynę (-> 26.10) i się zatrzymuje.

                 STC8H8K64U        ATmega328P        PIC18F45K22         Blue Pill
     okres       1048 ms           1024 ms           1024 ms             1000 ms
     zegar       f_sys             128 kHz           31,25 kHz           LSI 40 kHz             */
#include <stdint.h>
#include "start.h"
#include "liczby.h"

#if defined(__SDCC)     /* ===== STC8H8K64U ==================================================== */
#include "stc8h.h"

#define NADZOR_ODSWIEZ()    (WDT_CONTR = 0x35)  /* EN_WDT, CLR_WDT, WDT_PS = 5 */

static uint8_t byl_watchdog(void)
{
    uint8_t flaga = WDT_CONTR & 0x80;   /* WDT_FLAG */

    WDT_CONTR &= 0x7F;                  /* flagę kasuje program */
    return flaga;
}

static void nadzor_init(void)
{
    WDT_CONTR = 0x25;                   /* EN_WDT, WDT_PS = 5: 12 * 32768 * 64 / 24 MHz = 1,05 s */
}

#elif defined(__AVR__)  /* ===== ATmega328P ==================================================== */
#include <avr/io.h>
#include <avr/wdt.h>

#define NADZOR_ODSWIEZ()    wdt_reset()         /* instrukcja WDR */

static uint8_t byl_watchdog(void)
{
    uint8_t flaga = MCUSR & (1 << WDRF);

    MCUSR = 0;                          /* dopóki WDRF = 1, watchdoga nie da się wyłączyć */
    wdt_disable();                      /* po takim resecie watchdog działa dalej: okres 16 ms */
    return flaga;
}

static void nadzor_init(void)
{
    wdt_enable(WDTO_1S);                /* WDE i WDP = 6: 16 ms * 64 = 1,02 s */
}

#elif defined(__XC8)    /* ===== PIC18F45K22: bity konfiguracyjne WDTEN = SWON, WDTPS = 256 ==== */
#include <xc.h>

#define NADZOR_ODSWIEZ()    CLRWDT()

static uint8_t byl_watchdog(void)
{
    uint8_t flaga = !RCONbits.nTO;      /* TO = 0: watchdog doliczył do końca */

    CLRWDT();                           /* CLRWDT ustawia bit TO z powrotem */
    return flaga;
}

static void nadzor_init(void)
{
    WDTCONbits.SWDTEN = 1;              /* okres wybrany bitami konfiguracyjnymi: 4 ms * 256 */
}

#else                   /* ===== Blue Pill: IWDG ============================================== */
#include "stm32f103xb.h"

#define NADZOR_ODSWIEZ()    (IWDG->KR = 0xAAAA) /* przeładuj licznik wartością RLR */

static uint8_t byl_watchdog(void)
{
    uint8_t flaga = (RCC->CSR & RCC_CSR_IWDGRSTF) ? 1 : 0;

    RCC->CSR |= RCC_CSR_RMVF;           /* skasuj wszystkie flagi przyczyny resetu */
    return flaga;
}

static void nadzor_init(void)
{
    IWDG->KR = 0x5555;                  /* klucz: odblokuj zapis PR i RLR */
    IWDG->PR = 2;                       /* 40 kHz / 16 = 2500 Hz */
    IWDG->RLR = 2499;                   /* 2500 taktów: 1 s */
    IWDG->KR = 0xAAAA;                  /* przeładuj licznik */
    IWDG->KR = 0xCCCC;                  /* uruchom; od tej chwili nie da się go zatrzymać */
}
#endif

int main(void)
{
    uint8_t i;

    start_init();
    if (byl_watchdog()) {
        wyslij_tekst("reset od watchdoga\r\nkoniec\r\n");
        while (1) {                     /* prawdziwe urządzenie zapisałoby zdarzenie i działało */
        }
    }
    wyslij_tekst("start\r\n");
    nadzor_init();
    for (i = 1; i <= 5; i++) {
        czekaj_ms(200);                 /* „praca”: znacznie krócej niż okres watchdoga */
        NADZOR_ODSWIEZ();
        wyslij_tekst("odswiezenie ");
        wyslij_liczbe(i);
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("zawieszenie\r\n");
    while (1) {                         /* błąd: pętla bez odświeżania */
    }
}
