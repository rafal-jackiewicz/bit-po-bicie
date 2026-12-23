/* Rozdział 48.6: tekst na liczbę z kontrolą przepełnienia. Wydruki do rozdziału. */
#include <stdint.h>
#include "start.h"
#include "tekst.h"

static char t[16];
static const uint8_t dwa_miejsca = 2U;      /* stały argument przez zmienną: SDCC (-> 45.9) */

static void odstep(void) { wyslij_tekst("  "); }
static void wiersz(void) { wyslij_tekst("\r\n"); }

static void napis(const char *s)            /* napis w cudzysłowie, żeby było widać spacje */
{
    wyslij_tekst("\"");
    wyslij_tekst(s);
    wyslij_tekst("\"");
}

static void ocena(uint8_t kod)
{
    static const char *const nazwy[4] = { "dobry", "pusty", "zly znak", "poza zakresem" };

    wyslij_tekst(nazwy[kod & 3U]);
}

/* Zamiana bez kontroli: tak liczy pętla, która tylko mnoży i dodaje. */
static uint16_t bez_kontroli(const char *s)
{
    uint16_t x = 0;

    while (*s >= '0' && *s <= '9') {
        x = (uint16_t)(x * 10U + (uint8_t)(*s++ - '0'));
    }
    return x;
}

int main(void)
{
    static const char *const bez_znaku[10] = { "0", "007", "65535", "65536", "70000", "99999",
                                               "123456", "12a", " 12", "" };
    static const char *const ze_znakiem[7] = { "-32768", "-32769", "32767", "32768", "+5", "-",
                                               "--5" };
    static const char *const szesnastkowe[5] = { "ff", "BEEF", "0001F", "1FFFF", "12G" };
    static const char *const z_przecinkiem[9] = { "12,5", "12.5", "-0,07", "3", ",5", "1,234",
                                                  "1,2,3", "21474836,47", "21474836,48" };
    uint16_t u;
    int16_t s;
    int32_t d;
    uint8_t i, kod;

    start_init();
    wyslij_tekst("tekst_na_u16; kolumny: napis, ocena, wynik, wynik petli bez kontroli\r\n");
    for (i = 0; i < 10U; i++) {
        u = 0;
        kod = tekst_na_u16(bez_znaku[i], &u);
        odstep(); napis(bez_znaku[i]);
        odstep(); ocena(kod);
        odstep();
        if (kod == TN_DOBRY) {
            (void)u16_na_tekst(u, t); wyslij_tekst(t);
        } else {
            wyslij_tekst("-");
        }
        odstep(); (void)u16_na_tekst(bez_kontroli(bez_znaku[i]), t); wyslij_tekst(t);
        wiersz();
    }
    wyslij_tekst("tekst_na_i16; kolumny: napis, ocena, wynik\r\n");
    for (i = 0; i < 7U; i++) {
        s = 0;
        kod = tekst_na_i16(ze_znakiem[i], &s);
        odstep(); napis(ze_znakiem[i]);
        odstep(); ocena(kod);
        odstep();
        if (kod == TN_DOBRY) {
            (void)i16_na_tekst(s, t); wyslij_tekst(t);
        } else {
            wyslij_tekst("-");
        }
        wiersz();
    }
    wyslij_tekst("hex_na_u16; kolumny: napis, ocena, wynik dziesietnie\r\n");
    for (i = 0; i < 5U; i++) {
        u = 0;
        kod = hex_na_u16(szesnastkowe[i], &u);
        odstep(); napis(szesnastkowe[i]);
        odstep(); ocena(kod);
        odstep();
        if (kod == TN_DOBRY) {
            (void)u16_na_tekst(u, t); wyslij_tekst(t);
        } else {
            wyslij_tekst("-");
        }
        wiersz();
    }
    wyslij_tekst("tekst_na_dziesietne, 2 miejsca; kolumny: napis, ocena, liczba calkowita\r\n");
    for (i = 0; i < 9U; i++) {
        d = 0;
        kod = tekst_na_dziesietne(z_przecinkiem[i], dwa_miejsca, &d);
        odstep(); napis(z_przecinkiem[i]);
        odstep(); ocena(kod);
        odstep();
        if (kod == TN_DOBRY) {
            (void)i32_na_tekst(d, t); wyslij_tekst(t);
        } else {
            wyslij_tekst("-");
        }
        wiersz();
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
