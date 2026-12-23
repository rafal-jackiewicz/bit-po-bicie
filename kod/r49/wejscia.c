/* Rozdział 49.5–49.6: wydruki do tekstu. Dekoder enkodera kwadraturowego (tablica 16 pozycji)
   na przebiegu z drganiami styków, porównanie z dekoderem naiwnym, wykrywanie zboczy
   i osiem filtrów drgań w trzech bajtach. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "enkoder.h"
#include "model_enk.h"
#include "zbocza.h"

static void ze_znakiem(int16_t x)
{
    wyslij_tekst("  ");
    wyslij_modul(x);
    wyslij_liczbe((uint16_t)((x < 0) ? -x : x));
}

/* --- 49.5 --- */
static void tablica_enkodera(void)
{
    uint8_t p, n;
    int8_t r;

    wyslij_tekst("tablica enkodera; wiersz: poprzedni stan AB, kolumny: nowy stan 00 01 10 11\r\n");
    for (p = 0; p < 4U; p++) {
        wyslij_tekst("  ");
        dwojkowo(p, 2);
        wyslij_tekst(": ");
        for (n = 0; n < 4U; n++) {
            r = ENK_TAB[(uint8_t)((p << 2) | n)];
            wyslij_tekst((r == 0) ? "   0" : (r == 1) ? "  +1" : (r == -1) ? "  -1" : "   !");
        }
        nowy_wiersz();
    }
}

static enkoder_t enk;
static naiwny_t naiwny;
static model_enk_t model;
static uint16_t probek;

static void obrot(int8_t kier, uint8_t zmian, uint8_t drgania)
{
    uint8_t probki[MODEL_PROBEK], ile, i;

    while (zmian--) {
        ile = model_enk_zmiana(&model, kier, drgania, probki);
        for (i = 0; i < ile; i++) {
            (void)enkoder_probka(&enk, probki[i]);
            naiwny_probka(&naiwny, probki[i]);
            probek++;
        }
    }
}

static void wynik_obrotu(const char *opis, int16_t prawda)
{
    wyslij_tekst("  ");
    wyslij_tekst(opis);
    liczba(probek);
    ze_znakiem(prawda);
    ze_znakiem(enk.pozycja);
    ze_znakiem((int16_t)(prawda / 4));
    ze_znakiem(naiwny.pozycja);
    liczba(enk.bledy);
    nowy_wiersz();
}

static void proba_enkodera(uint8_t drgania)
{
    static const uint8_t czterdziesci = 40U, dwadziescia = 20U;

    model_enk_init(&model);
    enkoder_init(&enk, model_enk_stan(&model));
    naiwny.a = 0;
    naiwny.pozycja = 0;
    probek = 0;
    obrot(1, czterdziesci, drgania);
    wynik_obrotu("40 zmian w przod   ", 40);
    obrot(-1, czterdziesci, drgania);
    wynik_obrotu("40 zmian w tyl     ", 0);
    obrot(-1, dwadziescia, drgania);
    wynik_obrotu("20 zmian w tyl     ", -20);
}

static void kroki_i_bledy(void)
{
    static const uint8_t seria[4] = { 10U, 2U, 3U, 1U };
    uint8_t i;
    int8_t k;

    wyslij_tekst("pokretlo z zapadkami; kolumny: zmian w przod, pelne kroki, reszta\r\n");
    model_enk_init(&model);
    enkoder_init(&enk, model_enk_stan(&model));
    for (i = 0; i < 4U; i++) {
        obrot(1, seria[i], 1);
        k = enkoder_kroki(&enk);
        liczba(seria[i]);
        ze_znakiem(k);
        ze_znakiem(enk.reszta);
        nowy_wiersz();
    }
    /* za rzadkie próbkowanie: dekoder widzi co drugi stan */
    enkoder_init(&enk, 0);
    (void)enkoder_probka(&enk, 3);      /* 00 -> 11 */
    (void)enkoder_probka(&enk, 0);      /* 11 -> 00 */
    (void)enkoder_probka(&enk, 1);      /* 00 -> 01: znów pojedyncza zmiana */
    wyslij_tekst("co druga probka zgubiona (00, 11, 00, 01): pozycja");
    ze_znakiem(enk.pozycja);
    wyslij_tekst(", bledy");
    liczba(enk.bledy);
    nowy_wiersz();
}

/* --- 49.6 --- */
static void zbocza(void)
{
    static const uint8_t poprzedni = 0x35U, stan = 0x5CU;

    wyslij_tekst("zbocza na osmiu wejsciach\r\n  poprzedni        ");
    dwojkowo(poprzedni, 8);
    wyslij_tekst("\r\n  stan             ");
    dwojkowo(stan, 8);
    wyslij_tekst("\r\n  stan ^ poprzedni ");
    dwojkowo((uint8_t)(stan ^ poprzedni), 8);
    wyslij_tekst("\r\n  narastajace      ");
    dwojkowo(narastajace(stan, poprzedni), 8);
    wyslij_tekst("\r\n  opadajace        ");
    dwojkowo(opadajace(stan, poprzedni), 8);
    nowy_wiersz();
}

/* Przebieg z rysunku 28.6 na wejściu 0, ten sam przebieg odwrócony na wejściu 1
   i wejście 7 zmieniające się w każdej próbce. */
static const char PRZEBIEG[] = "0000101101111111111101001000000000100000";

static void wiersz_bitu(const char *opis, const uint8_t *t, uint8_t bit)
{
    uint8_t i;

    wyslij_tekst(opis);
    for (i = 0; i < 40U; i++) {
        wyslij_znak((char)('0' + ((t[i] >> bit) & 1U)));
    }
    nowy_wiersz();
}

static void filtry(void)
{
    static uint8_t wej[40], wyj[40];
    filtr8_t f;
    uint8_t i, x, poprz_wej = 0x02U, poprz_wyj = 0x02U, surowe = 0, czyste = 0, z;

    filtr8_init(&f, 0x02U);             /* wejście 1 zaczyna od jedynki */
    for (i = 0; i < 40U; i++) {
        x = (uint8_t)(PRZEBIEG[i] - '0');
        wej[i] = (uint8_t)(x | ((x ^ 1U) << 1) | ((i & 1U) << 7));
        wyj[i] = filtr8(&f, wej[i]);
        z = narastajace(wej[i], poprz_wej);
        surowe = (uint8_t)(surowe + (z & 1U));
        z = narastajace(wyj[i], poprz_wyj);
        czyste = (uint8_t)(czyste + (z & 1U));
        poprz_wej = wej[i];
        poprz_wyj = wyj[i];
    }
    wyslij_tekst("osiem filtrow w trzech bajtach\r\n");
    wiersz_bitu("  wejscie 0: ", wej, 0);
    wiersz_bitu("  wyjscie 0: ", wyj, 0);
    wiersz_bitu("  wejscie 1: ", wej, 1);
    wiersz_bitu("  wyjscie 1: ", wyj, 1);
    wiersz_bitu("  wejscie 7: ", wej, 7);
    wiersz_bitu("  wyjscie 7: ", wyj, 7);
    wyslij_tekst("  zbocza narastajace wejscia 0: surowe");
    liczba(surowe);
    wyslij_tekst(", po filtrze");
    liczba(czyste);
    nowy_wiersz();
}

int main(void)
{
    start_init();
    tablica_enkodera();
    wyslij_tekst("styki z drganiami; kolumny: ruch, probek, prawda, tablica, ");
    wyslij_tekst("prawda/4, naiwny, bledy\r\n");
    proba_enkodera(1);
    wyslij_tekst("styki bez drgan\r\n");
    proba_enkodera(0);
    kroki_i_bledy();
    zbocza();
    filtry();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
