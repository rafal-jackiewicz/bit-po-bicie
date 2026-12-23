/* Rozdział 13: pola bitowe w rejestrze.
   Zmienna "rejestr" udaje 8-bitowy rejestr konfiguracyjny przetwornika z trzema polami:
       bity 7..6  TRYB       (2 bity)
       bity 5..3  PRESKALER  (3 bity)
       bity 2..0  KANAL      (3 bity)
   Program zapisuje i odczytuje pola maskami, a potem robi to samo strukturą z polami bitowymi
   i porównuje oba sposoby. Rejestr jest pokazywany na diodach. */
#include "start.h"

/* --- opis pól: pozycja i maska ----------------------------------------------------------- */

#define KANAL_Pos       0U
#define KANAL_Msk       (0x07U << KANAL_Pos)
#define PRESKALER_Pos   3U
#define PRESKALER_Msk   (0x07U << PRESKALER_Pos)
#define TRYB_Pos        6U
#define TRYB_Msk        (0x03U << TRYB_Pos)

enum tryb { TRYB_WYLACZONY = 0, TRYB_POJEDYNCZY = 1, TRYB_CIAGLY = 2, TRYB_WYZWALANY = 3 };

/* --- odczyt i zapis pola -------------------------------------------------------------------- */

static inline uint8_t pole_odczytaj(uint8_t r, uint8_t maska, uint8_t poz)
{
    return (uint8_t)((r & maska) >> poz);
}

static inline uint8_t pole_zapisz(uint8_t r, uint8_t maska, uint8_t poz, uint8_t wartosc)
{
    return (uint8_t)((r & (uint8_t)~maska) | ((uint8_t)(wartosc << poz) & maska));
}

/* --- to samo jako struktura z polami bitowymi ------------------------------------------------ */

struct konfiguracja {
    uint8_t kanal     : 3;
    uint8_t preskaler : 3;
    uint8_t tryb      : 2;
};

union rejestr_pol {
    uint8_t bajt;
    struct konfiguracja pola;
};

#ifndef __XC8                                       /* XC8 nie obsługuje pól ze znakiem */
struct ze_znakiem {
    int8_t  maly : 3;                               /* pole 3-bitowe ze znakiem: od -4 do 3 */
};
#endif

struct szeroka {                                    /* pola zadeklarowane typem unsigned int */
    unsigned int a : 3;
    unsigned int b : 3;
    unsigned int c : 2;
};

/* --- wypisywanie ------------------------------------------------------------------------------ */

static void wyslij_hex(uint8_t x)
{
    static const char cyfry[] = "0123456789ABCDEF";
    wyslij_znak(cyfry[x >> 4]);
    wyslij_znak(cyfry[x & 0x0F]);
}

static void wyslij_bity(uint8_t x)
{
    uint8_t i = 8;
    while (i > 0) {
        i--;
        wyslij_znak(((x >> i) & 1) ? '1' : '0');
        if (i == 6 || i == 3) {
            wyslij_znak(' ');                       /* odstęp na granicy pól */
        }
    }
}

static void krok(const char *opis, uint8_t r)
{
    pokaz_bajt(r);
    wyslij_tekst(opis);
    wyslij_bity(r);
    wyslij_tekst("  = 0x");
    wyslij_hex(r);
    wyslij_tekst("\r\n");
    czekaj_ms(1000);
}

static void liczba(const char *opis, int8_t x)      /* liczba od -9 do 9 */
{
    uint8_t modul = (uint8_t)x;

    wyslij_tekst(opis);
    if (x < 0) {
        wyslij_znak('-');
        modul = (uint8_t)(0U - modul);
    }
    wyslij_znak((char)('0' + modul));
    wyslij_tekst("\r\n");
}

static volatile uint8_t rejestr;
static volatile uint8_t siedem = 7, dziesiec = 10;

int main(void)
{
    union rejestr_pol u;

    start_init();

    while (1) {
        wyslij_tekst("Maski              TR PRE KAN\r\n");
        rejestr = 0x00;
        krok("start              ", rejestr);
        rejestr = pole_zapisz(rejestr, KANAL_Msk, KANAL_Pos, 5);
        krok("KANAL = 5          ", rejestr);
        rejestr = pole_zapisz(rejestr, PRESKALER_Msk, PRESKALER_Pos, 6);
        krok("PRESKALER = 6      ", rejestr);
        rejestr = pole_zapisz(rejestr, TRYB_Msk, TRYB_Pos, TRYB_CIAGLY);
        krok("TRYB = 2           ", rejestr);
        rejestr = pole_zapisz(rejestr, PRESKALER_Msk, PRESKALER_Pos, 1);
        krok("PRESKALER = 1      ", rejestr);
        rejestr = pole_zapisz(rejestr, KANAL_Msk, KANAL_Pos, dziesiec);
        krok("KANAL = 10 (za duzo) ", rejestr);
        rejestr |= (uint8_t)(6U << PRESKALER_Pos);          /* błąd: pole nie zostało wyzerowane */
        krok("PRESKALER |= 6 (zle) ", rejestr);

        liczba("odczyt: KANAL = ", (int8_t)pole_odczytaj(rejestr, KANAL_Msk, KANAL_Pos));
        liczba("odczyt: PRESKALER = ",
               (int8_t)pole_odczytaj(rejestr, PRESKALER_Msk, PRESKALER_Pos));
        liczba("odczyt: TRYB = ", (int8_t)pole_odczytaj(rejestr, TRYB_Msk, TRYB_Pos));

        rejestr = (uint8_t)((TRYB_WYZWALANY << TRYB_Pos)
                          | (4U << PRESKALER_Pos)
                          | (2U << KANAL_Pos));
        krok("zlozony z trzech pol ", rejestr);

        wyslij_tekst("Struktura z polami bitowymi\r\n");
        u.bajt = 0x00;
        u.pola.kanal = 5;
        u.pola.preskaler = 6;
        u.pola.tryb = TRYB_CIAGLY;
        krok("kanal 5, presk. 6, tryb 2 ", u.bajt);
        u.pola.kanal = dziesiec;                            /* wartość za duża: zostają 3 bity */
        krok("kanal = 10               ", u.bajt);
        liczba("rozmiar struktury z uint8_t: ", (int8_t)sizeof(struct konfiguracja));
        liczba("rozmiar struktury z unsigned int: ", (int8_t)sizeof(struct szeroka));
        liczba("rozmiar typu enum: ", (int8_t)sizeof(enum tryb));
#ifndef __XC8
        {
            struct ze_znakiem z;
            z.maly = (int8_t)siedem;                        /* 7 w polu 3-bitowym ze znakiem */
            liczba("pole 3-bitowe ze znakiem po wpisaniu 7: ", z.maly);
        }
#else
        (void)siedem;
        wyslij_tekst("pole ze znakiem: nieobslugiwane\r\n");
#endif
        wyslij_tekst("\r\n");

        czekaj_ms(1500);
    }
}
