/* Rozdział 40.10: RTC kalendarzowy w STM32F411 – czas i data w polach BCD rejestrów RTC_TR
   i RTC_DR. Tylko kompilacja; plik sam definiuje potrzebne rejestry i nie jest przeznaczony
   dla Blue Pill. */
#include <stdint.h>
#include "rtc_pola.h"
#include "dryf.h"

#define REJ(adres)      (*(volatile uint32_t *)(adres))
#define RCC_APB1ENR     REJ(0x40023840UL)       /* bit 28: PWREN */
#define RCC_BDCR        REJ(0x40023870UL)       /* 0: LSEON, 1: LSERDY, 9..8: RTCSEL, 15: RTCEN */
#define PWR_CR          REJ(0x40007000UL)       /* bit 8: DBP */
#define RTC_TR          REJ(0x40002800UL)
#define RTC_DR          REJ(0x40002804UL)
#define RTC_ISR         REJ(0x4000280CUL)       /* 7: INIT, 6: INITF, 5: RSF, 4: INITS */
#define RTC_PRER        REJ(0x40002810UL)       /* 22..16: PREDIV_A, 14..0: PREDIV_S */
#define RTC_WPR         REJ(0x40002824UL)
#define RTC_CALR        REJ(0x4000283CUL)

static void rtc_odblokuj(void)
{
    RTC_WPR = 0xCA;                     /* dwa klucze, jak w watchdogu (-> 38.10) */
    RTC_WPR = 0x53;
}

void rtc_init(void)
{
    RCC_APB1ENR |= 1UL << 28;
    (void)RCC_APB1ENR;                  /* errata ES0287 2.2.7: zegar działa dopiero po chwili */
    PWR_CR |= 1UL << 8;
    (void)PWR_CR;                       /* errata ES0287 2.2.9: to samo po ustawieniu DBP */
    RCC_BDCR |= 1UL << 0;
    while (!(RCC_BDCR & (1UL << 1))) {
    }
    RCC_BDCR |= (1UL << 8) | (1UL << 15);       /* RTCSEL = 01: LSE; RTCEN */
}

void rtc_ustaw(const data_t *d)
{
    rtc_odblokuj();
    RTC_ISR |= 1UL << 7;                /* INIT: zatrzymaj kalendarz */
    while (!(RTC_ISR & (1UL << 6))) {
    }
    RTC_PRER = 255UL;                           /* najpierw preskaler synchroniczny ... */
    RTC_PRER = (127UL << 16) | 255UL;           /* ... potem asynchroniczny: 128 * 256 = 32 768 */
    RTC_TR = f4_tr(d);
    RTC_DR = f4_dr(d);
    RTC_ISR &= ~(1UL << 7);
    RTC_ISR &= ~(1UL << 5);             /* RSF: czekaj, aż rejestry odczytu się zgrają */
    while (!(RTC_ISR & (1UL << 5))) {   /* (errata ES0287, pozycja 2.8.4) */
    }
    RTC_WPR = 0xFF;                     /* dowolna inna wartość blokuje z powrotem */
}

/* Odczyt RTC_TR powinien zamrozić RTC_DR do chwili jego odczytania. Errata ES0287 (2.8.2)
   podaje, że blokada czasem nie działa, więc sprawdzamy, czy czas nie zmienił się w trakcie. */
void rtc_czytaj(data_t *d)
{
    uint32_t tr, dr;

    do {
        tr = RTC_TR;
        dr = RTC_DR;
    } while (tr != RTC_TR);             /* sekunda minęła między odczytami: jeszcze raz */
    (void)RTC_DR;                       /* zwolnij blokadę po dodatkowym odczycie TR */
    f4_na_date(tr, dr, d);
}

void rtc_kalibruj(int16_t korekta_ppm)  /* > 0 przyspiesza, < 0 zwalnia */
{
    rtc_odblokuj();
    RTC_CALR = f4_calr(korekta_ppm);
    RTC_WPR = 0xFF;
}

int main(void)
{
    data_t d;

    rtc_init();
    if (!(RTC_ISR & (1UL << 4))) {      /* INITS = 0: kalendarz nie był jeszcze ustawiony */
        sekundy_na_date(1709251198UL, &d);
        rtc_ustaw(&d);
        rtc_kalibruj(-20);
    }
    while (1) {
        rtc_czytaj(&d);
    }
}
