/* Rozdział 38.10: watchdog okienkowy WWDG na Blue Pill. Tylko kompilacja.
   PCLK1 = 8 MHz, WDGTB = 3: takt 4,096 ms. T = 0x7F, W = 0x5F: odświeżać wolno
   od 135 ms do 262 ms po poprzednim odświeżeniu; wcześniej i później następuje reset. */
#include <stdint.h>
#include "start.h"
#include "stm32f103xb.h"

#define WWDG_T      0x7FU               /* wartość początkowa licznika */
#define WWDG_W      0x5FU               /* górna granica okna */

static void wwdg_init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_WWDGEN;
    WWDG->CFR = (3U << 7) | WWDG_W;     /* WDGTB = 3, okno */
    WWDG->CR = WWDG_CR_WDGA | WWDG_T;   /* włącz; wyłączyć można tylko resetem */
}

/* Odśwież, jeśli okno jest już otwarte; zwraca 0, gdy jeszcze za wcześnie */
static uint8_t wwdg_odswiez(void)
{
    if ((WWDG->CR & 0x7FU) >= WWDG_W) {
        return 0;
    }
    WWDG->CR = WWDG_CR_WDGA | WWDG_T;   /* bit WDGA zawsze jako jedynka */
    return 1;
}

int main(void)
{
    start_init();
    wwdg_init();
    while (1) {
        czekaj_ms(150);                 /* jeden obieg pętli: 150 ms, w środku okna */
        if (!wwdg_odswiez()) {
            wyslij_tekst("za wczesnie\r\n");
        }
    }
}
