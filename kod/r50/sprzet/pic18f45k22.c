/* Rozdział 50.3: warstwa sprzętowa termostatu – PIC18F45K22.
     czujnik:  RA0 (AN0), przetwornik 10-bitowy, odniesienie = VDD 5 V
     grzałka:  RC2 (CCP1), PWM z Timerem 2: 16 MHz / 4 / 16 / 250 = 1 kHz, 1000 kroków
   Timer 2 jest wspólny z przerwaniem 1 ms (wspolne/pic18f45k22/tyk.c): obie strony
   wpisują do niego te same nastawy. Port D zajmuje linijka diod zestawu. */
#include <xc.h>
#include "sprzet.h"
#include "przeliczenia.h"
#include "adc.h"                        /* rozdział 36.11: adc_init, adc_czytaj */

#define PWM_OKRES   1000U               /* 4 * (PR2 + 1) */

void sprzet_init(void)
{
    LATCbits.LATC2 = 0;                 /* stan pinu, zanim przejmie go moduł CCP: niski */
    adc_init();
    CCPTMRS0bits.C1TSEL = 0;            /* CCP1 w trybie PWM współpracuje z Timerem 2 */
    PR2 = 250 - 1;                      /* okres: 250 * 4 * 16 / 16 MHz = 1 ms */
    CCPR1L = 0;                         /* wypełnienie 0: grzałka wyłączona */
    CCP1CON = 0x0C;                     /* CCP1M = 1100: PWM, jedno wyjście P1A na RC2 */
    T2CON = 0x06;                       /* preskaler 16, Timer 2 włączony */
    TRISCbits.TRISC2 = 0;               /* RC2 jako wyjście – na końcu, gdy PWM już pracuje */
}

uint16_t sprzet_adc_q15(void)
{
    uint16_t kod = adc_czytaj(ADC_KANAL_WEJSCIE);

    return (kod == ADC_BLAD) ? SPRZET_ADC_BLAD : adc_na_q15(kod, ADC_BITY);
}

void sprzet_grzalka_q15(uint16_t moc)
{
    uint16_t nastawa = q15_na_nastawe(moc, PWM_OKRES);

    CCP1CON = (uint8_t)(0x0CU | ((nastawa & 0x03U) << 4));      /* dwa młodsze bity: DC1B */
    CCPR1L = (uint8_t)(nastawa >> 2);                           /* osiem starszych bitów */
}
