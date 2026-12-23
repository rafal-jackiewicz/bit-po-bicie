/* Rozdział 39.6: konfiguracja urządzenia w pamięci nieulotnej, zabezpieczona numerem wersji
   i sumą CRC-16. Program wczytuje ją, zapisuje, wczytuje ponownie, a na koniec psuje jeden
   bajt i pokazuje, że uszkodzenie zostaje wykryte. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "crc16.h"
#include "nvm.h"

#define KONFIG_WERSJA   1U

typedef struct {
    uint8_t wersja;                     /* numer układu pól; zmiana struktury = nowy numer */
    uint8_t jasnosc;
    uint16_t okres_ms;
    uint16_t starty;                    /* licznik uruchomień */
    uint16_t crc;                       /* CRC-16 wszystkich wcześniejszych bajtów */
} konfig_t;                             /* 8 bajtów, bez wypełnienia (-> 18.7) */

#define KONFIG_BEZ_CRC  ((uint8_t)(sizeof(konfig_t) - sizeof(uint16_t)))

static konfig_t k;

static void konfig_domyslna(void)
{
    k.wersja = KONFIG_WERSJA;
    k.jasnosc = 128;
    k.okres_ms = 500;
    k.starty = 0;
}

/* Wczytaj i sprawdź. 0: poprawna; 1: zła suma kontrolna; 2: nieznana wersja */
static uint8_t konfig_wczytaj(void)
{
    nvm_wczytaj((uint8_t *)&k, sizeof(k));
    if (k.crc != crc16((const uint8_t *)&k, KONFIG_BEZ_CRC)) {
        return 1;
    }
    if (k.wersja != KONFIG_WERSJA) {
        return 2;
    }
    return 0;
}

static uint8_t konfig_zapisz(void)
{
    k.crc = crc16((const uint8_t *)&k, KONFIG_BEZ_CRC);
    return nvm_zapisz((const uint8_t *)&k, sizeof(k));
}

static void pokaz(const char *opis, uint16_t x)
{
    wyslij_tekst(opis);
    wyslij_liczbe(x);
}

static void sprawdz(const char *kiedy)
{
    uint8_t wynik = konfig_wczytaj();

    wyslij_tekst(kiedy);
    if (wynik == 0) {
        pokaz(": poprawna, jasnosc ", k.jasnosc);
        pokaz(", okres ", k.okres_ms);
        pokaz(", starty ", k.starty);
        wyslij_tekst("\r\n");
    } else {
        wyslij_tekst(wynik == 1 ? ": zla suma kontrolna" : ": nieznana wersja");
        wyslij_tekst(", przyjmuje wartosci domyslne\r\n");
        konfig_domyslna();
    }
}

int main(void)
{
    start_init();
    sprawdz("po starcie");
    k.starty++;
    if (konfig_zapisz()) {
        wyslij_tekst("blad zapisu\r\n");
    }
    sprawdz("po zapisie");

    k.jasnosc ^= 0x01;                  /* uszkodzenie: jeden bit zmieniony, suma stara */
    nvm_zapisz((const uint8_t *)&k, sizeof(k));
    sprawdz("po uszkodzeniu");
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
