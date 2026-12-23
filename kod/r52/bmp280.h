/* Rozdział 52.5: sterownik czujnika BMP280 niezależny od rodziny mikrokontrolera.
   Sterownik nie zna I2C ani SPI: używa dwóch funkcji z magistrala.h. Nie zna też timerów:
   program wywołuje bmp280_krok() co 1 ms i to jest jego zegar. Żadna funkcja nie czeka.

       bmp280_start(&c, BMP280_ADRES_SDO_0, BMP280_N_STANDARD, BMP280_FILTR_BRAK);
       co 1 ms:   zdarzenie = bmp280_krok(&c);
                  BMP_GOTOWY -> układ rozpoznany, kalibracja odczytana
                  BMP_WYNIK  -> nowy pomiar w polach c.temperatura i c.cisnienie
                  BMP_BLAD   -> przyczyna w polu c.blad
       gdy potrzebny pomiar:   bmp280_zlec(&c);                                         */
#ifndef BMP280_H
#define BMP280_H
#include <stdint.h>
#include "magistrala.h"
#include "bmp280_rej.h"
#include "bmp280_rachunek.h"

/* Nastawy pomiaru: pięć zestawów zalecanych w nocie (tabele 4 i 13). */
enum {
    BMP280_N_OSZCZEDNA,         /* ciśnienie x1,  temperatura x1 */
    BMP280_N_MALA,              /* x2,  x1 */
    BMP280_N_STANDARD,          /* x4,  x1 */
    BMP280_N_DUZA,              /* x8,  x1 */
    BMP280_N_NAJWIEKSZA,        /* x16, x2 */
    BMP280_N_ILE
};

/* wartość rejestru ctrl_meas, która zleca jeden pomiar z daną nastawą */
static const uint8_t BMP280_N_CTRL[BMP280_N_ILE] = {
    BMP280_CTRL(BMP280_OSRS_X1, BMP280_OSRS_X1, BMP280_MODE_JEDEN),
    BMP280_CTRL(BMP280_OSRS_X1, BMP280_OSRS_X2, BMP280_MODE_JEDEN),
    BMP280_CTRL(BMP280_OSRS_X1, BMP280_OSRS_X4, BMP280_MODE_JEDEN),
    BMP280_CTRL(BMP280_OSRS_X1, BMP280_OSRS_X8, BMP280_MODE_JEDEN),
    BMP280_CTRL(BMP280_OSRS_X2, BMP280_OSRS_X16, BMP280_MODE_JEDEN)
};
/* najdłuższy czas pomiaru z tabeli 13 (6,4; 8,7; 13,3; 22,5; 43,2 ms), w górę do 1 ms */
static const uint8_t BMP280_N_MS[BMP280_N_ILE] = { 7, 9, 14, 23, 44 };

enum { BS_WYLACZONY, BS_RESET, BS_KOPIOWANIE, BS_SPOCZYNEK, BS_POMIAR, BS_AWARIA };  /* stany */
enum { BMP_NIC, BMP_GOTOWY, BMP_WYNIK, BMP_BLAD };                  /* zdarzenia z kroku */
enum {                                                              /* przyczyny awarii */
    BMP_OK,
    BMP_E_MAGISTRALA,           /* wymiana się nie udała; kod magistrali w polu blad_mag */
    BMP_E_ID,                   /* pod tym adresem jest inny układ */
    BMP_E_CZAS,                 /* układ nie skończył w czasie podanym w nocie */
    BMP_E_POMINIETY,            /* układ zwrócił znacznik pominiętego pomiaru */
    BMP_E_KALIBRACJA            /* współczynniki dają dzielenie przez zero */
};

#define BMP280_PROBY_KOPII  10U         /* ile milisekund czekamy na koniec kopiowania */

typedef struct {
    uint8_t uklad;              /* numer układu dla warstwy magistrali */
    uint8_t stan;
    uint8_t nastawa, filtr;
    uint8_t czeka;              /* milisekundy do następnej czynności */
    uint8_t proby;              /* ile razy wolno jeszcze zapytać, czy układ skończył */
    uint8_t blad, blad_mag;
    uint8_t id;                 /* odczytany identyfikator układu */
    bmp280_kal_t kal;
    int16_t temperatura;        /* setne części stopnia Celsjusza */
    uint32_t cisnienie;         /* paskale */
} bmp280_t;

static inline uint8_t bmp280_awaria(bmp280_t *c, uint8_t blad, uint8_t blad_mag)
{
    c->stan = BS_AWARIA;
    c->blad = blad;
    c->blad_mag = blad_mag;
    return BMP_BLAD;
}

/* Początek pracy: programowy reset układu. Dalszy ciąg wykonuje bmp280_krok(). */
static inline uint8_t bmp280_start(bmp280_t *c, uint8_t uklad, uint8_t nastawa, uint8_t filtr)
{
    uint8_t m;

    c->uklad = uklad;
    c->nastawa = (uint8_t)((nastawa < BMP280_N_ILE) ? nastawa : BMP280_N_STANDARD);
    c->filtr = (uint8_t)((filtr <= BMP280_FILTR_16) ? filtr : BMP280_FILTR_BRAK);
    c->blad = BMP_OK;
    c->blad_mag = MAG_OK;
    c->id = 0;
    m = mag_zapisz(uklad, BMP280_RESET, BMP280_RESET_SLOWO);
    if (m != MAG_OK) {
        return bmp280_awaria(c, BMP_E_MAGISTRALA, m);
    }
    c->stan = BS_RESET;
    c->czeka = BMP280_START_MS + 1U;    /* +1: pierwsze tyknięcie może przyjść zaraz (-> 16.7) */
    return BMP_NIC;
}

/* Kalibracja i rejestr config; wywoływana, gdy układ skończył kopiowanie. */
static inline uint8_t bmp280_przygotuj(bmp280_t *c)
{
    uint8_t b[BMP280_KALIBRACJA_N], m, config = 0;

    m = mag_czytaj(c->uklad, BMP280_KALIBRACJA, b, BMP280_KALIBRACJA_N);
    if (m == MAG_OK) {
        bmp280_kal_rozpakuj(&c->kal, b);
        m = mag_czytaj(c->uklad, BMP280_CONFIG, &config, 1);
    }
    if (m == MAG_OK) {
        /* zmieniamy tylko pola t_sb i filter; pozostałe bity zostają, jak były (-> 13.4) */
        config &= (uint8_t)~(BMP280_T_SB_MASKA | BMP280_FILTR_MASKA);
        config |= (uint8_t)((unsigned)c->filtr << BMP280_FILTR_POZ);
        m = mag_zapisz(c->uklad, BMP280_CONFIG, config);
    }
    if (m != MAG_OK) {
        return bmp280_awaria(c, BMP_E_MAGISTRALA, m);
    }
    c->stan = BS_SPOCZYNEK;
    return BMP_GOTOWY;
}

/* Odczyt i przeliczenie wyniku; wywoływana, gdy układ skończył pomiar. */
static inline uint8_t bmp280_odbierz(bmp280_t *c)
{
    uint8_t b[BMP280_DANE_N], m;
    uint32_t sp, st, p;
    int32_t t_fine;

    m = mag_czytaj(c->uklad, BMP280_DANE, b, BMP280_DANE_N);    /* jedna wymiana: komplet */
    if (m != MAG_OK) {
        return bmp280_awaria(c, BMP_E_MAGISTRALA, m);
    }
    sp = bmp280_surowy(&b[0]);
    st = bmp280_surowy(&b[3]);
    if (sp == BMP280_POMINIETY || st == BMP280_POMINIETY) {
        return bmp280_awaria(c, BMP_E_POMINIETY, MAG_OK);
    }
    t_fine = bmp280_t_fine(&c->kal, (int32_t)st);
    p = bmp280_cisnienie(&c->kal, t_fine, (int32_t)sp);
    if (p == 0U) {
        return bmp280_awaria(c, BMP_E_KALIBRACJA, MAG_OK);
    }
    c->temperatura = bmp280_temperatura(t_fine);
    c->cisnienie = p;
    c->stan = BS_SPOCZYNEK;
    return BMP_WYNIK;
}

/* Zleca jeden pomiar. Zwraca 1, gdy zlecenie przyjęte; 0, gdy sterownik jest zajęty
   albo w stanie awarii. Wynik zgłosi bmp280_krok() zdarzeniem BMP_WYNIK. */
static inline uint8_t bmp280_zlec(bmp280_t *c)
{
    uint8_t m;

    if (c->stan != BS_SPOCZYNEK) {
        return 0;
    }
    m = mag_zapisz(c->uklad, BMP280_CTRL_MEAS, BMP280_N_CTRL[c->nastawa]);
    if (m != MAG_OK) {
        (void)bmp280_awaria(c, BMP_E_MAGISTRALA, m);
        return 0;
    }
    c->stan = BS_POMIAR;
    c->czeka = (uint8_t)(BMP280_N_MS[c->nastawa] + 1U);
    c->proby = BMP280_N_MS[c->nastawa];         /* zapas: drugie tyle, co każe nota */
    return 1;
}

/* Jeden krok automatu; wywoływać co 1 ms z pętli głównej. */
static inline uint8_t bmp280_krok(bmp280_t *c)
{
    uint8_t m, status;

    if (c->stan != BS_RESET && c->stan != BS_KOPIOWANIE && c->stan != BS_POMIAR) {
        return BMP_NIC;
    }
    if (c->czeka != 0U) {               /* odliczanie bez blokowania */
        c->czeka--;
        return BMP_NIC;
    }
    if (c->stan == BS_RESET) {          /* układ już odpowiada: czy to ten, o który chodzi? */
        m = mag_czytaj(c->uklad, BMP280_ID, &c->id, 1);
        if (m != MAG_OK) {
            return bmp280_awaria(c, BMP_E_MAGISTRALA, m);
        }
        if (c->id != BMP280_ID_WARTOSC && c->id != BME280_ID_WARTOSC) {
            return bmp280_awaria(c, BMP_E_ID, MAG_OK);
        }
        c->stan = BS_KOPIOWANIE;
        c->proby = BMP280_PROBY_KOPII;
        return BMP_NIC;
    }
    m = mag_czytaj(c->uklad, BMP280_STATUS, &status, 1);
    if (m != MAG_OK) {
        return bmp280_awaria(c, BMP_E_MAGISTRALA, m);
    }
    if (c->stan == BS_KOPIOWANIE) {
        if ((status & BMP280_STATUS_IM_UPDATE) == 0U) {
            return bmp280_przygotuj(c);
        }
    } else {
        if ((status & BMP280_STATUS_MEASURING) == 0U) {
            return bmp280_odbierz(c);
        }
    }
    if (c->proby == 0U) {               /* układ zajęty dłużej, niż wolno */
        return bmp280_awaria(c, BMP_E_CZAS, MAG_OK);
    }
    c->proby--;
    return BMP_NIC;
}

#endif
