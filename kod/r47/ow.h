/* Rozdział 47.6: strona nadrzędna magistrali 1-Wire i odczyt czujnika DS18B20.
   Przed dołączeniem pliku program definiuje cztery makra sprzętowe:
     OW_NISKI()      – ściągnij linię do masy (pin jako wyjście ze stanem 0)
     OW_ZWOLNIJ()    – puść linię (pin jako wejście; stan wysoki daje rezystor 4,7 kOhm)
     OW_STAN()       – odczytaj stan linii: 0 albo 1
     OW_CZEKAJ(us)   – odczekaj podaną liczbę mikrosekund
   Czasy pochodzą z noty katalogowej DS18B20; na czas każdego bitu przerwania są wyłączone. */
#ifndef OW_H
#define OW_H
#include <stdint.h>
#include "ramki.h"

#define OW_POMIN_ROM    0xCCU       /* Skip ROM: na magistrali jest jeden czujnik */
#define OW_MIERZ        0x44U       /* Convert T: rozpocznij pomiar temperatury */
#define OW_CZYTAJ       0xBEU       /* Read Scratchpad: wyślij dziewięć bajtów pamięci */

/* Impuls zerujący. Zwraca 1, gdy czujnik odpowiedział impulsem obecności. */
static inline uint8_t ow_reset(void)
{
    uint8_t obecny;

    OW_NISKI();
    OW_CZEKAJ(480U);                    /* co najmniej 480 us stanu niskiego */
    OW_ZWOLNIJ();
    OW_CZEKAJ(70U);                     /* czujnik czeka 15–60 us i trzyma zero 60–240 us */
    obecny = (uint8_t)(OW_STAN() == 0U);
    OW_CZEKAJ(410U);                    /* reszta okna odbioru: razem 480 us */
    return obecny;
}

static inline void ow_wyslij_bit(uint8_t bit)
{
    OW_NISKI();
    if (bit) {
        OW_CZEKAJ(6U);                  /* jedynka: zwolnij linię przed upływem 15 us */
        OW_ZWOLNIJ();
        OW_CZEKAJ(64U);
    } else {
        OW_CZEKAJ(60U);                 /* zero: trzymaj stan niski przez całą szczelinę */
        OW_ZWOLNIJ();
        OW_CZEKAJ(10U);
    }
}

static inline uint8_t ow_czytaj_bit(void)
{
    uint8_t bit;

    OW_NISKI();
    OW_CZEKAJ(6U);                      /* początek szczeliny: co najmniej 1 us */
    OW_ZWOLNIJ();
    OW_CZEKAJ(9U);                      /* odczyt pod koniec 15 us od zbocza */
    bit = OW_STAN();
    OW_CZEKAJ(55U);                     /* dokończ szczelinę: razem 70 us */
    return bit;
}

static inline void ow_wyslij(uint8_t bajt)      /* najmłodszy bit pierwszy */
{
    uint8_t i;

    for (i = 0; i < 8U; i++) {
        ow_wyslij_bit((uint8_t)(bajt & 1U));
        bajt >>= 1;
    }
}

static inline uint8_t ow_czytaj(void)
{
    uint8_t i, bajt = 0;

    for (i = 0; i < 8U; i++) {
        bajt >>= 1;
        if (ow_czytaj_bit()) {
            bajt |= 0x80U;
        }
    }
    return bajt;
}

/* Rozpocznij pomiar. Wynik jest gotowy po najwyżej 750 ms (rozdzielczość 12 bitów). */
static inline uint8_t ds18b20_mierz(void)
{
    if (!ow_reset()) {
        return 0;
    }
    ow_wyslij(OW_POMIN_ROM);
    ow_wyslij(OW_MIERZ);
    return 1;
}

/* Odczytaj dziewięć bajtów pamięci. Zwraca 1, gdy czujnik odpowiedział i zgadza się CRC. */
static inline uint8_t ds18b20_czytaj(uint8_t *pamiec)
{
    uint8_t i;

    if (!ow_reset()) {
        return 0;
    }
    ow_wyslij(OW_POMIN_ROM);
    ow_wyslij(OW_CZYTAJ);
    for (i = 0; i < 9U; i++) {
        pamiec[i] = ow_czytaj();
    }
    return (uint8_t)(ow_crc8(pamiec, 9) == 0U);     /* CRC z danych i ich CRC daje zero */
}

#endif
