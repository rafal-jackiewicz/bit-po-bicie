/* Rozdział 16: bufor kołowy i dwa timery programowe na jednym liczniku tyknięć.
   Co 100 tyknięć program wstawia bajt do bufora, co 700 tyknięć pobiera pięć bajtów.
   Diody pokazują wypełnienie bufora: tyle świecących diod, ile bajtów czeka.
   Licznik tyknięć i indeksy bufora startują tuż przed końcem zakresu, żeby się przewinęły. */
#include "start.h"
#define BUFOR_ROZMIAR 8U
#include "bufor.h"
#include "czas.h"

#define OKRES_WSTAW     100U
#define OKRES_POBIERZ   700U
#define PORCJA          5U
#define DLUGOSC_POKAZU  3000U

static void wyslij_hex(uint16_t x, uint8_t cyfr)
{
    static const char cyfry[] = "0123456789ABCDEF";
    while (cyfr > 0) {
        cyfr--;
        wyslij_znak(cyfry[(x >> (4 * cyfr)) & 0x0F]);
    }
}

static void pole(const char *opis, uint16_t x, uint8_t cyfr)
{
    wyslij_tekst(opis);
    wyslij_hex(x, cyfr);
}

static bufor_t bufor;
static volatile uint16_t t_teraz = 20, t_poprz = 65500U, t_okres = 50;
static volatile uint8_t b_teraz = 20, b_poprz = 250, b_okres = 20;
static volatile uint8_t nr_a = 0x05, nr_b = 0xFE, nr_c = 0x80, nr_d = 0x00;

static void stan(uint16_t teraz)                    /* znacznik czasu, indeksy, liczba elementów */
{
    pole("t=", teraz, 4);
    pole(" z=", bufor.zapis, 2);
    pole(" o=", bufor.odczyt, 2);
    pole(" ile=", bufor_ile(&bufor), 1);
}

static void roznice(void)
{
    pole("uplynelo16(0014, FFDC) = ", uplynelo16(t_teraz, t_poprz), 4);
    pole("  termin_minal16(0014, FFDC) = ", termin_minal16(t_teraz, t_poprz), 1);
    pole("\r\n16 bitow: z rzutowaniem ", (uint16_t)(t_teraz - t_poprz) >= t_okres, 1);
    pole(", bez rzutowania ", t_teraz - t_poprz >= t_okres, 1);
    pole("\r\n 8 bitow: z rzutowaniem ", (uint8_t)(b_teraz - b_poprz) >= b_okres, 1);
    pole(", bez rzutowania ", b_teraz - b_poprz >= b_okres, 1);
    pole("\r\nnowszy8(05, FE) = ", nowszy8(nr_a, nr_b), 1);
    pole("  nowszy8(FE, 05) = ", nowszy8(nr_b, nr_a), 1);
    pole("\r\nnowszy8(80, 00) = ", nowszy8(nr_c, nr_d), 1);
    pole("  nowszy8(00, 80) = ", nowszy8(nr_d, nr_c), 1);
    pole("\r\nnowszy16(0014, FFDC) = ", nowszy16(t_teraz, t_poprz), 1);
    wyslij_tekst("\r\n\r\n");
}

int main(void)
{
    timer_prog_t wstaw, pobierz;
    uint16_t teraz, poczatek;
    uint8_t numer, x, i;

    start_init();

    while (1) {
        teraz = 0xFF00U;                            /* 256 tyknięć przed przewinięciem */
        poczatek = teraz;
        numer = 0;
        bufor_init(&bufor);
        bufor.zapis = 0xFC;                         /* indeksy też blisko końca zakresu */
        bufor.odczyt = 0xFC;
        timer_ustaw(&wstaw, teraz, OKRES_WSTAW);
        timer_ustaw(&pobierz, teraz, OKRES_POBIERZ);

        while (uplynelo16(teraz, poczatek) < DLUGOSC_POKAZU) {
            if (timer_minal(&wstaw, teraz)) {       /* zadanie 1: producent */
                if (!bufor_wstaw(&bufor, numer)) {
                    stan(teraz);
                    pole(" pelny, przepada ", numer, 2);
                    wyslij_tekst("\r\n");
                }
                numer++;
            }
            if (timer_minal(&pobierz, teraz)) {     /* zadanie 2: odbiorca */
                stan(teraz);
                wyslij_tekst(" pobrano");
                for (i = 0; i < PORCJA && bufor_pobierz(&bufor, &x); i++) {
                    pole(" ", x, 2);
                }
                wyslij_tekst("\r\n");
            }
            pokaz_bajt((uint8_t)((1U << bufor_ile(&bufor)) - 1U));

            czekaj_ms(1);                           /* jedno tyknięcie = 1 ms */
            teraz++;
        }
        roznice();
    }
}
