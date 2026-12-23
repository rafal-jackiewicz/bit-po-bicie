/* Rozdział 11: ten sam program, różne wyniki.
   Wypisuje rozmiary typów, a potem wyniki siedmiu wyrażeń zależnych od rozmiaru typu int
   oraz tych samych wyrażeń zapisanych przenośnie.
   Na diodach: rozmiar typu int w bitach (16 albo 32). */
#include "start.h"

static void wyslij_liczbe(int32_t x)                /* liczba dziesiętna ze znakiem */
{
    char bufor[10];
    uint8_t n = 0;
    uint32_t u = (uint32_t)x;

    if (x < 0) {
        wyslij_znak('-');
        u = 0UL - u;                                /* moduł, poprawny także dla -2147483648 */
    }
    do {
        bufor[n++] = (char)('0' + (uint8_t)(u % 10));
        u /= 10;
    } while (u != 0);
    while (n > 0) {
        wyslij_znak(bufor[--n]);
    }
}

static void wiersz(const char *opis, int32_t wynik)
{
    wyslij_tekst(opis);
    wyslij_liczbe(wynik);
    wyslij_tekst("\r\n");
}

/* Zmienne volatile: kompilator nie może obliczyć wyników podczas budowania programu. */
static volatile uint8_t  a8 = 200, b8 = 100, maska = 0x0F;
static volatile uint16_t a16 = 40000U, b16 = 40000U, jeden16 = 1;
static volatile int16_t  minus = -1;
static volatile uint8_t  n15 = 15;
static volatile int16_t  dzielna = -7, dzielnik = 2;

int main(void)
{
    uint8_t  s8;
    uint32_t s32;

    start_init();
    pokaz_bajt((uint8_t)(sizeof(int) * 8));

    while (1) {
        wyslij_tekst("Rozmiary w bajtach\r\n");
        wiersz("char      ", (int32_t)sizeof(char));
        wiersz("short     ", (int32_t)sizeof(short));
        wiersz("int       ", (int32_t)sizeof(int));
        wiersz("long      ", (int32_t)sizeof(long));
        wiersz("long long ", (int32_t)sizeof(long long));
        wiersz("wskaznik  ", (int32_t)sizeof(char *));
        wiersz("char ze znakiem: ", (char)0xFF < 0);

        wyslij_tekst("Wyrazenia zalezne od rozmiaru int\r\n");
        s32 = a16 + b16;                            /* 40000 + 40000 */
        wiersz("1. a16 + b16           = ", (int32_t)s32);
        s32 = a16 * b16;                            /* 40000 * 40000 = 1 600 000 000 */
        wiersz("2. a16 * b16           = ", (int32_t)s32);
        s32 = 1 << n15;                             /* jedynka przesunięta o 15 */
        wiersz("3. 1 << 15             = ", (int32_t)s32);
        wiersz("4. minus < jeden16     = ", minus < jeden16);
        wiersz("5. jeden16 - 2 < 0     = ", (jeden16 - 2) < 0);
        s32 = ~a16;                                 /* negacja 40000 */
        wiersz("6. ~a16                = ", (int32_t)s32);
        s32 = a16 << 4;                             /* 40000 * 16 */
        wiersz("7. a16 << 4            = ", (int32_t)s32);

        wyslij_tekst("Te same wyrazenia zapisane przenosnie\r\n");
        s32 = (uint32_t)a16 + b16;
        wiersz("1. (uint32_t)a16 + b16 = ", (int32_t)s32);
        s32 = (uint32_t)a16 * b16;
        wiersz("2. (uint32_t)a16 * b16 = ", (int32_t)s32);
        s32 = 1UL << n15;
        wiersz("3. 1UL << 15           = ", (int32_t)s32);
        wiersz("4. minus < (int32_t)jeden16 = ", (int32_t)minus < (int32_t)jeden16);
        wiersz("5. (int32_t)jeden16 - 2 < 0 = ", ((int32_t)jeden16 - 2) < 0);
        s32 = (uint16_t)~a16;
        wiersz("6. (uint16_t)~a16      = ", (int32_t)s32);
        s32 = (uint32_t)a16 << 4;
        wiersz("7. (uint32_t)a16 << 4  = ", (int32_t)s32);

        wyslij_tekst("Wyrazenia niezalezne od rozmiaru int\r\n");
        wiersz("a8 + b8                = ", a8 + b8);               /* 200 + 100 w typie int */
        s8 = a8 + b8;                                               /* obcięcie do 8 bitów */
        wiersz("s8 = a8 + b8           = ", s8);
        wiersz("~maska == 0xF0         = ", ~maska == 0xF0);        /* fałsz: ~ działa na int */
        wiersz("(uint8_t)~maska == 0xF0 = ", (uint8_t)~maska == 0xF0);
        wiersz("-7 / 2                 = ", dzielna / dzielnik);
        wiersz("-7 % 2                 = ", dzielna % dzielnik);
        wyslij_tekst("\r\n");

        czekaj_ms(2000);
    }
}
