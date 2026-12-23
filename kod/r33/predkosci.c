/* Rozdział 33.3–33.4: liczba podziałów, prędkość rzeczywista i błąd dla kilku układów i zegarów.
   Te same wyniki na czterech symulatorach. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "predkosc.h"

typedef struct {
    const char *nazwa;
    uint32_t f_clk;
    uint16_t k;                 /* stały podział generatora */
    uint32_t n_max;             /* największa liczba podziałów, jaką mieści rejestr */
} generator_t;

static const generator_t GENERATORY[] = {
    { "8051 11,0592 MHz, SMOD=0", 11059200UL, 384,   256UL },
    { "8051 11,0592 MHz, SMOD=1", 11059200UL, 192,   256UL },
    { "8051 12 MHz, SMOD=1",      12000000UL, 192,   256UL },
    { "STC8H 24 MHz, 1T",         24000000UL,   4, 65536UL },
    { "ATmega 16 MHz",            16000000UL,  16,  4096UL },
    { "ATmega 16 MHz, U2X",       16000000UL,   8,  4096UL },
    { "PIC18 16 MHz, k=4",        16000000UL,   4, 65536UL },
    { "STM32 8 MHz",               8000000UL,   1, 65535UL },
};
static const uint32_t PREDKOSCI[] = { 9600UL, 115200UL };

#define ILE(t)      ((uint8_t)(sizeof(t) / sizeof((t)[0])))

static void wyslij_setne(int16_t x)     /* liczba w setnych częściach, ze znakiem: +0,16 */
{
    uint16_t m = (uint16_t)(x < 0 ? -x : x);

    wyslij_znak(x < 0 ? '-' : '+');
    wyslij_liczbe(m / 100U);
    wyslij_znak(',');
    wyslij_znak((char)('0' + (m / 10U) % 10U));
    wyslij_znak((char)('0' + m % 10U));
}

int main(void)
{
    uint8_t g, p;
    uint32_t n, b;

    start_init();
    for (g = 0; g < ILE(GENERATORY); g++) {
        wyslij_tekst(GENERATORY[g].nazwa);
        wyslij_tekst("\r\n");
        for (p = 0; p < ILE(PREDKOSCI); p++) {
            n = uart_podzial(GENERATORY[g].f_clk, GENERATORY[g].k, PREDKOSCI[p]);
            wyslij_tekst("  ");
            wyslij_liczbe(PREDKOSCI[p]);
            if (n == 0 || n > GENERATORY[g].n_max) {
                wyslij_tekst(": poza zakresem\r\n");
                continue;
            }
            b = uart_predkosc(GENERATORY[g].f_clk, GENERATORY[g].k, n);
            wyslij_tekst(": n = ");
            wyslij_liczbe(n);
            wyslij_tekst(", ");
            wyslij_liczbe(b);
            wyslij_tekst(" b/s, ");
            wyslij_setne(uart_blad_x100(b, PREDKOSCI[p]));
            wyslij_tekst("%\r\n");
        }
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
