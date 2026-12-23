/* Rozdział 28.13: wyświetlacz siedmiosegmentowy z multipleksowaniem.
   Część 1 (bez sprzętu): kody segmentów kilku liczb idą na UART.
   Część 2 (na płytce): licznik dziesiątych części sekundy na czterech cyfrach. */
#include <stdint.h>
#include "start.h"
#include "plytka.h"
#include "wyswietlacz.h"

static void wyslij_hex8(uint8_t x)
{
    uint8_t c = x >> 4;

    wyslij_znak((char)(c < 10 ? '0' + c : 'A' + c - 10));
    c = x & 0x0F;
    wyslij_znak((char)(c < 10 ? '0' + c : 'A' + c - 10));
}

static void proba(const char *napis, uint16_t x)
{
    uint8_t i;

    wyswietlacz_liczba(x);
    wyslij_tekst(napis);
    wyslij_tekst(" -> tysiace..jednosci:");
    for (i = 4; i > 0; i--) {
        wyslij_znak(' ');
        wyslij_hex8(obraz[i - 1]);
    }
    wyslij_tekst("\r\n");
}

int main(void)
{
    uint16_t liczba = 0;
    uint8_t ms = 0;

    start_init();
    proba("1234", 1234);
    proba("507", 507);
    proba("0", 0);

    CYFRY_INIT();
    wyswietlacz_liczba(liczba);
    for (;;) {
        czekaj_ms(1);
        wyswietlacz_krok();                         /* każda cyfra świeci co czwarty krok */
        if (++ms >= 100) {
            ms = 0;
            liczba = (liczba < 9999) ? liczba + 1 : 0;
            wyswietlacz_liczba(liczba);
        }
    }
}
