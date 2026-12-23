/* Rozdział 49.7: wydruki do tekstu. Automat odbiornika ramek NMEA dostaje strumienie
   znaków: poprawne ramki, śmieci, ramki urwane i przekłamane. Przykłady ramek pochodzą
   z dokumentacji odbiornika GPS u-blox 6. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "odbiornik.h"

static odbiornik_t odb;
static const char *const WYNIKI[7] = { "nic", "RAMKA", "zla suma", "zly znak", "za dluga",
                                       "przerwana", "smiec" };

/* Podaje automatowi napis znak po znaku; wypisuje każdy wynik inny niż "nic"
   razem z numerem znaku, przy którym wystąpił. Znaki poza ramką tylko zlicza. */
static void podaj(const char *s)
{
    uint8_t i, w, smieci = 0;

    for (i = 0; s[i] != '\0'; i++) {
        w = odbiornik_znak(&odb, s[i]);
        if (w == ODB_SMIEC) {
            smieci++;
        } else if (w != ODB_NIC) {
            wyslij_tekst("    znak");
            liczba(i);
            wyslij_tekst(": ");
            wyslij_tekst(WYNIKI[w]);
            if (w == ODB_RAMKA) {
                wyslij_tekst(" [");
                wyslij_tekst(odb.tresc);
                wyslij_tekst("]");
            }
            nowy_wiersz();
        }
    }
    if (smieci != 0U) {
        wyslij_tekst("    znaki poza ramka:");
        liczba(smieci);
        nowy_wiersz();
    }
}

static void pole(const char *opis, uint8_t numer)
{
    char p[12];

    wyslij_tekst(opis);
    if (odb_pole(odb.tresc, numer, p, sizeof p) != 0xFFU) {
        wyslij_tekst(p);
    } else {
        wyslij_tekst("?");
    }
}

static void proba(const char *opis, const char *strumien)
{
    wyslij_tekst("  ");
    wyslij_tekst(opis);
    nowy_wiersz();
    podaj(strumien);
}

int main(void)
{
    uint8_t i, w = ODB_NIC;

    start_init();
    odbiornik_init(&odb);
    wyslij_tekst("ramki z dokumentacji\r\n");
    podaj("$GPZDA,141644.00,22,03,2002,00,00*67\r\n");
    wyslij_tekst("    nazwa GPZDA:");
    liczba(odb_nazwa(odb.tresc, "GPZDA"));
    pole(", dzien ", 2);
    pole(", miesiac ", 3);
    pole(", rok ", 4);
    nowy_wiersz();
    podaj("$GPGGA,092725.00,4717.11399,N,00833.91590,E,1,8,1.01,499.6,M,48.0,M,,0*5B\r\n");
    pole("    czas ", 1);
    pole(", satelitow ", 7);
    pole(", wysokosc ", 9);
    pole(", pole 13 [", 13);
    wyslij_tekst("]");
    nowy_wiersz();

    wyslij_tekst("strumienie z klopotami\r\n");
    proba("smieci przed ramka", "x7\r\n$GPGLL,,,,,,V,N*64\r\n");
    proba("ramka urwana, zaraz po niej nastepna", "$GPGLL,,,$GPGLL,,,,,,V,N*64\r\n");
    proba("zmieniony znak tresci (V na W)", "$GPGLL,,,,,,W,N*64\r\n");
    proba("mala litera w sumie", "$GPGLL,,,,,124924.00,V,N*4a\r\n");
    proba("brak znaku LF", "$GPGLL,,,,,,V,N*64\r$GPGLL,,,,,,V,N*64\r\n");
    proba("tresc dluzsza niz 80 znakow",
          "$0123456789012345678901234567890123456789012345678901234567890123456789"
          "01234567890123456789*00\r\n");

    wyslij_tekst("  cisza w srodku ramki\r\n");
    podaj("$GPGLL,,,");
    for (i = 0; i < 60U && w == ODB_NIC; i++) {
        w = odbiornik_tyk(&odb);
    }
    wyslij_tekst("    po");
    liczba(i);
    wyslij_tekst(" ms: ");
    wyslij_tekst(WYNIKI[w]);
    nowy_wiersz();
    podaj("$GPGLL,,,,,,V,N*64\r\n");

    wyslij_tekst("slabosci sumy XOR\r\n");
    proba("dwa bledy w tej samej kolumnie bitow (22,03 -> 23,02)",
          "$GPZDA,141644.00,23,02,2002,00,00*67\r\n");
    proba("jeden bit: przecinek (0x2C) zamieniony na $ (0x24)",
          "$GPDTM,999,CH95,0.08,N$0.07,E,-47.7,W84*1C\r\n");
    wyslij_tekst("    nazwa GPDTM:");
    liczba(odb_nazwa(odb.tresc, "GPDTM"));
    nowy_wiersz();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
