/* Rozdział 52.3 i 52.7: próba całego węzła w czasie wirtualnym. Czujnik zastępuje atrapa
   magistrali, łącze – plan próby: w wyznaczonych milisekundach „przychodzą” bajty, po jednym
   na milisekundę (jak przy 9600 b/s), a atrapa dostaje usterki. Program wypisuje, co odebrał,
   co odpowiedział i co zgłosił sterownik czujnika. Wynik jest taki sam na każdym układzie. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "wezel.h"
#include "atrapa.h"

enum {                          /* czynności planu */
    K_RAMKA,                    /* poprawna ramka: adres, typ, długość danych, pierwszy bajt */
    K_ZEPSUTA,                  /* jak wyżej, ale z jednym przekłamanym bitem */
    K_URWANA,                   /* tylko pięć pierwszych bajtów */
    K_SMIECI,                   /* trzy bajty spoza ramki, zaraz po nich poprawna ramka */
    K_USTERKA,                  /* atrapa: rodzaj usterki w polu typ */
    K_SUROWE                    /* atrapa: inne ciśnienie i temperatura */
};

typedef struct {
    uint16_t ms;
    uint8_t co, adres, typ, len, dana;
} krok_t;

static const krok_t PLAN[] = {
    { 1100, K_RAMKA,   0x52, P_KTO,      0, 0 },
    { 1200, K_RAMKA,   0x52, P_POMIAR,   0, 0 },
    { 1300, K_ZEPSUTA, 0x52, P_POMIAR,   0, 0 },
    { 1400, K_URWANA,  0x52, P_POMIAR,   0, 0 },
    { 1500, K_RAMKA,   0x31, P_POMIAR,   0, 0 },      /* do innego węzła */
    { 1600, K_SMIECI,  0x52, P_POMIAR,   0, 0 },
    { 1700, K_RAMKA,   0x52, P_NASTAWY,  1, 0x14 },   /* nastawa 4, filtr 2 */
    { 1800, K_SUROWE,  0,    0,          0, 0 },
    { 2100, K_RAMKA,   0x52, P_POMIAR,   0, 0 },
    { 2200, K_RAMKA,   0x52, 9,          0, 0 },      /* polecenie, którego nie ma */
    { 2300, K_RAMKA,   0x52, P_POMIAR,   1, 0 },      /* zła długość */
    { 2400, K_RAMKA,   0x52, P_NASTAWY,  1, 0x05 },   /* nastawa spoza zakresu */
    { 2500, K_USTERKA, 0,    AT_BRAK,    0, 0 },
    { 3100, K_RAMKA,   0x52, P_POMIAR,   0, 0 },
    { 3500, K_USTERKA, 0,    AT_SPRAWNY, 0, 0 },
    { 4100, K_RAMKA,   0x00, P_NASTAWY,  1, 0x02 },   /* do wszystkich: bez odpowiedzi */
    { 5100, K_RAMKA,   0x52, P_KTO,      0, 0 },
    { 5200, K_USTERKA, 0,    AT_ZAJETY,  0, 0 },
    { 6100, K_RAMKA,   0x52, P_POMIAR,   0, 0 },
    { 6200, K_RAMKA,   0x52, P_LICZNIKI, 0, 0 }
};
#define PLAN_N      ((uint8_t)(sizeof PLAN / sizeof PLAN[0]))
#define KONIEC_MS   6300U

static uint8_t kolejka[RAMKA_MAX + 3U], k_n, k_i;      /* bajty czekające na „nadanie” */
static uint8_t odp[RAMKA_MAX], odp_n;                   /* odpowiedź węzła */
static uint16_t teraz;
static uint8_t nr_pytania;

void wezel_nadaj(uint8_t bajt)
{
    if (odp_n < RAMKA_MAX) {
        odp[odp_n++] = bajt;
    }
}

static void czas(void)
{
    wyslij_liczbe(teraz, 5);
    wyslij_tekst("  ");
}

static void zaplanuj(const krok_t *k)
{
    static const uint32_t CISN[2] = { 415148UL, 398000UL };
    static uint8_t ktore;
    uint8_t d[1], n;

    if (k->co == K_USTERKA) {
        atrapa_usterka(k->typ);
        czas();
        wyslij_tekst("atrapa: usterka ");
        wyslij_liczbe(k->typ, 0);
        wyslij_tekst("\r\n");
        return;
    }
    if (k->co == K_SUROWE) {
        ktore ^= 1U;
        atrapa_surowe(CISN[ktore], 498000UL);
        czas();
        wyslij_tekst("atrapa: inne cisnienie i temperatura\r\n");
        return;
    }
    k_n = 0;
    k_i = 0;
    if (k->co == K_SMIECI) {
        kolejka[k_n++] = 0x00;
        kolejka[k_n++] = 0x5A;
        kolejka[k_n++] = 0xFF;
    }
    d[0] = k->dana;
    n = ramka_zloz(&kolejka[k_n], k->adres, ++nr_pytania, k->typ, d, k->len);
    if (k->co == K_ZEPSUTA) {
        kolejka[k_n + 3U] ^= 0x04U;
    }
    if (k->co == K_URWANA) {
        n = 5;
    }
    k_n = (uint8_t)(k_n + n);
    czas();
    wyslij_tekst("pytanie  :");
    wyslij_bajty(kolejka, k_n);
    wyslij_tekst("\r\n");
}

static void opisz_odbior(uint8_t wynik)
{
    static const char *const NAZWY[] = { "", "ramka", "zle CRC", "za dluga", "przerwana",
                                         "smiec" };

    if (wynik == RO_NIC) {
        return;
    }
    czas();
    wyslij_tekst("odbiornik: ");
    wyslij_tekst(NAZWY[wynik]);
    wyslij_tekst("\r\n");
    if (odp_n != 0U) {
        czas();
        wyslij_tekst("odpowiedz:");
        wyslij_bajty(odp, odp_n);
        wyslij_tekst("\r\n");
        odp_n = 0;
    }
}

static void opisz_czujnik(uint8_t z)
{
    if (z == BMP_NIC) {
        return;
    }
    czas();
    if (z == BMP_GOTOWY) {
        wyslij_tekst("czujnik gotowy, id ");
        wyslij_hex8(w_czujnik.id);
        wyslij_tekst(", nastawa ");
        wyslij_liczbe(w_czujnik.nastawa, 0);
        wyslij_tekst(", config ");
        wyslij_hex8(atrapa_rejestr(BMP280_CONFIG));
    } else if (z == BMP_WYNIK) {
        wyslij_tekst("pomiar ");
        wyslij_liczbe(w_nr_pomiaru, 0);
        wyslij_tekst(": ");
        wyslij_setne(w_czujnik.temperatura);
        wyslij_tekst(" C, ");
        wyslij_liczbe(w_czujnik.cisnienie, 0);
        wyslij_tekst(" Pa");
    } else {
        wyslij_tekst("awaria czujnika: przyczyna ");
        wyslij_liczbe(w_czujnik.blad, 0);
        wyslij_tekst(", magistrala ");
        wyslij_liczbe(w_czujnik.blad_mag, 0);
    }
    wyslij_tekst("\r\n");
}

int main(void)
{
    uint8_t nastepny = 0, stary;

    start_init();
    atrapa_init(BMP280_ADRES_SDO_0);
    wezel_init();
    for (teraz = 0; teraz < KONIEC_MS; teraz++) {
        if (nastepny < PLAN_N && PLAN[nastepny].ms == teraz) {
            zaplanuj(&PLAN[nastepny++]);
        }
        if (k_i < k_n) {                        /* jeden bajt na milisekundę */
            opisz_odbior(wezel_bajt(kolejka[k_i++]));
        }
        atrapa_tyk();
        stary = (uint8_t)w_odb.przerwane;
        opisz_czujnik(wezel_tyk());
        if ((uint8_t)w_odb.przerwane != stary) {
            opisz_odbior(RO_PRZERWANA);
        }
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
