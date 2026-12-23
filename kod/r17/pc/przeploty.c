/* Rozdział 17: modele wyścigów na komputerze PC.
   Kod główny rozpisujemy na kroki odpowiadające instrukcjom procesora i sprawdzamy wynik
   dla każdego miejsca, w którym może wejść przerwanie. Miejsce k oznacza: przed krokiem k. */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>

/* --- 17.2: licznik++ jako odczyt, dodawanie, zapis ------------------------------------------- */
static void model_zwiekszania(void)
{
    int k, zgubione = 0;

    printf("licznik++ w kodzie glownym, licznik++ w przerwaniu, poczatek: 5\n");
    for (k = 0; k <= 3; k++) {
        uint8_t licznik = 5, rejestr = 0;
        int krok;
        for (krok = 0; krok <= 3; krok++) {
            if (krok == k) {
                licznik++;                          /* całe przerwanie */
            }
            if (krok == 0) rejestr = licznik;       /* odczyt do rejestru */
            if (krok == 1) rejestr++;               /* dodawanie w rejestrze */
            if (krok == 2) licznik = rejestr;       /* zapis */
        }
        printf("  przerwanie przed krokiem %d: wynik %d%s\n", k, licznik, licznik == 7 ? "" : "  <- zgubione");
        zgubione += licznik != 7;
        assert((licznik == 7) == (k == 0 || k == 3));
    }
    assert(zgubione == 2);
}

/* --- 17.4: odczyt zmiennej 16-bitowej bajt po bajcie ----------------------------------------- */
static uint16_t odczyt_w_dwoch_krokach(uint16_t przed, uint16_t po, int k, int mlodszy_pierwszy)
{
    uint16_t zmienna = przed;
    uint8_t lo = 0, hi = 0;
    int krok;

    for (krok = 0; krok <= 2; krok++) {
        if (krok == k) {
            zmienna = po;                           /* przerwanie zmienia zmienną */
        }
        if (krok == 0) {
            if (mlodszy_pierwszy) lo = (uint8_t)zmienna; else hi = (uint8_t)(zmienna >> 8);
        }
        if (krok == 1) {
            if (mlodszy_pierwszy) hi = (uint8_t)(zmienna >> 8); else lo = (uint8_t)zmienna;
        }
    }
    return (uint16_t)((hi << 8) | lo);
}

static uint16_t odczyt_dwukrotny(uint16_t przed, uint16_t po, int k)
{
    /* czytaj, aż dwa kolejne odczyty będą równe; przerwanie wchodzi raz, przed krokiem k */
    uint16_t zmienna = przed, a, b;
    int krok = 0;

    do {
        uint8_t lo, hi;
        if (krok++ == k) zmienna = po;
        lo = (uint8_t)zmienna;
        if (krok++ == k) zmienna = po;
        hi = (uint8_t)(zmienna >> 8);
        a = (uint16_t)((hi << 8) | lo);
        if (krok++ == k) zmienna = po;
        lo = (uint8_t)zmienna;
        if (krok++ == k) zmienna = po;
        hi = (uint8_t)(zmienna >> 8);
        b = (uint16_t)((hi << 8) | lo);
    } while (a != b);
    return a;
}

static void model_odczytu(void)
{
    uint32_t przed;
    int k;

    printf("odczyt zmiennej 16-bitowej, przerwanie zmienia 0x00FF na 0x0100\n");
    for (k = 0; k <= 2; k++) {
        printf("  przerwanie przed krokiem %d: mlodszy pierwszy 0x%04X, starszy pierwszy 0x%04X\n", k,
               odczyt_w_dwoch_krokach(0x00FF, 0x0100, k, 1), odczyt_w_dwoch_krokach(0x00FF, 0x0100, k, 0));
    }
    assert(odczyt_w_dwoch_krokach(0x00FF, 0x0100, 1, 1) == 0x01FF);
    assert(odczyt_w_dwoch_krokach(0x00FF, 0x0100, 1, 0) == 0x0000);

    /* odczyt dwukrotny zwraca zawsze wartość sprzed albo po przerwaniu, dla każdej zmiany o 1 */
    for (przed = 0; przed < 65536UL; przed++) {
        uint16_t po = (uint16_t)(przed + 1U);
        for (k = 0; k <= 8; k++) {
            uint16_t w = odczyt_dwukrotny((uint16_t)przed, po, k);
            assert(w == przed || w == po);
        }
    }
}

/* --- 17.8: flaga zdarzenia i inny bit tego samego bajtu -------------------------------------- */
static void model_flag(void)
{
    int k, zgubione = 0;

    for (k = 0; k <= 3; k++) {
        uint8_t flagi = 0x00, rejestr = 0;
        int krok;
        for (krok = 0; krok <= 3; krok++) {
            if (krok == k) flagi |= 0x80;           /* przerwanie zgłasza zdarzenie */
            if (krok == 0) rejestr = flagi;         /* kod główny: flagi ^= 0x01 w trzech krokach */
            if (krok == 1) rejestr ^= 0x01;
            if (krok == 2) flagi = rejestr;
        }
        zgubione += !(flagi & 0x80);
        assert(flagi & 0x01);
    }
    printf("flaga ustawiana w przerwaniu, flagi ^= 0x01 w kodzie glownym: zgubiona w %d z 4 miejsc\n",
           zgubione);
    assert(zgubione == 2);
}

/* --- 17.7: bufor kołowy, jeden wstawiający (przerwanie), jeden pobierający (kod główny) ------- */
#define ROZM 4U
static uint8_t dane[ROZM], zapis, odczyt, nastepny;

static void przerwanie_wstawia(int dobra_kolejnosc)
{
    if ((uint8_t)(zapis - odczyt) == ROZM) {
        return;
    }
    if (dobra_kolejnosc) {
        dane[zapis & (ROZM - 1U)] = nastepny++;     /* najpierw dane, potem indeks */
        zapis++;
    } else {
        zapis++;                                    /* celowo źle: indeks przed danymi */
    }
}

/* Pobieranie rozpisane na kroki; przerwanie wchodzi przed krokiem k.
   W złej kolejności przerwanie zostaje przerwane w połowie: indeks już przesunięty, danych brak. */
static int pobierz_z_przerwaniem(int k, int dobra_kolejnosc, uint8_t *x)
{
    uint8_t z = 0, o = 0;
    int krok, jest = 0;

    for (krok = 0; krok <= 4; krok++) {
        if (krok == k) przerwanie_wstawia(dobra_kolejnosc);
        if (krok == 0) z = zapis;
        if (krok == 1) o = odczyt;
        if (krok == 2) jest = z != o;
        if (krok == 3 && jest) *x = dane[o & (ROZM - 1U)];
        if (krok == 4 && jest) odczyt = (uint8_t)(o + 1U);
    }
    if (!dobra_kolejnosc && k <= 4) {
        dane[(uint8_t)(zapis - 1U) & (ROZM - 1U)] = nastepny++;    /* dane dopisane za późno */
    }
    return jest;
}

static void model_bufora(void)
{
    int dobra;

    for (dobra = 1; dobra >= 0; dobra--) {
        uint32_t i, bledy = 0;
        uint8_t oczekiwany = 0, x = 0;

        zapis = odczyt = 0xF0;
        nastepny = 0;
        for (i = 0; i < ROZM; i++) dane[i] = 0xEE;
        for (i = 0; i < 100000UL; i++) {
            if (pobierz_z_przerwaniem((int)(i * 7U % 9U), dobra, &x)) {    /* k = 5..8: bez przerwania */
                bledy += x != oczekiwany;
                oczekiwany = (uint8_t)(x + 1U);
            }
            assert((uint8_t)(zapis - odczyt) <= ROZM);
        }
        printf("bufor, %s: bledne bajty %lu\n", dobra ? "dane przed indeksem" : "indeks przed danymi",
               (unsigned long)bledy);
        assert(dobra ? bledy == 0 : bledy > 0);
    }
}

int main(void)
{
    model_zwiekszania();
    model_odczytu();
    model_flag();
    model_bufora();
    printf("rozdzial 17: wszystkie modele zgodne z tekstem\n");
    return 0;
}
