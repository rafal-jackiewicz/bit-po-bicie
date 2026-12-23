/* Rozdział 50.3: warstwa sprzętowa termostatu. Jeden interfejs, pięć implementacji:
       sprzet/stc8h.c, sprzet/atmega328p.c, sprzet/pic18f45k22.c, sprzet/bluepill.c
       sprzet/model.c  – model grzałki i czujnika zamiast sprzętu (próby w symulatorach)
   Reszta programu nie zna żadnego rejestru: widzi czujnik jako ułamek napięcia odniesienia,
   a grzałkę jako ułamek pełnej mocy. Oba ułamki są w formacie Q15 (-> 8.2). */
#ifndef SPRZET_H
#define SPRZET_H
#include <stdint.h>

#define SPRZET_ADC_BLAD     0xFFFFU     /* przetwornik nie odpowiedział w limicie czasu */

void sprzet_init(void);                 /* przetwornik, wyjście PWM; grzałka wyłączona */
uint16_t sprzet_adc_q15(void);          /* jeden pomiar: 0...32767 = 0...U_ref, albo błąd */
void sprzet_grzalka_q15(uint16_t moc);  /* wypełnienie PWM: 0 = wyłączona, 32767 = pełna moc */

#endif
