/* Rozdział 33.4: ile różnicy prędkości znosi odbiornik x16? Model z pliku odbiornik.h odbiera
   ramki 8N1 od nadajnika szybszego albo wolniejszego o zadaną liczbę promili, przy różnych
   położeniach zbocza startu względem próbek. Te same wyniki na czterech symulatorach. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "odbiornik.h"

static const uint8_t BAJTY[] = { 0x00, 0x7F, 0x80, 0xFF };
static const uint16_t FAZY[] = { 1, 500, 1000 };

#define ILE(t)      ((uint8_t)(sizeof(t) / sizeof((t)[0])))

/* 0 = wszystkie ramki odebrane poprawnie; 1 = zły bajt bez sygnału błędu; 2 = błąd ramki */
static uint8_t proba(int16_t promile)
{
    static proba_t p;
    uint8_t b, f, kod, wynik, najgorszy = 0;

    p.bit_nad = 16000000UL / (uint32_t)(1000 + promile);        /* nadajnik szybszy: bit krótszy */
    for (b = 0; b < ILE(BAJTY); b++) {
        for (f = 0; f < ILE(FAZY); f++) {
            p.bajt = BAJTY[b];
            p.faza = FAZY[f];
            kod = odbierz_ramke(&p, &wynik);
            if (kod != ODB_OK) {
                najgorszy = 2;
            } else if (wynik != BAJTY[b] && najgorszy == 0) {
                najgorszy = 1;
            }
        }
    }
    return najgorszy;
}

static void promile_ze_znakiem(int16_t x)
{
    wyslij_znak(x < 0 ? '-' : '+');
    wyslij_liczbe((uint16_t)(x < 0 ? -x : x));
}

int main(void)
{
    int16_t e, granica;

    start_init();
    wyslij_tekst("roznica predkosci nadajnika [promile]: wynik\r\n");
    for (e = -60; e <= 60; e += 10) {
        promile_ze_znakiem(e);
        switch (proba(e)) {
        case 0:  wyslij_tekst(": ok\r\n"); break;
        case 1:  wyslij_tekst(": ZLY BAJT bez sygnalu bledu\r\n"); break;
        default: wyslij_tekst(": BLAD RAMKI\r\n"); break;
        }
    }
    for (granica = 40; proba((int16_t)(granica + 1)) == 0; granica++) {
    }
    wyslij_tekst("granica dla nadajnika szybszego: ");
    promile_ze_znakiem(granica);
    wyslij_tekst("\r\n");
    for (granica = -40; proba((int16_t)(granica - 1)) == 0; granica--) {
    }
    wyslij_tekst("granica dla nadajnika wolniejszego: ");
    promile_ze_znakiem(granica);
    wyslij_tekst("\r\nkoniec\r\n");
    while (1) {
    }
}
