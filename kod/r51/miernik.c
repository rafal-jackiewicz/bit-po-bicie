/* Rozdział 51: miernik częstotliwości – program główny, ten sam dla czterech rodzin.
   Sprzęt jest za interfejsem sprzet.h (51.5), metody pomiaru w miernik.h (51.1–51.2),
   rachunki w rachunek.h (51.3–51.4). Wynik: cztery cyfry na wyświetlaczu i wiersz przez UART.

   Zbudowany z sprzet/model.c i z -DSPRZET_MODEL -DPROBA_S=9 pracuje dziewięć sekund na modelu
   sygnału i kończy; przerwanie 1 ms jest wtedy prawdziwe, a sygnał policzony. */
#include <stdint.h>
#include "start.h"
#include "sekcja.h"
#include "sprzet.h"
#ifdef SPRZET_MODEL
#include "tyk.h"                        /* model nie ma własnego przerwania 1 ms: daje je zestaw */
#endif
#include "program.h"

int main(void)
{
    start_init();
    sprzet_init();                      /* prawdziwa warstwa uruchamia też przerwanie 1 ms */
    miernik_init();
#ifdef SPRZET_MODEL
    tyk_init();
#endif
    PRZERWANIA_WLACZ();

#ifdef PROBA_S
    while (ostatni_nr < 2U * PROBA_S) {
        (void)obsluz_wynik(1);
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
#else
    while (1) {
        (void)obsluz_wynik(1);
    }
#endif
}
