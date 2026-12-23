/* Rozdział 36.8: pojedynczy pomiar, seria pomiarów i przeliczenie na miliwolty.
   Najpierw program mierzy wewnętrzne napięcie wzorcowe i wylicza z niego napięcie odniesienia. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "adc.h"

static void pokaz(const char *opis, uint32_t x)
{
    wyslij_tekst(opis);
    wyslij_liczbe(x);
}

int main(void)
{
    uint16_t kod, srednia, u_ref;
    uint8_t i;

    start_init();
    adc_init();

    (void)adc_czytaj(ADC_KANAL_WZORZEC);    /* pierwszy pomiar po zmianie kanału odrzucamy */
    kod = adc_srednia(ADC_KANAL_WZORZEC, 4);
    if (kod == ADC_BLAD) {
        wyslij_tekst("przetwornik nie odpowiada\r\n");
    } else {
        u_ref = adc_odniesienie_mv(kod, ADC_WZORZEC_MV, ADC_BITY);
        pokaz("wzorzec: kod ", kod);
        pokaz(", napiecie odniesienia ", u_ref);
        wyslij_tekst(" mV\r\n");

        (void)adc_czytaj(ADC_KANAL_WEJSCIE);
        for (i = 0; i < 4; i++) {
            kod = adc_czytaj(ADC_KANAL_WEJSCIE);            /* pojedynczy pomiar */
            srednia = adc_srednia(ADC_KANAL_WEJSCIE, 4);    /* średnia z 16 pomiarów */
            pokaz("kod ", kod);
            pokaz(", srednia ", srednia);
            pokaz(", napiecie ", adc_na_mv(srednia, u_ref, ADC_BITY));
            wyslij_tekst(" mV\r\n");
            czekaj_ms(50);
        }
#ifdef ADC_KANAL_TEMPERATURA
        {
            int16_t t;

            (void)adc_czytaj(ADC_KANAL_TEMPERATURA);
            srednia = adc_srednia(ADC_KANAL_TEMPERATURA, 4);
            t = stm32_temp_dziesiate(adc_na_mv(srednia, u_ref, ADC_BITY));
            pokaz("czujnik temperatury: kod ", srednia);
            wyslij_tekst(", temperatura ");
            if (t < 0) {
                wyslij_znak('-');
                t = (int16_t)-t;
            }
            wyslij_liczbe((uint16_t)t / 10U);
            wyslij_znak(',');
            wyslij_znak((char)('0' + (uint16_t)t % 10U));
            wyslij_tekst(" C\r\n");
        }
#endif
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
