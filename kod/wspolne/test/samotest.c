/* Dodatek D: samotest biblioteki na układzie.
   Program liczy sumy kontrolne z sumy.h, wysyła je przez UART i pokazuje wynik na diodach:
   0x0F, gdy wszystkie sześć sum zgadza się z wartościami z komputera PC, 0xF0, gdy nie. */
#include "start.h"
#include "sumy.h"

#define SUMA_BAJTOW     0x39EAU
#define SUMA_SLOW       0xCCC5U
#define SUMA_ROTACJI    0x0286U
#define SUMA_POL        0x62A9U
#define SUMA_DLUGICH    0x7E9EU
#define SUMA_MODULARNA  0x7EA5U

static void wyslij_hex(uint16_t x)
{
    static const char cyfry[] = "0123456789ABCDEF";
    uint8_t i = 4;
    while (i > 0) {
        i--;
        wyslij_znak(cyfry[(x >> (4 * i)) & 0x0F]);
    }
    wyslij_znak(' ');
}

int main(void)
{
    uint16_t a, b, c, d, e, f;

    start_init();
    while (1) {
        a = suma_bajtow();
        b = suma_slow();
        c = suma_rotacji();
        d = suma_pol();
        e = suma_dlugich();
        f = suma_modularna();

        wyslij_tekst("sumy kontrolne: ");
        wyslij_hex(a);
        wyslij_hex(b);
        wyslij_hex(c);
        wyslij_hex(d);
        wyslij_hex(e);
        wyslij_hex(f);
        if (a == SUMA_BAJTOW && b == SUMA_SLOW && c == SUMA_ROTACJI && d == SUMA_POL
            && e == SUMA_DLUGICH && f == SUMA_MODULARNA) {
            wyslij_tekst("zgodne\r\n");
            pokaz_bajt(0x0F);
        } else {
            wyslij_tekst("BLAD\r\n");
            pokaz_bajt(0xF0);
        }
        czekaj_ms(2000);
    }
}
