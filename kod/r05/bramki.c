/* Rozdział 5: działania logiczne na linijce diod.
   Bajty A = 0xCC i B = 0xAA dobrano tak, żeby cztery sąsiednie diody
   pokazywały wszystkie cztery wiersze tablicy prawdy:
       A = 1100 1100
       B = 1010 1010
   Program pokazuje kolejno A, B i wyniki działań. Nazwę wysyła przez UART. */
#include "start.h"

static void wyslij_hex(uint8_t x)
{
    static const char cyfry[] = "0123456789ABCDEF";
    wyslij_znak(cyfry[x >> 4]);
    wyslij_znak(cyfry[x & 0x0F]);
}

static void wyslij_bity(uint8_t x)
{
    uint8_t maska;
    for (maska = 0x80; maska != 0; maska >>= 1) {
        wyslij_znak((x & maska) ? '1' : '0');
        if (maska == 0x10) {
            wyslij_znak(' ');           /* odstęp między półbajtami */
        }
    }
}

static void pokaz(const char *nazwa, uint8_t wynik)
{
    pokaz_bajt(wynik);
    wyslij_tekst(nazwa);
    wyslij_bity(wynik);
    wyslij_tekst("  0x");
    wyslij_hex(wynik);
    wyslij_tekst("\r\n");
    czekaj_ms(3000);
}

int main(void)
{
    const uint8_t a = 0xCC;
    const uint8_t b = 0xAA;

    start_init();

    while (1) {
        pokaz("A        ", a);
        pokaz("B        ", b);
        pokaz("A & B    ", a & b);                  /* AND  */
        pokaz("A | B    ", a | b);                  /* OR   */
        pokaz("A ^ B    ", a ^ b);                  /* XOR  */
        pokaz("~A       ", (uint8_t)~a);            /* NOT  */
        pokaz("~(A & B) ", (uint8_t)~(a & b));      /* NAND */
        pokaz("~(A | B) ", (uint8_t)~(a | b));      /* NOR  */
        pokaz("A & ~B   ", a & (uint8_t)~b);        /* różnica zbiorów */
        wyslij_tekst("\r\n");
    }
}
