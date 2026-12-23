/* Rozdział 52.6: ile kosztują rachunki sterownika i obsługa ramki. Czas mierzy licznik
   przerwań 1 ms. Każda funkcja ma własne opakowanie (-> 45.9); wariant zerowy to sama pętla
   z wywołaniem pustego opakowania i odejmujemy go od pozostałych. */
#include <stdint.h>
#include "start.h"
#include "sekcja.h"
#include "tyk.h"
#include "pola.h"
#include "ramka.h"
#include "bmp280_rachunek.h"
#include "bmp280_rachunek64.h"

static volatile uint16_t milisekundy;

void tyk_przerwanie(void)               /* wykonuje się w przerwaniu, co 1 ms */
{
    milisekundy++;
}

static uint16_t teraz(void)
{
    sekcja_t s;
    uint16_t t;

    SEKCJA_START(s);                    /* 16 bitów na rdzeniu 8-bitowym: atomowo (-> 17.6) */
    t = milisekundy;
    SEKCJA_KONIEC(s);
    return t;
}

/* Współczynniki z przykładu noty. Zmienne nie są static: kompilator musi przyjąć, że ktoś
   spoza pliku może je zmienić, więc nie policzy części wzoru w czasie kompilacji.
   To nie wystarcza: t_fine jest w pętli pomiarowej stałe, więc avr-gcc i arm-none-eabi-gcc
   liczyły zależną od niego połowę wzoru raz, przed pętlą. Dopiero volatile zmusza program
   do pełnego rachunku w każdym obiegu (-> 53.1). */
bmp280_kal_t kal = { 27504U, 26435, -1000, 36477U, -10685, 3024, 2855, 140, -7,
                     15500, -14600, 6000 };
volatile int32_t t_fine_stale = 128422L;
static uint8_t bufor[RAMKA_MAX];
static uint8_t dane[8] = { 0x01, 0x00, 0xCC, 0x09, 0x2D, 0x89, 0x01, 0x07 };
static ro_t odb;

static uint16_t f_pusta(uint16_t n)
{
    return n;
}

static uint16_t f_temperatura(uint16_t n)       /* surowa wartość -> setne części stopnia */
{
    return (uint16_t)bmp280_temperatura(bmp280_t_fine(&kal, 400000L + (int32_t)n * 64L));
}

static uint16_t f_cisnienie(uint16_t n)         /* rachunek 32-bitowy */
{
    return (uint16_t)bmp280_cisnienie(&kal, t_fine_stale, 300000L + (int32_t)n * 64L);
}

static uint16_t f_cisnienie_64(uint16_t n)      /* rachunek 64-bitowy */
{
    return (uint16_t)bmp280_cisnienie_64(&kal, t_fine_stale, 300000L + (int32_t)n * 64L);
}

static uint16_t f_zloz(uint16_t n)              /* ramka z ośmioma bajtami danych: 15 bajtów */
{
    uint8_t dl = ramka_zloz(bufor, 0x52U, (uint8_t)n, 0x82U, dane, 8);

    return (uint16_t)(bufor[dl - 1U] + dl);
}

static uint16_t f_odbierz(uint16_t n)           /* te same 15 bajtów przez automat odbiornika */
{
    uint8_t i, wynik = 0;

    (void)n;
    for (i = 0; i < 15U; i++) {
        wynik = ro_bajt(&odb, bufor[i]);
    }
    return (uint16_t)(wynik + odb.nr);
}

#define WARIANTOW 6U

static uint16_t licz(uint8_t wariant, uint16_t n)
{
    switch (wariant) {
    case 0:  return f_pusta(n);
    case 1:  return f_temperatura(n);
    case 2:  return f_cisnienie(n);
    case 3:  return f_cisnienie_64(n);
    case 4:  return f_zloz(n);
    default: return f_odbierz(n);
    }
}

static void liczba(uint16_t x)
{
    char cyfry[5];
    uint8_t n = 0;

    wyslij_znak(' ');
    do {
        cyfry[n++] = (char)('0' + (uint8_t)(x % 10U));
        x /= 10U;
    } while (x != 0);
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

int main(void)
{
    static const char *const nazwy[WARIANTOW] = {
        "pusta petla     ", "temperatura     ", "cisnienie 32    ", "cisnienie 64    ",
        "ramka_zloz      ", "odbior ramki    " };
    static const uint16_t wywolan[WARIANTOW] = { 20000, 2000, 2000, 500, 1000, 1000 };
    uint8_t wariant;
    uint16_t n, start, czas, suma;

    start_init();
    tyk_init();
    PRZERWANIA_WLACZ();
    ro_init(&odb);
    wyslij_tekst("kolumny: funkcja, liczba wywolan, czas [ms], suma kontrolna\r\n");
    for (wariant = 0; wariant < WARIANTOW; wariant++) {
        suma = 0;
        start = teraz();
        for (n = 0; n < wywolan[wariant]; n++) {
            suma = (uint16_t)(suma + licz(wariant, n));
        }
        czas = (uint16_t)(teraz() - start);     /* różnica modulo 2^16 (-> 16.5) */
        wyslij_tekst("  ");
        wyslij_tekst(nazwy[wariant]);
        liczba(wywolan[wariant]);
        liczba(czas);
        liczba(suma);
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
