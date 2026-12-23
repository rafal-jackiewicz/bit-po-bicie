/* Rozdział 37.3: drabinka R-2R na porcie diod zestawu. Program wystawia na port kolejne próbki
   sinusa, mniej więcej tysiąc na sekundę; z krokiem 655 daje to około 10 Hz. */
#include <stdint.h>
#include "start.h"
#include "sinus_tab.h"

int main(void)
{
    uint16_t faza = 0;

    start_init();
    while (1) {
        pokaz_bajt(SINUS[faza >> 8]);   /* cały port naraz: osiem bitów kodu */
        faza = (uint16_t)(faza + 655U); /* 1000 Hz * 655 / 65536 = 10 Hz */
        czekaj_ms(1);
    }
}
