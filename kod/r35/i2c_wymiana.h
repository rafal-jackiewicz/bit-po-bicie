/* Rozdział 35.5: wymiana z układem podrzędnym I2C zbudowana z pięciu operacji podstawowych.
   Operacje dostarcza plik sprzętowy (i2c.h) albo programowy (i2c_prog.h):
       i2c_start()          warunek START
       i2c_restart()        powtórzony START, bez zwalniania magistrali
       i2c_wyslij(bajt)     wyślij bajt; zwraca 0, gdy odbiorca potwierdził (ACK)
       i2c_odbierz(ack)     odbierz bajt; ack = 1: potwierdź, ack = 0: to był ostatni
       i2c_stop()           warunek STOP
   oraz zmienną i2c_blad_czasu, ustawianą, gdy oczekiwanie przekroczy limit. */
#ifndef I2C_WYMIANA_H
#define I2C_WYMIANA_H
#include <stdint.h>

#define I2C_OK              0U
#define I2C_BRAK_UKLADU     1U      /* nikt nie potwierdził adresu */
#define I2C_ODMOWA          2U      /* układ nie potwierdził bajtu danych */
#define I2C_CZAS            3U      /* przekroczony limit oczekiwania */

/* bajt adresowy z bitem R/W = 0 (zapis) i R/W = 1 (odczyt) */
#define I2C_ZAPIS(adres)    ((uint8_t)((unsigned)(adres) << 1))
#define I2C_ODCZYT(adres)   ((uint8_t)(((unsigned)(adres) << 1) | 1U))

static uint8_t i2c_wymiana(uint8_t adres, const uint8_t *nad, uint8_t n_nad,
                           uint8_t *odb, uint8_t n_odb);

#ifndef I2C_WLASNA_WYMIANA
/* Wyślij n_nad bajtów, a potem odbierz n_odb bajtów; 'adres' jest 7-bitowy.
   Gdy są obie części, rozdziela je powtórzony START. Zawsze kończy warunkiem STOP. */
static uint8_t i2c_wymiana(uint8_t adres, const uint8_t *nad, uint8_t n_nad,
                           uint8_t *odb, uint8_t n_odb)
{
    uint8_t i, wynik = I2C_OK;

    i2c_blad_czasu = 0;
    i2c_start();
    if (n_nad > 0 || n_odb == 0) {
        if (i2c_wyslij(I2C_ZAPIS(adres))) {
            wynik = I2C_BRAK_UKLADU;
        }
        for (i = 0; wynik == I2C_OK && i < n_nad; i++) {
            if (i2c_wyslij(nad[i])) {
                wynik = I2C_ODMOWA;
            }
        }
        if (wynik == I2C_OK && n_odb > 0) {
            i2c_restart();
        }
    }
    if (wynik == I2C_OK && n_odb > 0) {
        if (i2c_wyslij(I2C_ODCZYT(adres))) {
            wynik = I2C_BRAK_UKLADU;
        } else {
            for (i = 0; i < n_odb; i++) {
                /* ostatni bajt bez potwierdzenia */
                odb[i] = i2c_odbierz((uint8_t)(i != (uint8_t)(n_odb - 1)));
            }
        }
    }
    i2c_stop();                         /* także po błędzie: magistrala musi zostać zwolniona */
    if (i2c_blad_czasu) {
        wynik = I2C_CZAS;
    }
    return wynik;
}
#endif

/* Czy pod adresem jest układ? Sam bajt adresowy i STOP. */
static inline uint8_t i2c_obecny(uint8_t adres)
{
    return (uint8_t)(i2c_wymiana(adres, 0, 0, 0, 0) == I2C_OK);
}

/* Zapis jednego rejestru układu: numer rejestru, potem wartość */
static inline uint8_t i2c_zapisz_rejestr(uint8_t adres, uint8_t rejestr, uint8_t wartosc)
{
    uint8_t ramka[2];

    ramka[0] = rejestr;
    ramka[1] = wartosc;
    return i2c_wymiana(adres, ramka, 2, 0, 0);
}

/* Odczyt n bajtów, poczynając od rejestru o podanym numerze */
static inline uint8_t i2c_czytaj_rejestry(uint8_t adres, uint8_t rejestr, uint8_t *bufor, uint8_t n)
{
    return i2c_wymiana(adres, &rejestr, 1, bufor, n);
}

#endif
