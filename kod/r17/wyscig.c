/* Rozdział 17: trzy wyścigi między pętlą główną a przerwaniem, każdy bez ochrony i z ochroną.
   A: zgubiona aktualizacja licznika zwiększanego po obu stronach,
   B: rozdarty odczyt zmiennej 16-bitowej zmienianej w przerwaniu,
   C: zgubiona flaga zdarzenia przy odczyt–modyfikacja–zapis w pętli głównej.
   Każda próba trwa CZAS_PROBY przerwań. Wyniki zależą od układu i od przypadku. */
#include "start.h"
#include "tyk.h"
#include "sekcja.h"

#define CZAS_PROBY      500U
#define FLAGA_ZDARZENIE 0x80U
#define FLAGA_INNA      0x01U

static volatile uint8_t proba;              /* która próba trwa: 'A', 'B', 'C' albo 0 */
static volatile uint16_t zostalo;           /* ile przerwań do końca próby */

static volatile uint32_t licznik;           /* A: zwiększany po obu stronach */
static volatile uint16_t para = 0x00FF;     /* B: na zmianę 0x00FF i 0x0100 */
static volatile uint8_t flagi;              /* C: bit 7 ustawia przerwanie */
static volatile uint16_t zgloszone;         /* C: ile razy przerwanie ustawiło flagę */

void tyk_przerwanie(void)
{
    if (zostalo == 0) {
        return;
    }
    zostalo--;
    if (proba == 'A') {
        licznik++;
    } else if (proba == 'B') {
        para = (para == 0x00FFU) ? 0x0100U : 0x00FFU;
    } else if (proba == 'C' && !(flagi & FLAGA_ZDARZENIE)) {
        flagi |= FLAGA_ZDARZENIE;           /* nowe zdarzenie dopiero po obsłużeniu poprzedniego */
        zgloszone++;
    }
}

static uint8_t trwa(void)                   /* odczyt 16-bitowy w sekcji krytycznej */
{
    static uint8_t ziarno = 1;
    volatile uint8_t i;
    sekcja_t s;
    uint16_t z;

    ziarno = (uint8_t)(ziarno * 5U + 3U);   /* obieg pętli trwa za każdym razem trochę inaczej, */
    for (i = ziarno >> 5; i > 0; i--) {     /* żeby przerwanie trafiało w różne jej miejsca */
    }
    SEKCJA_START(s);
    z = zostalo;
    SEKCJA_KONIEC(s);
    return (uint8_t)(z != 0);
}

static void zacznij(uint8_t ktora)
{
    sekcja_t s;
    SEKCJA_START(s);
    licznik = 0;
    flagi = 0;
    zgloszone = 0;
    proba = ktora;
    zostalo = CZAS_PROBY;
    SEKCJA_KONIEC(s);
}

static void wyslij_liczbe(uint32_t x)
{
    char bufor[11];
    uint8_t n = 0;
    do {
        bufor[n++] = (char)('0' + (uint8_t)(x % 10U));
        x /= 10U;
    } while (x != 0);
    while (n > 0) {
        wyslij_znak(bufor[--n]);
    }
}

static void wynik(const char *opis, uint32_t zle, uint32_t wszystkich)
{
    wyslij_tekst(opis);
    wyslij_liczbe(zle);
    wyslij_tekst(" z ");
    wyslij_liczbe(wszystkich);
    wyslij_tekst("\r\n");
}

static void proba_a(uint8_t chron)          /* licznik++ po obu stronach */
{
    uint32_t moje = 0, razem;
    sekcja_t s;

    zacznij('A');
    while (trwa()) {
        if (chron) {
            SEKCJA_START(s);
            licznik++;
            SEKCJA_KONIEC(s);
        } else {
            licznik++;
        }
        moje++;
    }
    razem = moje + CZAS_PROBY;              /* tyle zwiększeń wykonano naprawdę */
    wynik(chron ? "A z sekcja:  zgubione zwiekszenia " : "A bez sekcji: zgubione zwiekszenia ",
          razem - licznik, CZAS_PROBY);
}

static void proba_b(uint8_t chron)          /* odczyt zmiennej 16-bitowej */
{
    uint32_t odczytow = 0, zlych = 0;
    uint16_t x;
    sekcja_t s;

    zacznij('B');
    while (trwa()) {
        if (chron) {
            SEKCJA_START(s);
            x = para;
            SEKCJA_KONIEC(s);
        } else {
            x = para;
        }
        if (x != 0x00FFU && x != 0x0100U) {
            zlych++;
        }
        odczytow++;
    }
    wynik(chron ? "B z sekcja:  rozdarte odczyty " : "B bez sekcji: rozdarte odczyty ",
          zlych, odczytow);
}

static void proba_c(uint8_t chron)          /* flaga zdarzenia i inny bit tego samego bajtu */
{
    uint16_t obsluzone = 0, z;
    sekcja_t s;

    zacznij('C');
    while (trwa()) {
        if (chron) {
            SEKCJA_START(s);
            flagi ^= FLAGA_INNA;
            SEKCJA_KONIEC(s);
        } else {
            flagi ^= FLAGA_INNA;            /* odczyt–modyfikacja–zapis: zmieniamy tylko bit 0 */
        }
        if (flagi & FLAGA_ZDARZENIE) {
            obsluzone++;
            SEKCJA_START(s);                /* kasowanie flagi chronimy w obu wersjach */
            flagi &= (uint8_t)~FLAGA_ZDARZENIE;
            SEKCJA_KONIEC(s);
        }
    }
    SEKCJA_START(s);
    z = zgloszone;
    SEKCJA_KONIEC(s);
    if (flagi & FLAGA_ZDARZENIE) {          /* ostatnie zdarzenie mogło nie zdążyć */
        obsluzone++;
    }
    wynik(chron ? "C z sekcja:  zgubione zdarzenia " : "C bez sekcji: zgubione zdarzenia ",
          (uint32_t)(z - obsluzone), z);
}

int main(void)
{
    start_init();
    pokaz_bajt(0xFF);                       /* próba diod; ostatnie użycie czekaj_ms() */
    czekaj_ms(200);
    tyk_init();

    while (1) {
        pokaz_bajt(0x01);
        proba_a(0);
        proba_a(1);
        pokaz_bajt(0x02);
        proba_b(0);
        proba_b(1);
        pokaz_bajt(0x04);
        proba_c(0);
        proba_c(1);
        wyslij_tekst("\r\n");
    }
}
