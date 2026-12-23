/* Rozdział 51.1–51.3: logika miernika częstotliwości, wspólna dla czterech rodzin.
   Dwie metody pracują na zmianę:
     OKRES   – przerwanie przy każdym zboczu; co 0,5 s program bierze numer i chwilę ostatniego
               zbocza i dzieli liczbę okresów przez czas ich trwania (wynik w milihercach),
     BRAMKA  – sprzętowy licznik zboczy; liczba zboczy w ciągu 1 s to wynik w hercach.
   Licznik zboczy biegnie zawsze i to on co sekundę wybiera metodę (51.2).

   miernik_zbocze() i miernik_tyk() wykonują się w przerwaniach, miernik_wynik() w pętli głównej. */
#ifndef MIERNIK_H
#define MIERNIK_H
#include <stdint.h>
#include "sekcja.h"
#include "sprzet.h"
#include "rachunek.h"

#define OKNO_MS         500U            /* metoda OKRES: wynik co pół sekundy */
#define BRAMKA_MS       1000U           /* metoda BRAMKA: bramka 1 s */
#ifndef PROG_W_GORE                     /* progi można zmienić przy kompilacji (próby) */
#define PROG_W_GORE     2000U           /* tyle zboczy w bramce: przejdź na BRAMKĘ */
#define PROG_W_DOL      1000U           /* mniej niż tyle: wróć do OKRESU */
#endif
#define LIMIT_ZBOCZY    2000U           /* tyle przerwań w jednym oknie to zadławienie */
#define CISZA_OKIEN     5U              /* tyle okien bez zbocza: brak sygnału */

#define TRYB_OKRES      0U
#define TRYB_BRAMKA     1U

typedef struct {
    uint32_t wartosc;                   /* częstotliwość */
    uint8_t wykl;                       /* WYKL_MHZ: w milihercach, WYKL_HZ: w hercach */
    uint8_t tryb;                       /* metoda, którą powstał wynik */
    uint16_t nr;                        /* numer okna 0,5 s, w którym powstał */
    uint16_t dn;                        /* OKRES: liczba okresów */
    uint32_t dt;                        /* OKRES: czas ich trwania w zliczeniach */
} wynik_t;

/* --- stan, który zmieniają przerwania --- */
static volatile uint32_t m_czas;        /* licznik czasu rozszerzony do 32 bitów */
static volatile uint32_t m_zbocza;      /* licznik zboczy rozszerzony do 32 bitów */
static volatile uint16_t m_ile;         /* OKRES: numer ostatniego zbocza */
static volatile uint32_t m_ostatni;     /* OKRES: chwila ostatniego zbocza */
static volatile uint16_t m_ile_okna;    /* numer zbocza na początku bieżącego okna */
static volatile uint8_t m_tryb;
static volatile uint8_t m_zadlawiony;   /* przerwanie zboczy wyłączyło się samo */
static uint16_t m_ms_okna, m_ms_bramki;
static uint16_t m_nr_okna;
static uint32_t m_zbocza_bramki;        /* stan licznika zboczy przy poprzedniej bramce */

/* --- migawki dla pętli głównej: zapisuje je przerwanie 1 ms --- */
static volatile uint8_t m_jest_okno, m_jest_bramka;
static volatile uint16_t m_okno_n, m_okno_nr;
static volatile uint32_t m_okno_t;
static volatile uint32_t m_bramka_n;
static volatile uint8_t m_bramka_tryb;  /* metoda, która obowiązywała w czasie tej bramki */
static volatile uint8_t m_epoka;        /* rośnie przy każdym włączeniu przerwania zboczy */
static volatile uint16_t m_epoka_n;     /* numer zbocza w chwili włączenia */

/* --- stan pętli głównej --- */
static uint8_t m_moja_epoka, m_mam_poprzedni, m_cisza;
static uint16_t m_poprz_n;
static uint32_t m_poprz_t;

static void miernik_przechwyt_wlacz(void)       /* wołana tylko z przerwania 1 ms */
{
    m_zadlawiony = 0;
    m_ile_okna = m_ile;
    m_epoka_n = m_ile;
    m_epoka++;
    sprzet_przechwyt(1);
}

static inline void miernik_init(void)
{
    m_tryb = TRYB_OKRES;
    m_moja_epoka = 0;
    m_mam_poprzedni = 0;
    m_cisza = 0;
    m_poprz_n = 0;
    sprzet_przechwyt(1);
}

/* Przerwanie przy zboczu sygnału. Dostaje 16 bitów licznika czasu zapisane przez sprzęt
   i dokłada starszą część: przechwycony stan leży najwyżej kilkanaście milisekund od m_czas,
   przed nim albo za nim, więc wystarcza różnica ze znakiem (-> 16.5). */
void miernik_zbocze(uint16_t przechwyt)
{
    uint32_t czas = m_czas;

    m_ostatni = czas + (uint32_t)(int32_t)(int16_t)(uint16_t)(przechwyt - (uint16_t)czas);
    m_ile++;
    if ((uint16_t)(m_ile - m_ile_okna) > LIMIT_ZBOCZY) {
        sprzet_przechwyt(0);            /* sygnał za szybki dla tej metody: nie dławimy procesora */
        m_zadlawiony = 1;
    }
}

/* Przerwanie 1 ms: rozszerza oba liczniki, zamyka okna i bramki, wybiera metodę. */
static inline void miernik_tyk(void)
{
    uint32_t n;

    /* liczniki 16-bitowe czytamy częściej, niż się przewijają: przyrost to różnica modulo 2^16 */
    m_czas += (uint16_t)(sprzet_licznik_czasu() - (uint16_t)m_czas);
    m_zbocza += (uint16_t)(sprzet_licznik_zboczy() - (uint16_t)m_zbocza);

    if (++m_ms_okna >= OKNO_MS) {
        m_ms_okna = 0;
        m_nr_okna++;
        m_okno_n = m_ile;               /* numer i chwila ostatniego zbocza: para spójna, */
        m_okno_t = m_ostatni;           /* bo przerwanie zbocza nie przerwie tego przerwania */
        m_okno_nr = m_nr_okna;
        m_ile_okna = m_ile;
        m_jest_okno = 1;
    }
    if (++m_ms_bramki >= BRAMKA_MS) {
        m_ms_bramki = 0;
        n = m_zbocza - m_zbocza_bramki; /* zbocza w bramce: różnica modulo 2^32 */
        m_zbocza_bramki = m_zbocza;
        m_bramka_n = n;
        m_bramka_tryb = m_tryb;
        m_jest_bramka = 1;
        if (m_tryb == TRYB_OKRES) {
            if (n >= PROG_W_GORE) {
                m_tryb = TRYB_BRAMKA;
                sprzet_przechwyt(0);
            } else if (m_zadlawiony) {
                miernik_przechwyt_wlacz();      /* seria zakłóceń minęła */
            }
        } else if (n < PROG_W_DOL) {
            m_tryb = TRYB_OKRES;
            miernik_przechwyt_wlacz();
        }
    }
}

/* Pętla główna: czy jest nowy wynik? Zwraca 1 i wypełnia *w, gdy tak. */
static inline uint8_t miernik_wynik(wynik_t *w)
{
    sekcja_t s;
    uint8_t jest_okno, jest_bramka, tryb, bramka_tryb, epoka, zadlawiony;
    uint16_t okno_n, okno_nr, epoka_n;
    uint32_t okno_t, bramka_n;

    SEKCJA_START(s);                    /* kopia w sekcji krytycznej (-> 17.6) */
    jest_okno = m_jest_okno;
    jest_bramka = m_jest_bramka;
    m_jest_okno = 0;
    m_jest_bramka = 0;
    okno_n = m_okno_n;
    okno_t = m_okno_t;
    okno_nr = m_okno_nr;
    bramka_n = m_bramka_n;
    tryb = m_tryb;
    bramka_tryb = m_bramka_tryb;
    epoka = m_epoka;
    epoka_n = m_epoka_n;
    zadlawiony = m_zadlawiony;
    SEKCJA_KONIEC(s);

    if (!jest_okno && !jest_bramka) {
        return 0;
    }
    w->nr = okno_nr;
    w->dn = 0;
    w->dt = 0;
    if (jest_bramka && (tryb == TRYB_BRAMKA || bramka_tryb == TRYB_BRAMKA)) {
        w->tryb = TRYB_BRAMKA;          /* także bramka, po której zmieniła się metoda */
        w->wartosc = bramka_n;          /* bramka trwa sekundę: zbocza to herce */
        w->wykl = WYKL_HZ;
        return 1;
    }
    w->tryb = TRYB_OKRES;
    if (tryb != TRYB_OKRES) {
        return 0;
    }
    if (!jest_okno || zadlawiony) {
        return 0;
    }
    if (epoka != m_moja_epoka) {        /* przerwanie zboczy było wyłączone: zaczynamy od nowa */
        m_moja_epoka = epoka;
        m_mam_poprzedni = 0;
        m_cisza = 0;
        m_poprz_n = epoka_n;
    }
    w->wykl = WYKL_MHZ;
    if (okno_n == m_poprz_n) {          /* w tym oknie nie było zbocza */
        if (m_cisza < CISZA_OKIEN) {
            m_cisza++;
            return 0;                   /* przy małej częstotliwości to zwykła rzecz: czekamy */
        }
        m_mam_poprzedni = 0;
        w->wartosc = 0;                 /* brak sygnału */
        return 1;
    }
    m_cisza = 0;
    if (!m_mam_poprzedni) {             /* pierwsze zbocze: jest początek odcinka, nie ma końca */
        m_mam_poprzedni = 1;
        m_poprz_n = okno_n;
        m_poprz_t = okno_t;
        return 0;
    }
    w->dn = (uint16_t)(okno_n - m_poprz_n);     /* różnice modulo 2^16 i 2^32 (-> 16.5) */
    w->dt = okno_t - m_poprz_t;
    m_poprz_n = okno_n;
    m_poprz_t = okno_t;
    w->wartosc = czest_mhz(w->dn, w->dt);
    return 1;
}

#endif
