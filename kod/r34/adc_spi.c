/* Rozdział 34.10: przetwornik MCP3008 przez sprzętowe SPI.
   Połączenia: SCK -> CLK (13), MOSI -> DIN (11), MISO <- DOUT (12), linia wyboru -> CS (10).
   Napięcie odniesienia 5 V (na Blue Pill 3,3 V: zmień U_REF_MV). */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#define SPI_TRYB    0
#define SPI_F_MAX   1000000UL           /* z zapasem poniżej granicy układu */
#include "spi.h"
#include "mcp3008.h"

#define U_REF_MV    5000U

/* Jeden pomiar: trzy bajty przy stale aktywnej linii wyboru */
static uint16_t mcp3008_czytaj(uint8_t kanal)
{
    uint8_t nad[3], odb[3];

    nad[0] = MCP3008_START;
    nad[1] = mcp3008_polecenie(kanal);
    nad[2] = 0x00;                      /* bez znaczenia: chodzi o osiem taktów zegara */
    SPI_WYBIERZ();
    spi_blok(nad, odb, 3);
    SPI_ZWOLNIJ();                      /* koniec wymiany; układ jest gotowy na następną */
    return mcp3008_wynik(odb[1], odb[2]);
}

int main(void)
{
    uint8_t kanal;
    uint16_t kod;

    start_init();
    spi_init();
    for (kanal = 0; kanal < 4; kanal++) {
        kod = mcp3008_czytaj(kanal);
        wyslij_tekst("kanal ");
        wyslij_znak((char)('0' + kanal));
        wyslij_tekst(": kod ");
        wyslij_liczbe(kod);
        wyslij_tekst(", ");
        wyslij_liczbe(kod_na_mv(kod, U_REF_MV));
        wyslij_tekst(" mV\r\n");
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
