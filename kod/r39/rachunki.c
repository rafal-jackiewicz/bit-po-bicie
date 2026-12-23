/* Rozdział 39: rachunki bez sprzętu – model pamięci Flash, trwałość, dziennik rekordów,
   zanik zasilania w trakcie zapisu. Wydruk przez UART zestawu. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "trwalosc.h"
#include "rekordy.h"

static void pokaz(const char *opis, uint32_t x)
{
    wyslij_tekst(opis);
    wyslij_liczbe(x);
}

static void pokaz_hex(const char *opis, uint8_t x)
{
    static const char cyfry[] = "0123456789ABCDEF";

    wyslij_tekst(opis);
    wyslij_znak(cyfry[x >> 4]);
    wyslij_znak(cyfry[x & 0x0F]);
}

static void pokaz_strony(void)          /* zawartość modelu: 8 miejsc, z każdego numer rekordu */
{
    uint8_t m, r[REK_ROZMIAR];

    for (m = 0; m < REK_LICZBA; m++) {
        if (m == REK_NA_STRONE) {
            wyslij_tekst(" |");
        }
        if (rek_puste(m)) {
            wyslij_tekst("  --");
        } else if (rek_czytaj(m, r)) {
            pokaz(r[0] < 10 ? "   " : "  ", r[0]);
        } else {
            wyslij_tekst("  ??");
        }
    }
}

static void bity(void)
{
    wyslij_tekst("model: programowanie zeruje bity, kasowanie je ustawia\r\n");
    model_init();
    pokaz_hex("  po skasowaniu ", model_czytaj(0));
    model_programuj(0, 0xA5);
    pokaz_hex(", po zapisie A5: ", model_czytaj(0));
    model_programuj(0, 0x0F);
    pokaz_hex(", po zapisie 0F: ", model_czytaj(0));
    model_programuj(0, 0xFF);
    pokaz_hex(", po zapisie FF: ", model_czytaj(0));
    model_kasuj(0);
    pokaz_hex(", po skasowaniu ", model_czytaj(0));
    wyslij_tekst("\r\n");
}

static void trwalosc(void)
{
    static const uint32_t na_dobe[] = { 24, 1440, 86400 };
    uint16_t miejsc = miejsc_w_dzienniku(2, 512, 8);
    uint8_t i;

    wyslij_tekst("czas zycia w dniach: zapis co godzine, co minute, co sekunde\r\n");
    wyslij_tekst("  Flash 10 000 cykli, stale miejsce:      ");
    for (i = 0; i < 3; i++) {
        pokaz("  ", zycie_dni(10000, 1, na_dobe[i]));
    }
    wyslij_tekst("\r\n  EEPROM 100 000 cykli, stale miejsce:    ");
    for (i = 0; i < 3; i++) {
        pokaz("  ", zycie_dni(100000, 1, na_dobe[i]));
    }
    pokaz("\r\n  Flash 10 000 cykli, dziennik ", miejsc);
    wyslij_tekst(" miejsc:");
    for (i = 0; i < 3; i++) {
        pokaz("  ", zycie_dni(10000, miejsc, na_dobe[i]));
    }
    wyslij_tekst("\r\n");
}

static void dziennik(void)
{
    dziennik_t d;
    uint8_t dane[REK_DANE];
    uint8_t n;

    wyslij_tekst("dziennik: 2 strony po 4 miejsca; w miejscach numery rekordow\r\n");
    model_init();
    rek_szukaj(&d, dane);
    for (n = 1; n <= 13; n++) {
        dane[0] = n;
        dane[1] = dane[2] = dane[3] = 0;
        rek_zapisz(&d, dane);
        if (n <= 5 || n >= 8) {
            pokaz(n < 10 ? "  zapis  " : "  zapis ", n);
            wyslij_znak(':');
            pokaz_strony();
            pokaz("   kasowan: ", model_kasowan[0]);
            pokaz(" i ", model_kasowan[1]);
            wyslij_tekst("\r\n");
        }
    }
    rek_szukaj(&d, dane);               /* jak po włączeniu zasilania */
    pokaz("  po restarcie: miejsce ", d.miejsce);
    pokaz(", numer ", d.numer);
    pokaz(", dane ", dane[0]);
    wyslij_tekst("\r\n");
}

/* Zapis naiwny: jedno stałe miejsce. Skasuj stronę i wpisz nowy rekord. */
static void zapis_naiwny(uint8_t wartosc)
{
    uint8_t r[REK_ROZMIAR];
    uint16_t crc;
    uint8_t i;

    r[0] = r[1] = 0;
    r[2] = wartosc;
    r[3] = r[4] = r[5] = 0;
    crc = crc16(r, 6);
    r[6] = (uint8_t)crc;
    r[7] = (uint8_t)(crc >> 8);
    model_kasuj(0);
    for (i = 0; i < REK_ROZMIAR; i++) {
        model_programuj(i, r[i]);
    }
}

/* Zanik zasilania po k operacjach, dla każdego k. Co program znajdzie po restarcie? */
static void awarie(void)
{
    uint8_t sposob, k;

    wyslij_tekst("zanik zasilania w trakcie zapisu wartosci 2 (stara: 1), po k operacjach\r\n");
    for (sposob = 0; sposob < 2; sposob++) {
        uint8_t stara = 0, nowa = 0, zadna = 0;

        wyslij_tekst(sposob ? "  dziennik:      " : "  stale miejsce: ");
        for (k = 0; k <= 9; k++) {
            dziennik_t d;
            uint8_t dane[REK_DANE];
            uint8_t r[REK_ROZMIAR];
            uint8_t wynik;

            dane[1] = dane[2] = dane[3] = 0;
            model_init();
            if (sposob) {
                rek_szukaj(&d, dane);
                for (wynik = 0; wynik < 8; wynik++) {   /* osiem zapisów: obie strony pełne */
                    dane[0] = 1;
                    rek_zapisz(&d, dane);
                }
                model_budzet = k;
                dane[0] = 2;
                rek_zapisz(&d, dane);
                model_budzet = BEZ_AWARII;
                rek_szukaj(&d, dane);
                wynik = (d.miejsce == REK_BRAK) ? 0 : dane[0];
            } else {
                zapis_naiwny(1);
                model_budzet = k;
                zapis_naiwny(2);
                model_budzet = BEZ_AWARII;
                wynik = rek_czytaj(0, r) ? r[2] : 0;
            }
            wyslij_znak(' ');
            wyslij_znak(wynik == 1 ? 's' : (wynik == 2 ? 'n' : '-'));
            if (wynik == 1) {
                stara++;
            } else if (wynik == 2) {
                nowa++;
            } else {
                zadna++;
            }
        }
        pokaz("   stara ", stara);
        pokaz(", nowa ", nowa);
        pokaz(", zadna ", zadna);
        wyslij_tekst("\r\n");
    }
}

static void strony(void)
{
    uint16_t adres = 0x0035;
    uint8_t zostalo = 20;

    wyslij_tekst("24C02, strona 8 bajtow: zapis 20 bajtow od adresu 53\r\n ");
    while (zostalo) {
        uint8_t ile = ile_do_konca_strony(adres, zostalo, 8);

        pokaz("  ", ile);
        pokaz(" od ", adres);
        adres = (uint16_t)(adres + ile);
        zostalo = (uint8_t)(zostalo - ile);
    }
    wyslij_tekst("\r\n");
}

int main(void)
{
    start_init();
    bity();
    trwalosc();
    dziennik();
    awarie();
    strony();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
