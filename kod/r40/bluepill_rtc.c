/* Rozdział 40.9: RTC w STM32F103 – 32-bitowy licznik sekund z 20-bitowym preskalerem,
   taktowany kwarcem 32 768 Hz (LSE). Licznik leży w domenie podtrzymywanej z wyprowadzenia
   VBAT, więc liczy także przy wyłączonym zasilaniu głównym. Tylko kompilacja. */
#include <stdint.h>
#include "stm32f103xb.h"
#include "start.h"
#include "liczby.h"

#define RTC_USTAWIONY   0x5A5AU         /* znak w rejestrze podtrzymywanym: zegar już nastawiony */

static void rtc_czekaj(void)            /* poprzedni zapis do rejestrów RTC zakończony */
{
    while (!(RTC->CRL & RTC_CRL_RTOFF)) {
    }
}

static void rtc_ustaw(uint32_t t)
{
    rtc_czekaj();
    RTC->CRL |= RTC_CRL_CNF;            /* tryb konfiguracji */
    RTC->PRLH = 0;
    RTC->PRLL = 32767;                  /* 32 768 / (32 767 + 1) = 1 Hz */
    RTC->CNTH = (uint16_t)(t >> 16);
    RTC->CNTL = (uint16_t)t;
    RTC->CRL &= ~RTC_CRL_CNF;           /* dopiero teraz zapis się wykonuje */
    rtc_czekaj();
}

/* Licznik jest w dwóch rejestrach 16-bitowych. Między odczytami może nastąpić przeniesienie,
   więc czytamy starszą połowę dwa razy (-> 17.4). */
static uint32_t rtc_czas(void)
{
    uint16_t h, l;

    do {
        h = (uint16_t)RTC->CNTH;
        l = (uint16_t)RTC->CNTL;
    } while (h != (uint16_t)RTC->CNTH);
    return ((uint32_t)h << 16) | l;
}

static void rtc_init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_PWREN | RCC_APB1ENR_BKPEN;
    PWR->CR |= PWR_CR_DBP;              /* zezwól na zapis w domenie podtrzymywanej */
    if (BKP->DR1 != RTC_USTAWIONY) {    /* pierwsze uruchomienie albo wyczerpana bateria */
        RCC->BDCR |= RCC_BDCR_BDRST;    /* wyzeruj domenę */
        RCC->BDCR &= ~RCC_BDCR_BDRST;
        RCC->BDCR |= RCC_BDCR_LSEON;
        while (!(RCC->BDCR & RCC_BDCR_LSERDY)) {
        }                               /* rozruch kwarcu zegarkowego trwa nawet sekundy */
        RCC->BDCR |= RCC_BDCR_RTCSEL_LSE | RCC_BDCR_RTCEN;
        rtc_ustaw(1709251198UL);        /* 2024-02-29 23:59:58 */
        BKP->DR1 = RTC_USTAWIONY;
    }
    RTC->CRL &= ~RTC_CRL_RSF;           /* po resecie: czekaj na zgranie rejestrów z licznikiem */
    while (!(RTC->CRL & RTC_CRL_RSF)) {
    }
}

int main(void)
{
    uint32_t poprzedni, t;
    uint8_t ile = 0;

    start_init();
    rtc_init();
    poprzedni = rtc_czas();
    while (ile < 3) {
        t = rtc_czas();
        if (t != poprzedni) {
            poprzedni = t;
            wyslij_liczbe(t);
            wyslij_tekst("\r\n");
            ile++;
        }
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
