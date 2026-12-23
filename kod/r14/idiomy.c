/* Rozdział 14: idiomy bitowe na linijce diod.
   Program bierze kolejne bajty i pokazuje, co robi z nimi każdy idiom.
   Na diodach: najpierw sam bajt, potem jego najmłodsza jedynka, potem bajt odwrócony. */
#include "start.h"
#include "idiomy.h"

static void wyslij_bity(uint8_t x)
{
    uint8_t i = 8;
    while (i > 0) {
        i--;
        wyslij_znak(((x >> i) & 1) ? '1' : '0');
    }
}

static void wyslij_hex(uint32_t x, uint8_t cyfr)
{
    static const char cyfry[] = "0123456789ABCDEF";
    while (cyfr > 0) {
        cyfr--;
        wyslij_znak(cyfry[(x >> (4 * cyfr)) & 0x0F]);
    }
}

static void pole(const char *opis, uint8_t x)       /* opis i bajt dwójkowo */
{
    wyslij_tekst(opis);
    wyslij_bity(x);
}

static void liczba(const char *opis, uint8_t x)     /* opis i liczba od 0 do 99 */
{
    wyslij_tekst(opis);
    if (x >= 10) {
        wyslij_znak((char)('0' + x / 10));
    }
    wyslij_znak((char)('0' + x % 10));
}

static uint8_t zgodne(uint8_t x)                    /* czy wszystkie wersje dają ten sam wynik */
{
    uint8_t j = jedynki_rownolegle(x), o = odwroc_rownolegle(x);

    return (uint8_t)(jedynki_petla(x) == j && jedynki_kernighan(x) == j && jedynki_tablica(x) == j
                     && odwroc_petla(x) == o && odwroc_tablica(x) == o
                     && log2_petla(x) == log2_polowienie(x));
}

static const uint8_t PROBKI[] = { 0x58, 0x01, 0x80, 0xC5, 0xFF, 0x00 };

static volatile uint16_t minus5 = (uint16_t)-5;
static volatile uint32_t slowo = 0x12345678UL, tekst = 0x41004243UL;

int main(void)
{
    uint8_t i, x, a, b;

    start_init();

    while (1) {
        for (i = 0; i < sizeof PROBKI; i++) {
            x = PROBKI[i];

            pokaz_bajt(x);
            pole("x ", x);
            pole("  izoluj ", izoluj_najmlodszy(x));
            pole("  zeruj ", zeruj_najmlodszy(x));
            pole("  ponizej ", maska_ponizej(x));
            pole("  odwroc ", odwroc_rownolegle(x));
            pole("  rotl3 ", rotl8(x, 3));
            liczba("  jedynek ", jedynki_rownolegle(x));
            liczba("  log2 ", log2_polowienie(x));
            liczba("  potega2 ", czy_potega2(x));
            liczba("  zgodne ", zgodne(x));
            wyslij_tekst("\r\n");
            czekaj_ms(700);
            pokaz_bajt(izoluj_najmlodszy(x));
            czekaj_ms(700);
            pokaz_bajt(odwroc_rownolegle(x));
            czekaj_ms(700);
        }

        wyslij_tekst("zamien_bajty32(12345678) = ");
        wyslij_hex(zamien_bajty32(slowo), 8);
        wyslij_tekst("\r\njedynki32(12345678) = ");
        wyslij_hex(jedynki32(slowo), 2);
        wyslij_tekst("\r\nzamien_bajty16(1234) = ");
        wyslij_hex(zamien_bajty16((uint16_t)(slowo >> 16)), 4);
        wyslij_tekst("\r\nminimum_bez_skoku(FFFB, 0064) = ");
        wyslij_hex(minimum_bez_skoku(minus5, 100), 4);
        wyslij_tekst("\r\nrotl32(12345678, 8) = ");
        wyslij_hex(rotl32(slowo, 8), 8);
        wyslij_tekst("\r\nmodul_bez_skoku(-5) = ");
        wyslij_hex(modul_bez_skoku((int16_t)minus5), 4);
        wyslij_tekst("\r\nw_gore_do_potegi2(100) = ");
        wyslij_hex(w_gore_do_potegi2(100), 4);
        wyslij_tekst("\r\nma_bajt_zerowy(41004243) = ");
        wyslij_hex(ma_bajt_zerowy(tekst), 1);
        wyslij_tekst("\r\ndodaj_bajtami(12345678, 01FF01FF) = ");
        wyslij_hex(dodaj_bajtami(slowo, 0x01FF01FFUL), 8);

        a = 0x12;
        b = 0x34;
        zamien_xor(&a, &b);
        wyslij_tekst("\r\nzamien_xor(12, 34): ");
        wyslij_hex(a, 2);
        wyslij_znak(' ');
        wyslij_hex(b, 2);
        zamien_xor(&a, &a);                         /* ta sama zmienna po obu stronach */
        wyslij_tekst("\r\nzamien_xor(a, a): ");
        wyslij_hex(a, 2);
        wyslij_tekst("\r\n\r\n");
        czekaj_ms(1500);
    }
}
