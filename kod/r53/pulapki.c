/* Rozdział 53.6: osiem pułapek z listy kontrolnej. Każda para wierszy liczy to samo dwa razy:
   zapisem z błędem i zapisem poprawnym. Część błędów widać tylko tam, gdzie int ma 16 bitów,
   część tylko tam, gdzie ma 32. Zmienne są volatile, żeby rachunek odbył się w układzie. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"

static volatile uint8_t  maska = 0xF0, a8 = 200, b8 = 100, bajt = 0x80, nr = 15;
static volatile uint16_t a16 = 50000U, b16 = 2, teraz = 5, start = 65530U;
static volatile int16_t  t1 = 30000, t2 = 30000;
static volatile int8_t   ujemna = -16;

static void wynik(const char *opis, uint32_t zle, uint32_t dobrze)
{
    wyslij_tekst(opis);
    wyslij_liczbe(zle, 11);
    wyslij_liczbe(dobrze, 11);
    wyslij_tekst((zle == dobrze) ? "\r\n" : "  <- blad\r\n");
}

int main(void)
{
    uint8_t suma8;
    uint32_t zle, dobrze;

    start_init();
    wyslij_tekst("rozmiar int: ");
    wyslij_liczbe(sizeof(int), 0);
    wyslij_tekst("\r\npulapka                           zle     dobrze\r\n");

    /* 1. Negacja maski: ~ działa na int, starsze bity wyniku to jedynki (-> 12.10) */
    zle = (~maska == 0x0F);
    dobrze = ((uint8_t)~maska == 0x0F);
    wynik("1 ~maska == 0x0F       ", zle, dobrze);

    /* 2. Przesunięcie bajtu: wynik ma szerokość int, dziewiąty bit nie znika (-> 11.4) */
    zle = ((bajt << 1) == 0);
    dobrze = ((uint8_t)(bajt << 1) == 0);
    wynik("2 (bajt << 1) == 0     ", zle, dobrze);

    /* 3. Suma w zmiennej 8-bitowej: obcięcie przed dzieleniem (-> 11.6) */
    suma8 = (uint8_t)(a8 + b8);
    zle = suma8 / 2U;
    dobrze = (uint8_t)((a8 + b8) / 2);
    wynik("3 (200 + 100) / 2      ", zle, dobrze);

    /* 4. Iloczyn 16 x 16: liczony w typie int, zanim trafi do zmiennej 32-bitowej (-> 11.4) */
    zle = a16 * b16;
    dobrze = (uint32_t)a16 * b16;
    wynik("4 50000 * 2            ", zle, dobrze);

    /* 5. Maska bitu 15: jedynka typu int przesunięta do bitu znaku (-> 11.8) */
    zle = (uint32_t)(1 << nr);
    dobrze = 1UL << nr;
    wynik("5 1 << 15              ", zle, dobrze);

    /* 6. Różnica czasu: bez rzutowania odejmowanie odbywa się w int (-> 11.4, 16.5) */
    zle = (teraz - start >= 10);
    dobrze = ((uint16_t)(teraz - start) >= 10U);
    wynik("6 teraz - start >= 10  ", zle, dobrze);

    /* 7. Średnia dwóch int16_t: suma przekracza zakres 16 bitów (-> 11.7) */
    zle = (uint16_t)((t1 + t2) / 2);
    dobrze = (uint16_t)(((int32_t)t1 + t2) / 2);
    wynik("7 (30000 + 30000) / 2  ", zle, dobrze);

    /* 8. Przesunięcie liczby ujemnej w prawo powiela bit znaku (-> 12.11) */
    zle = (uint8_t)(ujemna >> 2);
    dobrze = (uint8_t)((uint8_t)ujemna >> 2);
    wynik("8 0xF0 >> 2            ", zle, dobrze);

    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
