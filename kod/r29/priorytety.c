/* Rozdział 29.2: kolejność i zagnieżdżanie przerwań.
   Dwa źródła z zrodla.h zgłaszamy programowo w trzech scenariuszach. Procedury obsługi
   zapisują ślad: "<1" i "1>" to wejście do obsługi źródła 1 i wyjście z niej, "<2" i "2>"
   to samo dla źródła 2. Ślad wypisujemy przez UART po zakończeniu scenariusza. */
#include <stdint.h>
#include "start.h"
#include "zrodla.h"

static volatile char slad[20];
static volatile uint8_t dlugosc;
static volatile uint8_t scenariusz;

static void zapisz(char a, char b)
{
    if (dlugosc < sizeof slad - 2) {
        slad[dlugosc++] = a;
        slad[dlugosc++] = b;
    }
}

OBSLUGA_1                               /* źródło mniej ważne */
{
    KASUJ_1();
    zapisz('<', '1');
    if (scenariusz == 'B') {
        WYZWOL_2();                     /* ważniejsze zgłasza się w trakcie obsługi */
    }
#if defined(__AVR__)
    if (scenariusz == 'D') {
        sei();                          /* obsługa sama pozwala się przerwać */
        WYZWOL_2();
    }
#endif
    zapisz('1', '>');
}

OBSLUGA_2                               /* źródło ważniejsze */
{
    KASUJ_2();
    zapisz('<', '2');
    if (scenariusz == 'C') {
        WYZWOL_1();                     /* mniej ważne zgłasza się w trakcie obsługi */
    }
    zapisz('2', '>');
}

static void proba(char litera, const char *opis)
{
    uint8_t i;

    dlugosc = 0;
    scenariusz = litera;
    PRZERWANIA_WYLACZ();
    if (litera != 'C') {
        WYZWOL_1();
    }
    if (litera == 'A' || litera == 'C') {
        WYZWOL_2();                     /* scenariusz A: oba zgłoszenia czekają na zezwolenie */
    }
    PRZERWANIA_WLACZ();
    for (i = 0; i < 50; i++) {          /* czas na obsługę wszystkich zgłoszeń */
        czekaj_ms(0);
    }
    PRZERWANIA_WYLACZ();
    wyslij_znak(litera);
    wyslij_tekst(opis);
    for (i = 0; i < dlugosc; i++) {
        wyslij_znak(slad[i]);
    }
    wyslij_tekst("\r\n");
}

int main(void)
{
    start_init();
    ZRODLA_INIT();
    proba('A', ": oba naraz: ");
    proba('B', ": 2 w trakcie obslugi 1: ");
    proba('C', ": 1 w trakcie obslugi 2: ");
#if defined(__AVR__)
    proba('D', ": jak B, z sei() w obsludze 1: ");
#endif
    for (;;) {
    }
}
