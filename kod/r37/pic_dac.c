/* Rozdział 37.9: 5-bitowy przetwornik cyfrowo-analogowy PIC18F45K22 – napięcie piłokształtne
   na pinie DACOUT (RA2). Tylko kompilacja. */
#include <xc.h>
#include <stdint.h>
#include "start.h"

int main(void)
{
    uint8_t kod = 0;

    start_init();
    VREFCON1 = 0xA0;                    /* DACEN, DACOE: wyjście na pin; zakres od VSS do VDD */
    while (1) {
        VREFCON2 = kod;                 /* DACR: U = VDD * kod / 32 */
        kod = (uint8_t)((kod + 1U) & 0x1FU);    /* 0..31 i od nowa (-> 16.2) */
        czekaj_ms(1);
    }
}
