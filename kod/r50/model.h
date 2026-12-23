/* Rozdział 50.5: dodatkowe funkcje implementacji sprzet/model.c. Scenariusz próby ustawia
   nimi to, co na stole robi się ręką: wentylator, wyjęty czujnik. */
#ifndef MODEL_H
#define MODEL_H
#include <stdint.h>

void model_zaklocenie(int16_t ochlodzenie);     /* dodatkowe chłodzenie, 0,01 st. C */
void model_przerwa(uint8_t odlaczony);          /* 1: termistor odłączony */
int16_t model_temperatura(void);                /* prawdziwa temperatura czujnika, 0,01 st. C */

#endif
