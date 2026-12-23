/* Rozdział 51.5: cała próba miernika na modelu sygnału, w czasie wirtualnym. Zamiast czekać
   na przerwanie 1 ms, program sam wywołuje jego procedurę, więc 48 sekund próby trwa tyle,
   ile rachunki. Kolumny: czas [s], metoda (O – okres, B – bramka), liczba okresów, czas ich
   trwania w zliczeniach, wartość i wskazanie wyświetlacza. */
#include <stdint.h>
#include "start.h"
#include "sprzet.h"
#include "model.h"
#include "program.h"

int main(void)
{
    start_init();
    sprzet_init();
    miernik_init();
    do {
        tyk_przerwanie();
        (void)obsluz_wynik(1);
    } while (!model_koniec());
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
