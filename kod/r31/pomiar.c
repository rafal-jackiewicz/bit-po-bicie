/* Rozdział 31.4, 31.6, 31.7: od przechwyconych stanów licznika do okresu, szerokości impulsu
   i częstotliwości. Dane są zapisane w tablicach, więc program nie potrzebuje sygnału
   i wypisuje to samo na każdym układzie.
   Licznik 16-bitowy zlicza 2 MHz (0,5 us na zliczenie). Sygnał: 440 Hz, wypełnienie 30%. */
#include <stdint.h>
#include "start.h"
#include "pamiec.h"
#include "pomiar.h"

#define F_LICZNIKA  2000000UL

/* Stany licznika przechwycone na kolejnych zboczach narastających i opadających.
   Okres 4545,45 zliczenia; między czwartym a piątym zboczem narastającym licznik się przewija. */
static const W_FLASH uint16_t NARASTAJACE[] = { 51000U, 55545U, 60091U, 64636U, 3646U, 8191U };
static const W_FLASH uint16_t OPADAJACE[]   = { 52364U, 56909U, 61455U, 464U, 5009U, 9555U };
#define ILE     (sizeof(NARASTAJACE) / sizeof(NARASTAJACE[0]))

static void wyslij_liczbe(uint32_t x)       /* liczba dziesiętnie, bez zer wiodących */
{
    char cyfry[10];
    uint8_t ile = 0;

    do {
        cyfry[ile++] = (char)('0' + (uint8_t)(x % 10UL));
        x /= 10UL;
    } while (x != 0);
    while (ile > 0) {
        wyslij_znak(cyfry[--ile]);
    }
}

static void wyslij_x10(uint32_t x)          /* liczba w dziesiątych częściach: 4400 -> 440,0 */
{
    wyslij_liczbe(x / 10UL);
    wyslij_znak(',');
    wyslij_znak((char)('0' + (uint8_t)(x % 10UL)));
}

/* Rozdzielczość względna dwóch metod pomiaru częstotliwości, w ppm (-> 31.6) */
static uint32_t ppm_bramka(uint32_t f, uint32_t bramka_ms)
{
    return 1000000000UL / (f * bramka_ms);          /* 1 / (f * T), T w milisekundach */
}

static uint32_t ppm_okres(uint32_t f, uint32_t f_licznika)
{
    return (f * 1000UL) / (f_licznika / 1000UL);    /* f / f_licznika */
}

static const W_FLASH uint32_t F_PROBNE[] = { 10UL, 100UL, 1000UL, 1414UL, 10000UL, 100000UL };

int main(void)
{
    uint8_t i;
    uint16_t okres = 0, wysoki = 0, calosc;

    start_init();

    wyslij_tekst("okres i czas stanu wysokiego [zliczenia]\r\n");
    for (i = 1; i < ILE; i++) {
        okres = odstep16(NARASTAJACE[i], NARASTAJACE[i - 1]);
        wysoki = odstep16(OPADAJACE[i - 1], NARASTAJACE[i - 1]);
        wyslij_liczbe(okres);
        wyslij_tekst("; ");
        wyslij_liczbe(wysoki);
        wyslij_tekst("\r\n");
    }

    wyslij_tekst("z jednego okresu: ");
    wyslij_x10(czestotliwosc_x10(F_LICZNIKA, okres, 1));
    wyslij_tekst(" Hz, okres ");
    wyslij_liczbe(na_mikrosekundy(okres, F_LICZNIKA));
    wyslij_tekst(" us, wypelnienie ");
    wyslij_x10(wypelnienie_promile(wysoki, okres));
    wyslij_tekst(" %\r\n");

    calosc = odstep16(NARASTAJACE[ILE - 1], NARASTAJACE[0]);    /* pięć okresów naraz */
    wyslij_tekst("z pieciu okresow: ");
    wyslij_liczbe(calosc);
    wyslij_tekst(" zliczen, ");
    wyslij_x10(czestotliwosc_x10(F_LICZNIKA, calosc, 5));
    wyslij_tekst(" Hz\r\n");

    wyslij_tekst("rozdzielczosc [ppm]: f, bramka 1 s, okres przy 2 MHz\r\n");
    for (i = 0; i < sizeof(F_PROBNE) / sizeof(F_PROBNE[0]); i++) {
        uint32_t f = F_PROBNE[i];
        wyslij_liczbe(f);
        wyslij_tekst(" Hz: ");
        wyslij_liczbe(ppm_bramka(f, 1000UL));
        wyslij_tekst("; ");
        wyslij_liczbe(ppm_okres(f, F_LICZNIKA));
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
