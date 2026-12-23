/* Rozdział 51.5: dodatkowe funkcje modelu sprzętu (sprzet/model.c), których nie ma
   prawdziwa warstwa sprzętowa. Używają ich tylko programy prób. */
#ifndef MODEL_H
#define MODEL_H
#include <stdint.h>

/* Sygnał o okresie okres_q8 / 256 zliczeń licznika czasu; 0 wyłącza sygnał.
   Częstotliwość: 512 000 000 / okres_q8 herców. */
void model_sygnal(uint32_t okres_q8);
uint8_t model_koniec(void);             /* 1, gdy plan próby się skończył */

#endif
