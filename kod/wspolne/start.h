/* Zestaw startowy: wspólny interfejs dla czterech rodzin (rozdział 2.9).
   Implementacje: wspolne/<układ>/start.c */
#ifndef START_H
#define START_H
#include <stdint.h>

void start_init(void);              /* przygotuj linijkę diod, UART i odmierzanie czasu */
void pokaz_bajt(uint8_t b);         /* pokaż bajt na ośmiu diodach: bit n -> dioda n */
void wyslij_znak(char c);           /* wyślij jeden znak przez UART (9600 b/s, 8N1) */
void wyslij_tekst(const char *s);   /* wyślij napis zakończony zerem */
void czekaj_ms(uint16_t ms);        /* odczekaj podaną liczbę milisekund */

#endif
