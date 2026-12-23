/* Rozdział 49: testy na PC. Przeglądy pełne i losowe, których wynikiem jest jedno zdanie
   "wszystkie testy zaliczone" albo opis pierwszej niezgodności.
       gcc -O2 -Wall -Wextra -fsanitize=address,undefined -o testy pc/testy.c && ./testy */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "../schody.h"
#include "../flagi.h"
#include "../kody.h"
#include "../enkoder.h"
#include "../model_enk.h"
#include "../zbocza.h"
#include "../przycisk.h"
#include "../odbiornik.h"
#include "../../r28/drgania.h"

static unsigned bledy;
#define SPRAWDZ(w, opis) do { if (!(w)) { if (bledy++ < 20) printf("BLAD: %s (wiersz %d)\n", \
    opis, __LINE__); } } while (0)

static uint32_t ziarno = 12345;
static uint32_t los(void)
{
    ziarno = ziarno * 1664525UL + 1013904223UL;
    return ziarno >> 8;
}

/* --- 49.3, 49.4: cztery zapisy funkcji przejścia --- */
static void test_schody(void)
{
    uint8_t s, z;
    unsigned n;
    schody_t a;

    for (s = 0; s < ST_LICZBA; s++) {
        for (z = 0; z < ZD_LICZBA; z++) {
            uint8_t w = przejscie_switch(s, z);
            SPRAWDZ(przejscie_tablica(s, z) == w, "tablica != switch");
            SPRAWDZ(przejscie_zlaczenie(s, z) == w, "zlaczenie != switch");
            SPRAWDZ(przejscie_wskazniki(s, z) == w, "wskazniki != switch");
            SPRAWDZ(PARA_STAN(w) < ST_LICZBA, "stan poza zakresem");
        }
        /* czwarta kolumna tablicy złączonej nie zmienia stanu */
        SPRAWDZ(SCHODY_ZLACZ[(s << 2) | 3] == PARA(s, AK_NIC), "czwarta kolumna");
    }
    /* niezmienniki automatu z czasem: jasność i licznik wynikają ze stanu */
    schody_init(&a);
    for (n = 0; n < 1000000; n++) {
        uint32_t r = los() % 40;
        if (r == 0) schody_zdarzenie(&a, ZD_KROTKIE);
        else if (r == 1) schody_zdarzenie(&a, ZD_DLUGIE);
        else schody_sekunda(&a);
        switch (a.stan) {
        case ST_WYLACZONE: SPRAWDZ(a.jasnosc == 0 && a.czas == 0, "WYLACZONE"); break;
        case ST_SWIECI: SPRAWDZ(a.jasnosc == JASNO && a.czas >= 1 && a.czas <= CZAS_SWIECENIA,
                                "SWIECI"); break;
        case ST_OSTRZEGA: SPRAWDZ(a.jasnosc == PRZYGASZONE && a.czas >= 1
                                  && a.czas <= CZAS_OSTRZEZENIA, "OSTRZEGA"); break;
        case ST_STALE: SPRAWDZ(a.jasnosc == JASNO && a.czas == 0, "STALE"); break;
        default: SPRAWDZ(0, "stan"); break;
        }
    }
}

/* --- 49.2 --- */
static void test_kody(void)
{
    unsigned h, s, dobrych = 0;

    for (h = 0; h < 256; h++) {
        unsigned jedynek = (unsigned)__builtin_popcount(h);
        SPRAWDZ(poprawny_1zn((uint8_t)h) == (jedynek == 1 && h < 16), "poprawny_1zn");
        dobrych += poprawny_1zn((uint8_t)h);
        for (s = 0; s < 256; s++) {
            SPRAWDZ(rozne_bity((uint8_t)h, (uint8_t)s) == __builtin_popcount(h ^ s), "rozne_bity");
        }
    }
    SPRAWDZ(dobrych == 4, "cztery poprawne kody");
    for (s = 0; s < ST_LICZBA; s++) {
        SPRAWDZ(pelna_moc_bin((uint8_t)s) == pelna_moc_1zn(na_1zn((uint8_t)s)), "pelna moc");
        SPRAWDZ(rozne_bity(na_gray((uint8_t)s), na_gray((uint8_t)((s + 1) & 3))) == 1, "Gray");
        SPRAWDZ(rozne_bity(na_1zn((uint8_t)s), na_1zn((uint8_t)((s + 1) & 3))) == 2, "1 z n");
    }
}

/* --- 49.5 --- */
static void test_enkoder(void)
{
    unsigned n, i, p, q;
    enkoder_t e;
    naiwny_t nv;
    model_enk_t m;
    uint8_t probki[MODEL_PROBEK];
    long prawda = 0, kroki = 0;
    unsigned naiwny_zly = 0;

    /* tablica z definicji: różnica numerów w cyklu 00, 01, 11, 10 */
    for (p = 0; p < 4; p++) {
        for (q = 0; q < 4; q++) {
            int r = (int)((q - p) & 3U);        /* o ile pozycji cyklu się przesunęliśmy */
            int8_t w = ENK_TAB[(MODEL_STANY[p] << 2) | MODEL_STANY[q]];
            SPRAWDZ(w == (r == 0 ? 0 : r == 1 ? 1 : r == 3 ? -1 : ENK_BLAD), "ENK_TAB");
        }
    }
    /* losowy ruch z drganiami: pozycja zawsze równa prawdziwej, błędów brak */
    model_enk_init(&m);
    enkoder_init(&e, model_enk_stan(&m));
    nv.a = 0; nv.pozycja = 0;
    for (n = 0; n < 2000000; n++) {
        int8_t kier = (los() & 1) ? 1 : -1;
        uint8_t ile = model_enk_zmiana(&m, kier, 1, probki);
        if (prawda + kier > 30000 || prawda + kier < -30000) {
            kier = (int8_t)-kier;
            m.faza = (uint8_t)((m.faza + 2 * (uint8_t)kier) & 3U);
            ile = 1; probki[0] = model_enk_stan(&m);
        }
        prawda += kier;
        for (i = 0; i < ile; i++) {
            (void)enkoder_probka(&e, probki[i]);
            naiwny_probka(&nv, probki[i]);
        }
        SPRAWDZ(e.pozycja == prawda, "pozycja enkodera");
        kroki += enkoder_kroki(&e);
        SPRAWDZ(kroki * 4 + e.reszta == prawda && e.reszta > -4 && e.reszta < 4, "kroki");
        if (nv.pozycja * 4 > prawda + 4 || nv.pozycja * 4 < prawda - 4) naiwny_zly = 1;
    }
    SPRAWDZ(e.bledy == 0, "bledy enkodera");
    SPRAWDZ(naiwny_zly, "dekoder naiwny powinien sie pomylic");
    /* zgubiona próbka: skok o dwa stany daje błąd, nie ruch */
    enkoder_init(&e, 0);
    (void)enkoder_probka(&e, 3);
    SPRAWDZ(e.bledy == 1 && e.pozycja == 0, "skok o dwa stany");
}

/* --- 49.6 --- */
static void test_zbocza(void)
{
    unsigned s, p, n, b;
    filtr8_t f;
    filtr_licznik_t wzor[8];
    uint8_t wej = 0;

    for (s = 0; s < 256; s++) {
        for (p = 0; p < 256; p++) {
            SPRAWDZ(narastajace((uint8_t)s, (uint8_t)p) == (uint8_t)(s & ~p), "narastajace");
            SPRAWDZ(opadajace((uint8_t)s, (uint8_t)p) == (uint8_t)(~s & p), "opadajace");
            SPRAWDZ((narastajace((uint8_t)s, (uint8_t)p) | opadajace((uint8_t)s, (uint8_t)p))
                    == (s ^ p), "suma zboczy");
        }
    }
    /* osiem filtrów bitowych = osiem filtrów z licznikiem z rozdziału 28 */
    (void)filtr_przesuwny;
    filtr8_init(&f, 0);
    memset(wzor, 0, sizeof wzor);
    for (n = 0; n < 3000000; n++) {
        uint8_t wynik, oczekiwany = 0;
        uint32_t r = los();
        /* każdy bit zmienia się z innym prawdopodobieństwem */
        for (b = 0; b < 8; b++) {
            if (((r >> (3 * b)) & 7U) < (b + 1U) / 2U + 1U) wej ^= (uint8_t)(1U << b);
        }
        if ((los() & 255U) == 0) wej = (uint8_t)los();
        wynik = filtr8(&f, wej);
        for (b = 0; b < 8; b++) {
            oczekiwany |= (uint8_t)(filtr_licznik(&wzor[b], (wej >> b) & 1U) << b);
        }
        SPRAWDZ(wynik == oczekiwany, "filtr8 != osiem filtrow z licznikiem");
        for (b = 0; b < 8; b++) {
            SPRAWDZ((((f.c1 >> b) & 1U) * 2U + ((f.c0 >> b) & 1U)) == wzor[b].licznik, "licznik");
        }
    }
}

/* --- 49.8: przycisk --- */
static void test_przycisk(void)
{
    przycisk_t p;
    unsigned n, t, krotkie = 0, dlugie = 0;

    przycisk_init(&p);
    for (n = 0; n < 20000; n++) {
        unsigned trzymanie = 1 + los() % 2500, przerwa = 1 + los() % 50;
        uint8_t w, bylo = PR_NIC;
        for (t = 0; t < trzymanie; t++) {
            w = przycisk_krok(&p, 1);
            if (w != PR_NIC) { SPRAWDZ(w == PR_DLUGIE && t == PRZYCISK_DLUGO, "chwila"); bylo = w; }
        }
        for (t = 0; t < przerwa; t++) {
            w = przycisk_krok(&p, 0);
            if (w != PR_NIC) {
                SPRAWDZ(w == PR_KROTKIE && t == 0 && bylo == PR_NIC, "krotkie");
                bylo = w;
            }
        }
        /* pierwszy krok z wciśniętym przyciskiem tylko zmienia stan, licznik rusza od następnego */
        if (trzymanie > PRZYCISK_DLUGO) { SPRAWDZ(bylo == PR_DLUGIE, "dlugie"); dlugie++; }
        else { SPRAWDZ(bylo == PR_KROTKIE, "krotkie 2"); krotkie++; }
    }
    SPRAWDZ(krotkie > 1000 && dlugie > 1000, "oba rodzaje");
}

/* --- 49.7 --- */
static const char *const PRZYKLADY[] = {    /* z dokumentu u-blox GPS.G6-SW-10018-F */
    "GPZDA,141644.00,22,03,2002,00,00*67",
    "GPGGA,092725.00,4717.11399,N,00833.91590,E,1,8,1.01,499.6,M,48.0,M,,0*5B",
    "GPGLL,4717.11634,N,00833.91297,E,124923.00,A,A*6E",
    "GPGLL,,,,,124924.00,V,N*42",
    "GPGLL,,,,,,V,N*64",
    "GPDTM,W84,,0.0,N,0.0,E,0.0,W84*6F",
    "GPDTM,W72,,0.00,S,0.01,W,-2.8,W84*4F",
    "GPDTM,999,CH95,0.08,N,0.07,E,-47.7,W84*1C",
    "GPGBS,235503.00,1.6,1.4,3.2,,,,*40",
    "GPGBS,235458.00,1.4,1.3,3.1,03,,-21.4,3.8*5B",
    "GPGLL,4717.11364,N,00833.91565,E,092321.00,A,A*60",
    "GPGRS,082632.00,1,0.54,0.83,1.00,1.02,-2.12,2.64,-0.71,-1.18,0.25,,,*70",
    "GPGSA,A,3,23,29,07,08,09,18,26,28,,,,,1.94,1.18,1.54*0D",
    "GPGST,082356.00,1.8,,,,1.7,1.3,2.2*7E"
};
#define PRZYKLADOW (sizeof PRZYKLADY / sizeof PRZYKLADY[0])

static uint8_t podaj(odbiornik_t *o, const char *s, size_t n, unsigned *ramek, char *ostatnia)
{
    uint8_t w = ODB_NIC, r;
    size_t i;

    for (i = 0; i < n; i++) {
        r = odbiornik_znak(o, s[i]);
        SPRAWDZ(o->n <= ODB_MAX && o->stan <= OD_LF, "pola odbiornika poza zakresem");
        if (r == ODB_RAMKA) {
            (*ramek)++;
            if (ostatnia) strcpy(ostatnia, o->tresc);
        }
        if (r != ODB_NIC) w = r;
    }
    return w;
}

static void test_odbiornik(void)
{
    odbiornik_t o;
    char ramka[200], ostatnia[ODB_MAX + 1], pole[16];
    unsigned i, n, ramek, przeszlo_zle = 0, uszkodzonych = 0, jeden_bit = 0;
    unsigned jeden_bit_przeszlo = 0;
    size_t dl;

    /* przykłady z dokumentu: suma zgodna, treść oddana bez zmian */
    odbiornik_init(&o);
    for (i = 0; i < PRZYKLADOW; i++) {
        ramek = 0;
        dl = (size_t)sprintf(ramka, "$%s\r\n", PRZYKLADY[i]);
        SPRAWDZ(podaj(&o, ramka, dl, &ramek, ostatnia) == ODB_RAMKA && ramek == 1, "przyklad");
        SPRAWDZ(strncmp(ostatnia, PRZYKLADY[i], strlen(PRZYKLADY[i]) - 3) == 0
                && strlen(ostatnia) == strlen(PRZYKLADY[i]) - 3, "tresc przykladu");
    }
    /* pola */
    SPRAWDZ(odb_pole("GPGGA,092725.00,4717.11399,N,,E", 1, pole, sizeof pole) == 9
            && strcmp(pole, "092725.00") == 0, "pole 1");
    SPRAWDZ(odb_pole("GPGGA,092725.00,4717.11399,N,,E", 4, pole, sizeof pole) == 0, "pole puste");
    SPRAWDZ(odb_pole("GPGGA,092725.00,4717.11399,N,,E", 5, pole, sizeof pole) == 1,
            "pole ostatnie");
    SPRAWDZ(odb_pole("GPGGA,092725.00,4717.11399,N,,E", 6, pole, sizeof pole) == 0xFF, "brak pola");
    SPRAWDZ(odb_pole("GPGGA,092725.00", 1, pole, 9) == 0xFF, "pole za dlugie");
    SPRAWDZ(odb_pole("GPGGA,092725.00", 1, pole, 10) == 9, "pole na styk");
    SPRAWDZ(odb_nazwa("GPGGA,1", "GPGGA") && !odb_nazwa("GPGGAX,1", "GPGGA")
            && !odb_nazwa("GPGG", "GPGGA") && odb_nazwa("GPGGA", "GPGGA"), "nazwa");
    /* granica długości: 80 znaków przechodzi, 81 nie */
    for (n = 79; n <= 82; n++) {
        uint8_t suma = 0, w;
        ramka[0] = '$';
        for (i = 0; i < n; i++) {
            ramka[1 + i] = (char)('A' + i % 26);
            suma ^= (uint8_t)ramka[1 + i];
        }
        dl = 1 + n + (size_t)sprintf(ramka + 1 + n, "*%02X\r\n", suma);
        ramek = 0;
        w = podaj(&o, ramka, dl, &ramek, NULL);
        SPRAWDZ((n <= ODB_MAX) ? (ramek == 1) : (ramek == 0 && w != ODB_RAMKA), "granica dlugosci");
    }
    /* strumień: śmieci, ramki urwane i uszkodzone; każda nieuszkodzona ramka musi przejść,
       a przyjęta treść musi być jedną z nadanych albo mieć zgodną sumę mimo uszkodzenia */
    for (n = 0; n < 300000; n++) {
        const char *p = PRZYKLADY[los() % PRZYKLADOW];
        unsigned rodzaj = los() % 8, smieci = los() % 6;

        for (i = 0; i < smieci; i++) {          /* dowolne bajty przed ramką */
            ramek = 0;
            ramka[0] = (char)los();
            (void)podaj(&o, ramka, 1, &ramek, NULL);
        }
        dl = (size_t)sprintf(ramka, "$%s\r\n", p);
        ramek = 0;
        if (rodzaj == 0) {                      /* ramka urwana w losowym miejscu */
            (void)podaj(&o, ramka, 1 + los() % (dl - 1), &ramek, NULL);
            SPRAWDZ(ramek == 0, "urwana ramka przyjeta");
        } else if (rodzaj == 1) {               /* jeden przekłamany bit */
            size_t gdzie = 1 + los() % (dl - 1);
            ramka[gdzie] ^= (char)(1U << (los() % 7));
            (void)podaj(&o, ramka, dl, &ramek, ostatnia);
            jeden_bit++;
            if (ramek == 1) {
                /* jedyna droga: znak zamienił się w '$', a suma XOR początku ramki
                   (razem z tym znakiem) była zerem; przyjęta treść to końcówka ramki */
                SPRAWDZ(ramka[gdzie] == '$' && strlen(ostatnia) == dl - gdzie - 6,
                        "ramka z jednym zlym bitem przyjeta inna droga");
                SPRAWDZ(!odb_nazwa(ostatnia, "GPDTM") && !odb_nazwa(ostatnia, "GPGGA"),
                        "koncowka ma nazwe ramki");
                jeden_bit_przeszlo++;
            }
        } else if (rodzaj == 2) {               /* dwa przekłamane bity */
            ramka[1 + los() % (dl - 6)] ^= (char)(1U << (los() % 7));
            ramka[1 + los() % (dl - 6)] ^= (char)(1U << (los() % 7));
            (void)podaj(&o, ramka, dl, &ramek, ostatnia);
            uszkodzonych++;
            if (ramek == 1 && strncmp(ostatnia, p, strlen(p) - 3) != 0) przeszlo_zle++;
        } else {
            SPRAWDZ(podaj(&o, ramka, dl, &ramek, ostatnia) == ODB_RAMKA && ramek == 1,
                    "dobra ramka odrzucona");
            SPRAWDZ(strncmp(ostatnia, p, strlen(p) - 3) == 0, "tresc dobrej ramki");
        }
    }
    printf("jeden zly bit: %u ramek, %u przyjetych (znak zamieniony na '$')\n",
           jeden_bit, jeden_bit_przeszlo);
    printf("dwa zle bity: %u ramek, %u przyjetych mimo zmienionej tresci\n",
           uszkodzonych, przeszlo_zle);
    SPRAWDZ(przeszlo_zle > 0, "suma XOR powinna przepuszczac czesc podwojnych bledow");
    /* limit czasu: urwana ramka nie blokuje automatu */
    odbiornik_init(&o);
    ramek = 0;
    (void)podaj(&o, "$GPGLL,,,", 9, &ramek, NULL);
    for (i = 0; i < ODB_LIMIT_MS - 1; i++) SPRAWDZ(odbiornik_tyk(&o) == ODB_NIC, "za wczesnie");
    SPRAWDZ(odbiornik_tyk(&o) == ODB_PRZERWANA && o.stan == OD_CZEKA, "limit czasu");
    SPRAWDZ(odbiornik_tyk(&o) == ODB_NIC, "limit tylko raz");
}

/* --- 49.1: wersja z flagami różni się od automatu --- */
static void test_flagi(void)
{
    unsigned dl, k, i, znalezione = 0;

    for (dl = 1; dl <= 6 && !znalezione; dl++) {
        unsigned ile = 1;
        for (i = 0; i < dl; i++) ile *= 3;
        for (k = 0; k < ile && !znalezione; k++) {
            schody_t a; flagi_t f; unsigned x = k;
            schody_init(&a); flagi_init(&f);
            for (i = 0; i < dl; i++) {
                uint8_t z = (uint8_t)(x % 3);
                x /= 3;
                if (z != ZD_CZAS || a.czas != 0) schody_zdarzenie(&a, z);
                if (z != ZD_CZAS || f.czas != 0) flagi_zdarzenie(&f, z);
            }
            if (a.jasnosc != f.jasnosc) znalezione = dl;
        }
    }
    printf("flagi: pierwsza roznica po %u zdarzeniach\n", znalezione);
    SPRAWDZ(znalezione != 0, "wersja z flagami powinna sie roznic");
}

int main(void)
{
    test_schody();
    test_kody();
    test_enkoder();
    test_zbocza();
    test_przycisk();
    test_odbiornik();
    test_flagi();
    if (bledy == 0) {
        printf("wszystkie testy zaliczone\n");
        return 0;
    }
    printf("bledow: %u\n", bledy);
    return 1;
}
