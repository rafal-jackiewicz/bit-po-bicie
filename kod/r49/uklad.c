/* Rozdział 49.8: sześć automatów w jednej pętli głównej. Przerwanie co 1 ms liczy czas,
   odbiera znaki (tu: z przygotowanego scenariusza zamiast z UART-u) i próbkuje enkoder.
   Pętla główna dla każdej milisekundy wykonuje po jednym kroku każdego automatu.
   Scenariusz biegnie dwa razy: raz poprawnie, raz z automatem diody, który czeka w pętli.
   Czasy są skrócone, żeby cała próba trwała 1,5 s: "sekunda" automatu schodowego to 20 ms,
   a długie naciśnięcie to 100 ms. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "sekcja.h"
#include "tyk.h"
#include "bufor.h"
#include "czas.h"
#define PRZYCISK_DLUGO  100U
#include "schody.h"
#include "zbocza.h"
#include "przycisk.h"
#include "enkoder.h"
#include "model_enk.h"
#include "odbiornik.h"

#define SEKUNDA_MS      20U
#define KONIEC_MS       1500U
#define PROBKA_MS       5U          /* przycisk próbkujemy co 5 ms (-> 28.11) */
#define DIODA_MS        250U
#define CZEKANIE_MS     100U        /* tyle czeka zły wariant automatu diody */

/* ============ świat zewnętrzny: wszystko, co dzieje się w przerwaniu ====================== */
static volatile uint8_t tyki;       /* licznik przerwań; jeden bajt: odczyt atomowy (-> 17.3) */
static volatile uint8_t zgubione;   /* znaki, które nie zmieściły się w buforze */
static bufor_t odebrane;            /* znaki od przerwania do pętli głównej (-> 17.7) */
static enkoder_t enk;               /* pisze przerwanie; pętla czyta w sekcji krytycznej */

static uint16_t sw_czas;            /* czas scenariusza w milisekundach */
static const char *sw_ramka;        /* następny znak nadawanej ramki albo wskaźnik pusty */
static model_enk_t sw_model;
static uint8_t sw_probki[MODEL_PROBEK], sw_ile, sw_nr;
static const uint8_t z_drganiami = 1U;      /* stały argument przez zmienną (-> 45.9) */

static const char RAMKA_A[] = "$GPZDA,141644.00,22,03,2002,00,00*67\r\n";
static const char RAMKA_B[] = "$GPGLL,,,,,,W,N*64\r\n";                  /* zła suma */
static const char RAMKA_C[] = "$GPGLL,,,,,124924.00,V,N*42\r\n";

void tyk_przerwanie(void)           /* wykonuje się w przerwaniu, co 1 ms */
{
    int8_t kier = 0;

    tyki++;
    sw_czas++;
    /* --- "UART": jeden znak na milisekundę, jak przy 9600 b/s (-> 33.2) --- */
    if (sw_czas == 120U) {
        sw_ramka = RAMKA_A;
    } else if (sw_czas == 420U) {
        sw_ramka = RAMKA_B;
    } else if (sw_czas == 1020U) {
        sw_ramka = RAMKA_C;
    }
    if (sw_ramka != 0 && *sw_ramka != '\0') {
        if (!bufor_wstaw(&odebrane, (uint8_t)*sw_ramka)) {
            zgubione++;
        }
        sw_ramka++;
    }
    /* --- enkoder: zmiana stanu co 8 ms, każda próbka z osobnego przerwania --- */
    if (sw_nr < sw_ile) {
        (void)enkoder_probka(&enk, sw_probki[sw_nr++]);
    } else if ((sw_czas & 7U) == 0U) {
        if (sw_czas >= 200U && sw_czas < 392U) {
            kier = 1;                           /* 24 zmiany w przód */
        } else if (sw_czas >= 1100U && sw_czas < 1164U) {
            kier = -1;                          /* 8 zmian w tył */
        }
        if (kier != 0) {
            sw_ile = model_enk_zmiana(&sw_model, kier, z_drganiami, sw_probki);
            sw_nr = 0;
        }
    }
}

/* Stan pinu przycisku w chwili t: trzy naciśnięcia, każde zaczyna się drganiami styków. */
static uint8_t przycisk_pin(uint16_t t)
{
    static const uint16_t od[3] = { 50U, 520U, 1200U }, az[3] = { 90U, 560U, 1350U };
    uint8_t i;

    for (i = 0; i < 3U; i++) {
        if (t >= od[i] && t < az[i]) {
            return (uint8_t)(((uint16_t)(t - od[i]) >= 4U) || (((t - od[i]) & 1U) == 0U));
        }
    }
    return 0;
}

/* ============ dziennik zdarzeń: wypisujemy go dopiero po próbie ============================ */
enum { DZ_KROTKIE, DZ_DLUGIE, DZ_LAMPA, DZ_RAMKA, DZ_ODRZUCONA, DZ_POKRETLO };

typedef struct {
    uint16_t t;
    uint8_t co;
    int8_t arg;
} wpis_t;

#define DZIENNIK_MAX 32U
static wpis_t dziennik[DZIENNIK_MAX];
static uint8_t wpisow;
static char nazwy_ramek[4][6];      /* pięć pierwszych znaków każdej dobrej ramki */

/* ============ automaty pętli głównej ======================================================= */
static uint16_t czas;               /* milisekundy obsłużone przez pętlę główną */
static uint8_t obsluzone;           /* stan licznika tyki, do którego pętla doszła */
static uint8_t z_czekaniem;         /* 1 = zły wariant automatu diody */

static filtr8_t filtr;
static przycisk_t przycisk;
static schody_t schody;
static odbiornik_t odbiornik;
static timer_prog_t timer_diody;
static uint8_t dioda, migniec, dzielnik_probki, dzielnik_sekundy;
static uint8_t krotkich, dlugich, ramek, odrzuconych;
static int8_t pokretlo;

static void zapisz(uint8_t co, int8_t arg)
{
    if (wpisow < DZIENNIK_MAX) {
        dziennik[wpisow].t = czas;
        dziennik[wpisow].co = co;
        dziennik[wpisow].arg = arg;
        wpisow++;
    }
}

static void do_schodow(uint8_t zdarzenie)
{
    uint8_t przed = schody.stan;

    schody_zdarzenie(&schody, zdarzenie);
    if (schody.stan != przed) {
        zapisz(DZ_LAMPA, (int8_t)schody.stan);
    }
}

/* Prawdziwy czas w chwili odczytu pinu: czas pętli plus tyknięcia jeszcze nieobsłużone. */
static uint16_t czas_teraz(void)
{
    return (uint16_t)(czas + (uint8_t)(tyki - obsluzone));
}

static void automat_przycisku(void)
{
    uint8_t w;

    if (++dzielnik_probki >= PROBKA_MS) {
        dzielnik_probki = 0;
        (void)filtr8(&filtr, przycisk_pin(czas_teraz()));
    }
    w = przycisk_krok(&przycisk, (uint8_t)(filtr.stan & 1U));
    if (w == PR_KROTKIE) {
        krotkich++;
        zapisz(DZ_KROTKIE, 0);
        do_schodow(ZD_KROTKIE);
    } else if (w == PR_DLUGIE) {
        dlugich++;
        zapisz(DZ_DLUGIE, 0);
        do_schodow(ZD_DLUGIE);
    }
}

static void automat_schodow(void)
{
    uint8_t przed = schody.stan;

    if (++dzielnik_sekundy >= SEKUNDA_MS) {
        dzielnik_sekundy = 0;
        schody_sekunda(&schody);
        if (schody.stan != przed) {
            zapisz(DZ_LAMPA, (int8_t)schody.stan);
        }
    }
}

static void automat_odbiornika(void)
{
    uint8_t z, w, i;

    while (bufor_pobierz(&odebrane, &z)) {
        w = odbiornik_znak(&odbiornik, (char)z);
        if (w == ODB_RAMKA) {
            for (i = 0; i < 5U; i++) {
                nazwy_ramek[ramek & 3U][i] = odbiornik.tresc[i];
            }
            zapisz(DZ_RAMKA, (int8_t)(ramek & 3U));
            ramek++;
        } else if (w != ODB_NIC && w != ODB_SMIEC) {
            odrzuconych++;
            zapisz(DZ_ODRZUCONA, (int8_t)w);
        }
    }
    w = odbiornik_tyk(&odbiornik);
    if (w != ODB_NIC) {
        odrzuconych++;
        zapisz(DZ_ODRZUCONA, (int8_t)w);
    }
}

static void automat_pokretla(void)
{
    sekcja_t s;
    int8_t k;

    SEKCJA_START(s);                /* struktura zmieniana w przerwaniu (-> 17.6) */
    k = enkoder_kroki(&enk);
    SEKCJA_KONIEC(s);
    if (k != 0) {
        pokretlo = (int8_t)(pokretlo + k);
        if (!z_czekaniem) {
            zapisz(DZ_POKRETLO, k);
        }
    }
}

static void automat_diody(void)
{
    uint8_t start;

    if (timer_minal(&timer_diody, czas)) {      /* timer programowy (-> 16.7) */
        dioda ^= 1U;
        migniec++;
        if (z_czekaniem) {                      /* TAK NIE WOLNO: czekanie wewnątrz automatu */
            start = tyki;
            while ((uint8_t)(tyki - start) < CZEKANIE_MS) {
            }
        }
    }
}

static void krok_ms(void)           /* jeden krok każdego automatu; żaden nie czeka */
{
    automat_przycisku();
    automat_schodow();
    automat_odbiornika();
    automat_pokretla();
    automat_diody();
}

/* ============ próba ======================================================================== */
static void proba(uint8_t wariant)
{
    sekcja_t s;

    SEKCJA_START(s);                /* świat i automaty od zera, bez przerwania w połowie */
    sw_czas = 0;
    sw_ramka = 0;
    sw_ile = 0;
    sw_nr = 0;
    model_enk_init(&sw_model);
    enkoder_init(&enk, model_enk_stan(&sw_model));
    bufor_init(&odebrane);
    zgubione = 0;
    obsluzone = tyki;
    SEKCJA_KONIEC(s);
    z_czekaniem = wariant;
    czas = 0;
    wpisow = 0;
    filtr8_init(&filtr, 0);
    przycisk_init(&przycisk);
    schody_init(&schody);
    odbiornik_init(&odbiornik);
    timer_ustaw(&timer_diody, 0, DIODA_MS);
    dioda = 0;
    migniec = 0;
    dzielnik_probki = 0;
    dzielnik_sekundy = 0;
    krotkich = 0;
    dlugich = 0;
    ramek = 0;
    odrzuconych = 0;
    pokretlo = 0;

    while (czas < KONIEC_MS) {
        while (obsluzone != tyki) {             /* nadrabiamy każde tyknięcie po kolei */
            obsluzone++;
            czas++;
            krok_ms();
        }
    }
}

static const char *const STANY[ST_LICZBA] = { "WYLACZONE", "SWIECI", "OSTRZEGA", "STALE" };
static const char *const ODRZUCENIA[6] = { "", "", "zla suma", "zly znak", "za dluga",
                                           "przerwana" };

static void wypisz_dziennik(void)
{
    uint8_t i;
    int8_t a;

    for (i = 0; i < wpisow; i++) {
        a = dziennik[i].arg;
        wyslij_tekst("  ");
        if (dziennik[i].t < 1000U) {
            wyslij_znak(' ');
        }
        if (dziennik[i].t < 100U) {
            wyslij_znak(' ');
        }
        wyslij_liczbe(dziennik[i].t);
        wyslij_tekst("  ");
        switch (dziennik[i].co) {
        case DZ_KROTKIE:
            wyslij_tekst("przycisk: nacisniecie krotkie");
            break;
        case DZ_DLUGIE:
            wyslij_tekst("przycisk: nacisniecie dlugie");
            break;
        case DZ_LAMPA:
            wyslij_tekst("schody: ");
            wyslij_tekst(STANY[(uint8_t)a]);
            break;
        case DZ_RAMKA:
            wyslij_tekst("odbiornik: ramka ");
            wyslij_tekst(nazwy_ramek[(uint8_t)a]);
            break;
        case DZ_ODRZUCONA:
            wyslij_tekst("odbiornik: ");
            wyslij_tekst(ODRZUCENIA[(uint8_t)a]);
            break;
        default:
            wyslij_tekst("pokretlo: ");
            wyslij_znak((char)((a < 0) ? '-' : '+'));
            wyslij_liczbe((uint8_t)((a < 0) ? -a : a));
            break;
        }
        nowy_wiersz();
    }
}

static void podsumowanie(void)
{
    wyslij_tekst("  nacisniecia krotkie");
    liczba(krotkich);
    wyslij_tekst(", dlugie");
    liczba(dlugich);
    wyslij_tekst("; ramki dobre");
    liczba(ramek);
    wyslij_tekst(", odrzucone");
    liczba(odrzuconych);
    wyslij_tekst("; znaki zgubione");
    liczba(zgubione);
    wyslij_tekst("\r\n  kroki pokretla  ");
    wyslij_znak((char)((pokretlo < 0) ? '-' : '+'));
    wyslij_liczbe((uint8_t)((pokretlo < 0) ? -pokretlo : pokretlo));
    wyslij_tekst("; zmiany diody");
    liczba(migniec);
    wyslij_tekst("; stan schodow na koncu: ");
    wyslij_tekst(STANY[schody.stan]);
    nowy_wiersz();
}

int main(void)
{
    start_init();
    tyk_init();
    PRZERWANIA_WLACZ();
    proba(0);
    wyslij_tekst("automaty bez czekania; kolumny: czas [ms], zdarzenie\r\n");
    wypisz_dziennik();
    podsumowanie();
    proba(1);
    wyslij_tekst("automat diody czeka 100 ms w petli\r\n");
    wypisz_dziennik();
    podsumowanie();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
