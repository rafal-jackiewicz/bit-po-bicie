/* Rozdział 15: ten sam program, cztery sposoby dojścia do rejestru portu.
   Część zależna od układu to kilka wierszy na początku. Reszta korzysta z makr z rejestr.h.
   Na ATmega328P linijka diod jest podzielona między dwa porty, więc program używa
   tylko bitów 2-7, które leżą w jednym rejestrze. */
#include "start.h"
#include "rejestr.h"

#if defined(__SDCC)                                 /* --- 8051: STC8H, CH552 --- */
#include <8051.h>
#define DIODY                   P2                  /* rejestr SFR pod adresem 0xA0 */
#define DIODY_USTAW(m)          REJ_USTAW(DIODY, m)
#define DIODY_ZERUJ(m)          REJ_ZERUJ(DIODY, m)
#define DIODY_PRZELACZ(m)       REJ_PRZELACZ(DIODY, m)

#elif defined(__AVR__)                              /* --- ATmega328P --- */
#include <avr/io.h>
#define DIODY                   PORTD
#define DIODY_USTAW(m)          REJ_USTAW(DIODY, m)
#define DIODY_ZERUJ(m)          REJ_ZERUJ(DIODY, m)
#define DIODY_PRZELACZ(m)       (PIND = (m))        /* zapis 1 do PINx przełącza bit portu */

#elif defined(__XC8)                                /* --- PIC18F45K22 --- */
#include <xc.h>
#define DIODY                   LATD                /* zatrzask wyjściowy, nie PORTD */
#define DIODY_USTAW(m)          REJ_USTAW(DIODY, m)
#define DIODY_ZERUJ(m)          REJ_ZERUJ(DIODY, m)
#define DIODY_PRZELACZ(m)       REJ_PRZELACZ(DIODY, m)

#else                                               /* --- STM32F103 --- */
#include "stm32f103xb.h"
#define DIODY                   GPIOA->ODR
#define DIODY_USTAW(m)          (GPIOA->BSRR = (m)) /* jeden zapis, bez odczytu */
#define DIODY_ZERUJ(m)          (GPIOA->BRR = (m))
#define DIODY_PRZELACZ(m)       REJ_PRZELACZ(DIODY, m)
#endif

#define POLE_Pos                3U                  /* pole 3-bitowe na bitach 5..3 */
#define POLE_Msk                (0x07U << POLE_Pos)

static void wyslij_bity(uint8_t x)
{
    uint8_t i = 8;
    while (i > 0) {
        i--;
        wyslij_znak(((x >> i) & 1) ? '1' : '0');
    }
}

static void krok(const char *opis)                  /* opis, stan rejestru i przerwa */
{
    wyslij_tekst(opis);
    wyslij_bity((uint8_t)(DIODY & 0xFCU));
    wyslij_tekst("\r\n");
    czekaj_ms(700);
}

int main(void)
{
    start_init();
    pokaz_bajt(0x00);                               /* zgaś całą linijkę */

    while (1) {
        DIODY_ZERUJ(0xFCU);
        krok("start            ");

        DIODY_USTAW(BIT(2));
        krok("ustaw bit 2      ");

        DIODY_USTAW(BIT(7) | BIT(6));
        krok("ustaw bity 7 i 6 ");

        DIODY_PRZELACZ(BIT(4));
        krok("przelacz bit 4   ");

        DIODY_PRZELACZ(BIT(4) | BIT(2));
        krok("przelacz 4 i 2   ");

        DIODY_ZERUJ(BIT(6));
        krok("zeruj bit 6      ");

        REJ_POLE_ZAPISZ(DIODY, POLE_Msk, POLE_Pos, 5U);
        krok("pole 5..3 = 5    ");

        REJ_POLE_ZAPISZ(DIODY, POLE_Msk, POLE_Pos, 2U);
        krok("pole 5..3 = 2    ");

        wyslij_tekst("odczyt pola: ");
        wyslij_znak((char)('0' + REJ_POLE_ODCZYTAJ(DIODY, POLE_Msk, POLE_Pos)));
        wyslij_tekst("\r\nbit 7 ustawiony: ");
        wyslij_znak(REJ_CZY_USTAWIONY(DIODY, BIT(7)) ? '1' : '0');
        wyslij_tekst("\r\nbity 7 i 6 ustawione: ");
        wyslij_znak(REJ_CZY_WSZYSTKIE(DIODY, BIT(7) | BIT(6)) ? '1' : '0');
        wyslij_tekst("\r\n\r\n");
        czekaj_ms(1500);
    }
}
