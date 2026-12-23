/* Rozdział 33.5: echo przez UART na przerwaniach. Program odsyła każdy odebrany znak,
   zamieniając małe litery na wielkie. Kropka kończy wiersz raportem o liczbie znaków i błędów.
   Po uart_init() nie wolno używać wyslij_znak z zestawu: nadajnikiem rządzi przerwanie. */
#include <stdint.h>
#include "start.h"
#include "uart.h"

static void uart_liczba(uint8_t x)
{
    char cyfry[3];
    uint8_t n = 0;

    do {
        cyfry[n++] = (char)('0' + x % 10U);
        x /= 10U;
    } while (x != 0);
    while (n > 0) {
        while (!uart_wyslij((uint8_t)cyfry[--n])) {
            n++;                        /* bufor pełny: spróbuj jeszcze raz */
        }
    }
}

int main(void)
{
    uint8_t bajt, odebrane = 0;

    start_init();
    uart_init();
    PRZERWANIA_WLACZ();
    uart_tekst("echo\r\n");
    while (1) {
        if (!uart_odbierz(&bajt)) {
            continue;                   /* tu program mógłby robić coś innego */
        }
        odebrane++;
        if (bajt == '.') {
            uart_tekst("\r\nznaki ");
            uart_liczba(odebrane);
            uart_tekst(", bledy ramki ");
            uart_liczba(uart_bledy_ramki);
            uart_tekst(", przepelnienia ");
            uart_liczba(uart_bledy_przepelnienia);
            uart_tekst(", zgubione ");
            uart_liczba(uart_zgubione);
            uart_tekst("\r\n");
        } else {
            if (bajt >= 'a' && bajt <= 'z') {
                bajt &= (uint8_t)~0x20U;        /* bit 5 odróżnia małe litery od wielkich */
            }
            while (!uart_wyslij(bajt)) {
            }
        }
    }
}
