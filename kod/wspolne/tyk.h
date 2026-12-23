/* Przerwanie okresowe co 1 ms dla czterech rodzin (rozdział 17; timery omawia rozdział 30).
   Program dostarcza funkcję tyk_przerwanie(); zestaw wywołuje ją z procedury obsługi
   przerwania timera. Implementacje: wspolne/<układ>/tyk.c
   Po wywołaniu tyk_init() nie używamy już czekaj_ms(): w 8051 korzysta z tego samego timera. */
#ifndef TYK_H
#define TYK_H

void tyk_init(void);                /* uruchom timer i włącz przerwania */
void tyk_przerwanie(void);          /* pisze ją program; wykonuje się w przerwaniu, co 1 ms */

#if defined(__SDCC)
/* SDCC wymaga, żeby deklarację procedury obsługi przerwania widział plik z funkcją main() */
void tyk_obsluga(void) __interrupt(1);
#endif

#endif
