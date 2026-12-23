/* Rozdział 49.3: program do pomiaru rozmiaru kodu. Makro WARIANT wybiera zapis funkcji
   przejścia automatu schodowego; WARIANT=0 to sam szkielet. Buduje skrypt rozmiary.sh. */
#include <stdint.h>
#include "start.h"
#include "schody.h"

#ifndef WARIANT
#define WARIANT 0
#endif

static volatile uint8_t stan, zdarzenie;    /* volatile: kompilator nie policzy wyniku sam */

int main(void)
{
    uint8_t s = stan, z = zdarzenie, wynik;

    start_init();
    wynik = (uint8_t)(s ^ z);               /* szkielet: obie zmienne użyte */
#if WARIANT == 1
    wynik = przejscie_switch(s, z);
#elif WARIANT == 2
    wynik = przejscie_tablica(s, z);
#elif WARIANT == 3
    wynik = przejscie_zlaczenie(s, z);
#elif WARIANT == 4
    wynik = przejscie_wskazniki(s, z);
#endif
    pokaz_bajt(wynik);
    while (1) {
    }
}
