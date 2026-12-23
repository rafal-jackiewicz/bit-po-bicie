/* Rozdział 31.5: licznik 16-bitowy rozszerzony licznikiem przepełnień i wyścig na granicy
   przepełnienia. Model bez sprzętu: znamy prawdziwy czas zbocza (32 bity) i sprawdzamy,
   co złoży z niego procedura obsługi, gdy zbocze i przepełnienie wypadną tuż obok siebie,
   a przerwania są przez chwilę wyłączone, więc oba zgłoszenia czekają razem.
   Trzy sposoby składania:
     A – najpierw przechwycenie, potem przepełnienie, bez poprawki,
     B – najpierw przepełnienie, potem przechwycenie, bez poprawki,
     C – najpierw przechwycenie z poprawką z funkcji znacznik32(). */
#include <stdint.h>
#include "start.h"
#include "pamiec.h"
#include "pomiar.h"

#define PRZEPELNIENIE   0x00030000UL    /* chwila trzeciego przepełnienia licznika */

/* Położenie zbocza względem przepełnienia, w zliczeniach */
static const W_FLASH int8_t PRZESUNIECIE[] = { -100, -20, -1, 0, 1, 20, 100 };
#define ILE     (sizeof(PRZESUNIECIE) / sizeof(PRZESUNIECIE[0]))

static volatile uint8_t flaga_przepelnienia = 1;   /* w tej próbie przepełnienie zawsze czeka */

static void wyslij_hex32(uint32_t x)
{
    uint8_t i;

    for (i = 0; i < 8; i++) {
        uint8_t c = (uint8_t)(x >> 28);
        wyslij_znak((char)(c < 10 ? '0' + c : 'A' + c - 10));
        x <<= 4;
    }
}

static void wynik(uint32_t zlozony, uint32_t prawdziwy)
{
    wyslij_znak(' ');
    wyslij_hex32(zlozony);
    wyslij_tekst(zlozony == prawdziwy ? " ok  " : " BLAD");
}

int main(void)
{
    uint8_t i;

    start_init();
    wyslij_tekst("zbocze    A              B              C\r\n");
    for (i = 0; i < ILE; i++) {
        uint32_t zbocze = PRZEPELNIENIE + (uint32_t)(int32_t)PRZESUNIECIE[i];
        uint16_t przechwyt = (uint16_t)zbocze;          /* to zapisał sprzęt */
        uint16_t doliczone = 2;                         /* przepełnienia obsłużone wcześniej */

        /* W chwili wejścia do obsługi czekają oba zgłoszenia: flaga przepełnienia = 1 */
        wyslij_hex32(zbocze);
        wynik(((uint32_t)doliczone << 16) | przechwyt, zbocze);                /* A */
        wynik(((uint32_t)(uint16_t)(doliczone + 1U) << 16) | przechwyt, zbocze);       /* B */
        wynik(znacznik32(doliczone, przechwyt, flaga_przepelnienia), zbocze);  /* C */
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
