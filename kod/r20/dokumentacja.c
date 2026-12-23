/* Rozdział 20: od opisu rejestru do programu.
   Program uruchamia przerwanie okresowe zestawu startowego, a potem odczytuje rejestry timera,
   rozkłada je na pola według opisu z dokumentacji i ze wzoru ze schematu blokowego oblicza
   częstotliwość przerwań. Na każdym z czterech układów powinno wyjść 1000 Hz. */
#include "start.h"
#include "tyk.h"
#include "timer.h"

#if defined(__SDCC)
#include "stc8h.h"
#elif defined(__AVR__)
#include <avr/io.h>
#elif defined(__XC8)
#include <xc.h>
#else
#include "stm32f103xb.h"
#endif

void tyk_przerwanie(void)
{
}

static void wyslij_hex8(uint8_t x)
{
    static const char cyfry[] = "0123456789ABCDEF";
    wyslij_znak(cyfry[x >> 4]);
    wyslij_znak(cyfry[x & 0x0F]);
}

static void wyslij_liczbe(uint32_t x)
{
    char cyfry[10];
    uint8_t n = 0;
    do {
        cyfry[n++] = (char)('0' + (uint8_t)(x % 10UL));
        x /= 10UL;
    } while (x != 0);
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

static void pole(const char *opis, uint32_t x)
{
    wyslij_tekst(opis);
    wyslij_liczbe(x);
}

static void rejestr(const char *nazwa, uint8_t x)
{
    wyslij_tekst(nazwa);
    wyslij_tekst(" = 0x");
    wyslij_hex8(x);
}

int main(void)
{
    uint32_t hz;

    start_init();
    pokaz_bajt(0xFF);                       /* próba diod; ostatnie użycie czekaj_ms() */
    czekaj_ms(200);
    tyk_init();

#if defined(__SDCC)
    {
        uint8_t auxr = AUXR;
        wyslij_tekst("STC8H8K64U, Timer 0\r\n");
        rejestr("AUXR", auxr);
        pole(": T0x12 = ", (auxr & AUXR_T0x12_Msk) != 0);
        wyslij_tekst("\r\nnastawa = 0xF830: 2000 zliczen");
        hz = stc_t0_hz(24000000UL, auxr, 0xF830U);
    }
#elif defined(__AVR__)
    {
        uint8_t tccr0b = TCCR0B, ocr0a = OCR0A;
        wyslij_tekst("ATmega328P, Timer 0\r\n");
        rejestr("TCCR0B", tccr0b);
        pole(": CS0 = ", (tccr0b & TCCR0B_CS0_Msk) >> TCCR0B_CS0_Pos);
        pole(", WGM02 = ", (tccr0b & TCCR0B_WGM02_Msk) >> TCCR0B_WGM02_Pos);
        wyslij_tekst("\r\n");
        rejestr("OCR0A", ocr0a);
        pole(": ", (uint32_t)ocr0a + 1UL);
        wyslij_tekst(" zliczen");
        hz = avr_t0_hz(16000000UL, tccr0b, ocr0a);
    }
#elif defined(__XC8)
    {
        uint8_t t2con = T2CON, pr2 = PR2;
        wyslij_tekst("PIC18F45K22, Timer 2\r\n");
        rejestr("T2CON", t2con);
        pole(": T2CKPS = ", (uint8_t)((t2con & T2CON_T2CKPS_Msk) >> T2CON_T2CKPS_Pos));
        pole(", TMR2ON = ", (uint8_t)((t2con & T2CON_TMR2ON_Msk) >> T2CON_TMR2ON_Pos));
        pole(", T2OUTPS = ", (uint8_t)((t2con & T2CON_T2OUTPS_Msk) >> T2CON_T2OUTPS_Pos));
        wyslij_tekst("\r\n");
        rejestr("PR2", pr2);
        pole(": ", (uint32_t)pr2 + 1UL);
        wyslij_tekst(" zliczen");
        hz = pic_t2_hz(16000000UL, t2con, pr2);
    }
#else
    {
        uint32_t ctrl = SysTick->CTRL, load = SysTick->LOAD;
        wyslij_tekst("STM32F103, SysTick\r\n");
        rejestr("CTRL", (uint8_t)ctrl);
        pole(": ENABLE = ", (ctrl & SYST_ENABLE_Msk) != 0);
        pole(", TICKINT = ", (ctrl & SYST_TICKINT_Msk) != 0);
        pole(", CLKSOURCE = ", (ctrl & SYST_CLKSOURCE_Msk) != 0);
        pole("\r\nLOAD = ", load);
        pole(": ", load + 1UL);
        wyslij_tekst(" zliczen");
        hz = systick_hz(8000000UL, ctrl, load);
    }
#endif
    pole("\r\nczestotliwosc przerwan: ", hz);
    wyslij_tekst(" Hz\r\n");

    pokaz_bajt(hz == 1000UL ? 0x0F : 0xF0);
    while (1) {
    }
}
