/* Rozdział 52: węzeł pomiarowy – program główny, ten sam dla czterech rodzin.
   Łącze i zegar są za interfejsem sprzet.h, czujnik za interfejsem magistrala.h (52.5–52.6),
   ramki w ramka.h (52.1–52.3), sterownik czujnika w bmp280.h (52.4–52.5).
   Diody zestawu pokazują młodszy bajt numeru pomiaru, a w razie awarii przyczynę. */
#include <stdint.h>
#include "start.h"
#include "sekcja.h"
#include "sprzet.h"
#include "wezel.h"

void wezel_nadaj(uint8_t bajt)
{
    sprzet_nadaj(bajt);
}

int main(void)
{
    uint8_t bajt, zdarzenie, obsluzone = 0;

    start_init();
    sprzet_init();
    wezel_init();                       /* pierwsza wymiana z czujnikiem: reset */
    PRZERWANIA_WLACZ();
    while (1) {
        while (sprzet_odbierz(&bajt)) {
            (void)wezel_bajt(bajt);
        }
        while (obsluzone != sprzet_tyki()) {    /* nadrabiamy każdą milisekundę (-> 49.8) */
            obsluzone++;
            zdarzenie = wezel_tyk();
            if (zdarzenie == BMP_WYNIK) {
                pokaz_bajt((uint8_t)w_nr_pomiaru);
            } else if (zdarzenie == BMP_BLAD) {
                pokaz_bajt((uint8_t)(0xF0U | w_czujnik.blad));
            }
        }
    }
}
