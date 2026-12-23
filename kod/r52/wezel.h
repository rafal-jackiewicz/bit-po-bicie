/* Rozdział 52: węzeł pomiarowy – czujnik BMP280 po jednej stronie, ramki naszego protokołu
   po drugiej. Ten plik nie dotyka sprzętu. Program dostarcza:
       wezel_nadaj(bajt)   wyślij bajt odpowiedzi
       magistralę          funkcje z magistrala.h
   i wywołuje:
       wezel_init()        raz, na początku
       wezel_bajt(b)       dla każdego odebranego bajtu
       wezel_tyk()         raz na każdą milisekundę, z pętli głównej

   Polecenia (pole TYP, bity 5..0) i dane odpowiedzi:
       P_KTO       1   -> typ urządzenia, wersja, identyfikator czujnika, nastawy   (4 bajty)
       P_POMIAR    2   -> numer pomiaru (16 bitów), temperatura w 0,01 °C (16 bitów ze znakiem),
                          ciśnienie w Pa (24 bity), stan                            (8 bajtów)
       P_NASTAWY   3   <- jeden bajt: bity 2..0 nastawa, bity 5..3 filtr; odpowiedź go powtarza
       P_LICZNIKI  4   -> ramki dobre, odrzucone, przerwane, bajty-śmieci (4 x 16 bitów)
   Odmowa: TYP z bitem 6 i jeden bajt danych z kodem błędu. */
#ifndef WEZEL_H
#define WEZEL_H
#include <stdint.h>
#include "pola.h"
#include "ramka.h"
#include "bmp280.h"

#define WEZEL_ADRES         0x52U
#define WEZEL_URZADZENIE    0xB2U       /* typ urządzenia: barometr */
#define WEZEL_WERSJA        0x10U       /* 1.0 */
#define WEZEL_OKRES_MS      1000U       /* co ile zlecamy pomiar */
#ifndef WEZEL_UKLAD
#define WEZEL_UKLAD         BMP280_ADRES_SDO_0
#endif

enum { P_KTO = 1, P_POMIAR, P_NASTAWY, P_LICZNIKI };
enum { E_POLECENIE = 1, E_DLUGOSC, E_ARGUMENT };       /* kody odmowy */

/* bajt nastaw: dwa pola trzybitowe, dwa najstarsze bity muszą być zerami */
#define NASTAWY_N_MASKA     0x07U
#define NASTAWY_F_POZ       3U
#define NASTAWY_F_MASKA     0x38U
#define NASTAWY_ZERA        0xC0U

/* bajt stanu w odpowiedzi na P_POMIAR */
#define STAN_WAZNY          0x01U       /* bit 0: pomiar jest aktualny */
#define STAN_AUTOMAT_POZ    1U          /* bity 3..1: stan sterownika czujnika */
#define STAN_BLAD_POZ       4U          /* bity 7..4: przyczyna awarii czujnika */

void wezel_nadaj(uint8_t bajt);

static ro_t w_odb;
static bmp280_t w_czujnik;
static uint16_t w_nr_pomiaru;
static uint16_t w_ms;                   /* milisekundy od ostatniego zlecenia */
static uint8_t w_wazny;
static uint8_t w_nastawy;               /* bieżący bajt nastaw */

static void wezel_czujnik_start(void)
{
    w_wazny = 0;
    (void)bmp280_start(&w_czujnik, WEZEL_UKLAD, (uint8_t)(w_nastawy & NASTAWY_N_MASKA),
                       (uint8_t)((w_nastawy & NASTAWY_F_MASKA) >> NASTAWY_F_POZ));
}

static void wezel_init(void)
{
    ro_init(&w_odb);
    w_nr_pomiaru = 0;
    w_ms = 0;
    w_nastawy = BMP280_N_STANDARD;      /* filtr wyłączony */
    w_czujnik.stan = BS_WYLACZONY;
    mag_init();
    wezel_czujnik_start();
}

/* Raz na milisekundę. Zwraca zdarzenie sterownika czujnika (BMP_...). */
static uint8_t wezel_tyk(void)
{
    uint8_t z;

    (void)ro_tyk(&w_odb);
    z = bmp280_krok(&w_czujnik);
    if (z == BMP_WYNIK) {
        w_nr_pomiaru++;
        w_wazny = 1;
    } else if (z == BMP_BLAD) {
        w_wazny = 0;
    }
    if (++w_ms >= WEZEL_OKRES_MS) {
        w_ms = 0;
        if (w_czujnik.stan == BS_AWARIA) {
            wezel_czujnik_start();              /* po awarii próbujemy od początku */
        } else if (!bmp280_zlec(&w_czujnik)) {
            w_wazny = 0;                        /* czujnik nie przyjął zlecenia */
        }
        if (w_czujnik.stan == BS_AWARIA) {
            z = BMP_BLAD;                       /* magistrala zawiodła już przy zleceniu */
        }
    }
    return z;
}

static void wezel_odpowiedz(uint8_t typ, const uint8_t *dane, uint8_t len)
{
    uint8_t r[RAMKA_MAX], n, i;

    n = ramka_zloz(r, WEZEL_ADRES, w_odb.nr, (uint8_t)(typ | TYP_ODPOWIEDZ), dane, len);
    for (i = 0; i < n; i++) {
        wezel_nadaj(r[i]);
    }
}

/* Wykonuje polecenie z odebranej ramki. Zwraca długość danych odpowiedzi; odpowiedź
   z bitem odmowy ma zawsze jeden bajt. */
static uint8_t wezel_wykonaj(uint8_t polecenie, uint8_t *typ, uint8_t *d)
{
    uint8_t blad = 0;

    *typ = polecenie;
    switch (polecenie) {
    case P_KTO:
        if (w_odb.len != 0U) {
            blad = E_DLUGOSC;
            break;
        }
        d[0] = WEZEL_URZADZENIE;
        d[1] = WEZEL_WERSJA;
        d[2] = w_czujnik.id;
        d[3] = w_nastawy;
        return 4;
    case P_POMIAR:
        if (w_odb.len != 0U) {
            blad = E_DLUGOSC;
            break;
        }
        wstaw16_le(&d[0], w_nr_pomiaru);
        wstaw16_le(&d[2], (uint16_t)w_czujnik.temperatura);
        wstaw24_le(&d[4], w_czujnik.cisnienie);
        d[7] = (uint8_t)((w_wazny ? STAN_WAZNY : 0U) |
                         ((unsigned)w_czujnik.stan << STAN_AUTOMAT_POZ) |
                         ((unsigned)w_czujnik.blad << STAN_BLAD_POZ));
        return 8;
    case P_NASTAWY:
        if (w_odb.len != 1U) {
            blad = E_DLUGOSC;
            break;
        }
        d[0] = w_odb.dane[0];
        if ((d[0] & NASTAWY_ZERA) != 0U || (d[0] & NASTAWY_N_MASKA) >= BMP280_N_ILE ||
            ((d[0] & NASTAWY_F_MASKA) >> NASTAWY_F_POZ) > BMP280_FILTR_16) {
            blad = E_ARGUMENT;
            break;
        }
        w_nastawy = d[0];
        wezel_czujnik_start();                  /* nowe nastawy: czujnik od początku */
        return 1;
    case P_LICZNIKI:
        if (w_odb.len != 0U) {
            blad = E_DLUGOSC;
            break;
        }
        wstaw16_le(&d[0], w_odb.dobre);
        wstaw16_le(&d[2], w_odb.odrzucone);
        wstaw16_le(&d[4], w_odb.przerwane);
        wstaw16_le(&d[6], w_odb.smieci);
        return 8;
    default:
        blad = E_POLECENIE;
        break;
    }
    *typ = (uint8_t)(polecenie | TYP_ODMOWA);
    d[0] = blad;
    return 1;
}

/* Bajt z łącza. Zwraca wynik kroku odbiornika (RO_...). */
static uint8_t wezel_bajt(uint8_t b)
{
    uint8_t d[8], typ, len, wynik;

    wynik = ro_bajt(&w_odb, b);
    if (wynik != RO_RAMKA) {
        return wynik;                           /* na złą ramkę nie odpowiadamy */
    }
    if ((w_odb.adr != WEZEL_ADRES && w_odb.adr != ADRES_WSZYSCY) ||
        (w_odb.typ & (TYP_ODPOWIEDZ | TYP_ODMOWA)) != 0U) {
        return wynik;                           /* ramka nie do nas albo cudza odpowiedź */
    }
    len = wezel_wykonaj((uint8_t)(w_odb.typ & TYP_POLECENIE), &typ, d);
    if (w_odb.adr != ADRES_WSZYSCY) {           /* na ramkę do wszystkich nikt nie odpowiada */
        wezel_odpowiedz(typ, d, len);
    }
    return wynik;
}

#endif
