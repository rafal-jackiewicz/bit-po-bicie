/* Rozdział 52.7: dodatkowe funkcje atrapy magistrali (magistrala/atrapa.c). Atrapa udaje
   układ BMP280 na poziomie rejestrów: pamięta ich zawartość, odlicza czas kopiowania
   kalibracji i czas pomiaru, a na życzenie psuje się w wybrany sposób. */
#ifndef ATRAPA_H
#define ATRAPA_H
#include <stdint.h>

enum {                          /* rodzaje usterek */
    AT_SPRAWNY,
    AT_BRAK,                    /* układ nie odpowiada na adres */
    AT_ZAJETY,                  /* bit measuring nigdy nie wraca do zera */
    AT_KOPIUJE,                 /* bit im_update nigdy nie wraca do zera */
    AT_URWANA                   /* odczyt wyników kończy się błędem magistrali */
};

typedef struct {                /* wpis dziennika wymian */
    uint8_t zapis;              /* 1 – zapis rejestru, 0 – odczyt */
    uint8_t rejestr;
    uint8_t ile;                /* odczyt: liczba bajtów; zapis: zapisana wartość */
} at_wpis_t;

#define AT_DZIENNIK     16U     /* tyle pierwszych wymian pamiętamy */

void atrapa_init(uint8_t adres);            /* układ zaraz po włączeniu zasilania */
void atrapa_tyk(void);                      /* w układzie minęła 1 ms */
void atrapa_surowe(uint32_t adc_p, uint32_t adc_t);     /* co „zmierzy” przetwornik */
void atrapa_kalibracja(const uint8_t *b);   /* 24 bajty spod adresu 0x88 */
void atrapa_id(uint8_t id);
void atrapa_usterka(uint8_t rodzaj);
uint8_t atrapa_rejestr(uint8_t rejestr);    /* podgląd rejestru z pominięciem magistrali */
uint8_t atrapa_dziennik(const at_wpis_t **wpisy);       /* zwraca liczbę wpisów */
void atrapa_dziennik_zeruj(void);

#endif
