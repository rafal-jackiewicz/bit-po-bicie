/* Rozdział 53.3: wzorzec do sprawdzania zegara. Program robi dwie rzeczy o znanym czasie:
     – w przerwaniu co 1 ms zmienia stan diody 0: przebieg prostokątny 500 Hz,
     – w pętli głównej nadaje przez UART znak 'U' (0x55): na linii TxD przebieg 4800 Hz.
   Jeśli zmierzone częstotliwości są inne, iloraz mówi, który dzielnik zegara jest zły. */
#include <stdint.h>
#include "start.h"
#include "tyk.h"
#include "pin_diag.h"

static volatile uint8_t stan;

void tyk_przerwanie(void)
{
    stan ^= 1U;
    if (stan) {
        PIN_DIAG_1();
    } else {
        PIN_DIAG_0();
    }
}

int main(void)
{
    start_init();
    pokaz_bajt(0);
    tyk_init();
    while (1) {
        wyslij_znak('U');
    }
}
