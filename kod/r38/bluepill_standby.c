/* Rozdział 38.10: tryby Stop i Standby na Blue Pill. Tylko kompilacja.
   Program pracuje 2 s i wchodzi w Standby; budzi go zbocze narastające na pinie WKUP (PA0).
   Wyjście ze Standby jest resetem: program zaczyna od początku i poznaje to po fladze SBF. */
#include <stdint.h>
#include "start.h"
#include "stm32f103xb.h"

/* Stop: zegary stoją, pamięć RAM i rejestry zostają. Budzi dowolna linia EXTI (-> 29.9).
   Po wybudzeniu zegarem jest HSI: program używający PLL musi go włączyć od nowa (-> 26.8). */
void wejdz_w_stop(void)
{
    PWR->CR &= ~PWR_CR_PDDS;            /* PDDS = 0: Stop, a nie Standby */
    PWR->CR |= PWR_CR_LPDS;             /* regulator w trybie oszczędnym */
    SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
    __WFI();
    SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk; /* następne WFI ma być zwykłym Sleep */
}

/* Standby: wyłączony regulator, ginie zawartość RAM. Z tej funkcji się nie wraca. */
void wejdz_w_standby(void)
{
    PWR->CR |= PWR_CR_CWUF;             /* skasuj flagę wybudzenia; inaczej układ wstanie od razu */
    PWR->CSR |= PWR_CSR_EWUP;           /* pin WKUP (PA0) jako źródło wybudzenia */
    PWR->CR |= PWR_CR_PDDS;             /* PDDS = 1: Standby */
    SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
    __WFI();
}

int main(void)
{
    start_init();
    RCC->APB1ENR |= RCC_APB1ENR_PWREN;  /* zegar dla układu PWR */
    if (PWR->CSR & PWR_CSR_SBF) {
        PWR->CR |= PWR_CR_CSBF;         /* skasuj flagę Standby */
        wyslij_tekst("pobudka ze Standby\r\n");
    } else {
        wyslij_tekst("zwykly start\r\n");
    }
    czekaj_ms(2000);
    wejdz_w_standby();
    while (1) {
    }
}
