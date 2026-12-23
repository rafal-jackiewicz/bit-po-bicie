/* Rozdział 12: cztery wzorce bitowe na linijce diod.
   Zmienna "stan" jest pokazywana na diodach po każdym kroku: ustaw, wyzeruj, przełącz, sprawdź.
   Druga część wypisuje wyniki wyrażeń, w których łatwo o pomyłkę. */
#include "start.h"

#define BIT(n)  (1UL << (n))                        /* maska bitu n, poprawna dla n od 0 do 31 */

static void wyslij_hex(uint32_t x, uint8_t cyfr)    /* liczba szesnastkowa o podanej liczbie cyfr */
{
    while (cyfr > 0) {
        uint8_t c;
        cyfr--;
        c = (uint8_t)((x >> (4 * cyfr)) & 0x0F);
        wyslij_znak((char)(c < 10 ? '0' + c : 'A' + c - 10));
    }
}

static void wyslij_bity(uint8_t x)                  /* osiem bitów, od najstarszego */
{
    uint8_t i = 8;
    while (i > 0) {
        i--;
        wyslij_znak(((x >> i) & 1) ? '1' : '0');
    }
}

static void krok(const char *opis, uint8_t stan)    /* pokaż stan na diodach i na terminalu */
{
    pokaz_bajt(stan);
    wyslij_tekst(opis);
    wyslij_bity(stan);
    wyslij_tekst("\r\n");
    czekaj_ms(800);
}

static void wynik(const char *opis, uint32_t x, uint8_t cyfr)
{
    wyslij_tekst(opis);
    wyslij_hex(x, cyfr);
    wyslij_tekst("\r\n");
}

/* Zmienne volatile: kompilator nie może obliczyć wyników podczas budowania programu. */
static volatile uint8_t  jeden = 1, dwa = 2, osiem = 0x08;
static volatile int16_t  minus8 = -8;
static volatile uint32_t rejestr;
static volatile uint8_t  stan;                      /* to, co widać na diodach */

int main(void)
{
    start_init();

    while (1) {
        stan = 0x00;
        krok("start                     ", stan);

        stan |= (uint8_t)BIT(3);                    /* ustaw bit 3 */
        krok("ustaw bit 3               ", stan);
        stan |= 0x81;                               /* ustaw bity 7 i 0 jedną instrukcją */
        krok("ustaw bity 7 i 0          ", stan);
        stan |= (uint8_t)BIT(3);                    /* drugi raz: bez zmiany */
        krok("ustaw bit 3 ponownie      ", stan);

        stan &= (uint8_t)~BIT(0);                   /* wyzeruj bit 0 */
        krok("wyzeruj bit 0             ", stan);

        stan ^= 0xF0;                               /* przełącz cztery starsze bity */
        krok("przelacz bity 7..4        ", stan);
        stan ^= 0xF0;                               /* drugi raz: powrót */
        krok("przelacz bity 7..4 znowu  ", stan);

        wyslij_tekst("sprawdz: bit 3 = ");
        wyslij_znak((stan & BIT(3)) ? '1' : '0');   /* test maską */
        wyslij_tekst(", bit 2 = ");
        wyslij_znak((char)('0' + ((stan >> 2) & 1)));       /* wartość bitu jako liczba 0 lub 1 */
        wyslij_tekst(", wszystkie z 0x88: ");
        wyslij_znak(((stan & 0x88) == 0x88) ? '1' : '0');
        wyslij_tekst(", ktorykolwiek z 0x0C: ");
        wyslij_znak(((stan & 0x0C) != 0) ? '1' : '0');
        wyslij_tekst(", wszystkie z 0x0C: ");
        wyslij_znak(((stan & 0x0C) == 0x0C) ? '1' : '0');
        wyslij_tekst("\r\n\r\n");

        wynik("1 & 2   = ", (uint32_t)(jeden & dwa), 1);
        wynik("1 && 2  = ", (uint32_t)(jeden && dwa), 1);
        wynik("1 | 2   = ", (uint32_t)(jeden | dwa), 1);
        wynik("1 || 2  = ", (uint32_t)(jeden || dwa), 1);
        wynik("(uint8_t)~0x08 = ", (uint8_t)~osiem, 2);
        wynik("!0x08          = ", (uint32_t)!osiem, 2);
        wynik("(uint16_t)(-8 >> 1) = ", (uint16_t)(minus8 >> 1), 4);

        rejestr = 0xFFFFFFFFUL;
        rejestr &= ~(1U << 3);                      /* maska typu unsigned int: 16 albo 32 bity */
        wynik("rejestr &= ~(1U << 3)  : ", rejestr, 8);
        rejestr = 0xFFFFFFFFUL;
        rejestr &= ~(1UL << 3);                     /* maska 32-bitowa na każdym układzie */
        wynik("rejestr &= ~(1UL << 3) : ", rejestr, 8);
        wyslij_tekst("\r\n");

        czekaj_ms(1500);
    }
}
