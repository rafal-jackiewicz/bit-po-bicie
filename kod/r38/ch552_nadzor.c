/* Rozdział 38.7: watchdog i uśpienie w CH552. Tylko kompilacja.
   Licznik watchdoga liczy w górę co 65536 taktów zegara; przy 6 MHz pełny obieg trwa 2,8 s. */
#include <stdint.h>
#include "ch552.h"

static void czekaj(void)
{
    uint16_t i;

    for (i = 0; i < 50000U; i++) {
    }
}

void main(void)
{
    uint8_t n;

    SAFE_MOD = 0x55;                    /* tryb bezpieczny: bez niego zapis GLOBAL_CFG nie działa */
    SAFE_MOD = 0xAA;
    GLOBAL_CFG |= bWDOG_EN;             /* przepełnienie licznika ma resetować układ */
    SAFE_MOD = 0x00;

    for (n = 0; n < 20; n++) {
        czekaj();
        WDOG_COUNT = 0;                 /* odświeżenie: licznik od zera, pełny okres */
    }

    SAFE_MOD = 0x55;
    SAFE_MOD = 0xAA;
    WAKE_CTRL = bWAK_RXD0_LO;           /* budzi stan niski na RXD0, czyli początek ramki UART */
    SAFE_MOD = 0x00;
    WDOG_COUNT = 0;
    PCON |= 0x02;                       /* PD: uśpienie; zegar staje, watchdog też */
    while (1) {
        WDOG_COUNT = 0;
    }
}
