/* Rozdział 52.7: atrapa magistrali – układ BMP280 udawany przez program.
   Zachowanie spisane z noty katalogowej: wartości po resecie z tabeli 18, reset słowem 0xB6,
   kopiowanie kalibracji po resecie, jeden pomiar po wpisaniu trybu forced i powrót do snu,
   znacznik 0x80000 przy pominiętym pomiarze, odczyt wielu rejestrów z rosnącym adresem.
   Atrapa trzyma się najgorszego przypadku: pomiar trwa tyle, ile nota podaje jako maksimum. */
#include <stdint.h>
#include "magistrala.h"
#include "atrapa.h"
#include "bmp280_rej.h"

/* Współczynniki z przykładu rachunkowego noty (rozdz. 3.12), bajty jak w układzie:
   27504, 26435, -1000, 36477, -10685, 3024, 2855, 140, -7, 15500, -14600, 6000 */
static const uint8_t KAL_Z_NOTY[BMP280_KALIBRACJA_N] = {
    0x70, 0x6B, 0x43, 0x67, 0x18, 0xFC, 0x7D, 0x8E, 0x43, 0xD6, 0xD0, 0x0B,
    0x27, 0x0B, 0x8C, 0x00, 0xF9, 0xFF, 0x8C, 0x3C, 0xF8, 0xC6, 0x70, 0x17
};
static const uint8_t CZAS_POMIARU[6] = { 3, 7, 9, 14, 23, 44 };    /* według pola osrs_p */

static uint8_t at_adres, at_id, at_usterka;
static uint8_t at_kal[BMP280_KALIBRACJA_N];
static uint8_t at_ctrl, at_config, at_dane[BMP280_DANE_N];
static uint8_t at_kopiuje;              /* ms do końca kopiowania kalibracji */
static uint8_t at_mierzy;               /* ms do końca pomiaru */
static uint32_t at_p, at_t;             /* wartości surowe następnego pomiaru */
static at_wpis_t at_wpisy[AT_DZIENNIK];
static uint8_t at_n;

static void at_po_resecie(void)         /* stan rejestrów po resecie: tabela 18 */
{
    at_ctrl = 0x00;
    at_config = 0x00;
    at_dane[0] = 0x80;
    at_dane[1] = 0x00;
    at_dane[2] = 0x00;
    at_dane[3] = 0x80;
    at_dane[4] = 0x00;
    at_dane[5] = 0x00;
    at_mierzy = 0;
    at_kopiuje = BMP280_START_MS;
}

void atrapa_init(uint8_t adres)
{
    uint8_t i;

    at_adres = adres;
    at_id = BMP280_ID_WARTOSC;
    at_usterka = AT_SPRAWNY;
    for (i = 0; i < BMP280_KALIBRACJA_N; i++) {
        at_kal[i] = KAL_Z_NOTY[i];
    }
    at_p = 415148UL;                    /* wartości surowe z przykładu noty */
    at_t = 519888UL;
    at_n = 0;
    at_po_resecie();
}

static void at_wynik(uint8_t *b, uint32_t surowy, uint8_t osrs)
{
    if (osrs == BMP280_OSRS_BRAK) {
        surowy = BMP280_POMINIETY;
    }
    b[0] = (uint8_t)(surowy >> 12);
    b[1] = (uint8_t)(surowy >> 4);
    b[2] = (uint8_t)((surowy << 4) & 0xF0U);
}

void atrapa_tyk(void)
{
    if (at_kopiuje != 0U) {
        at_kopiuje--;
    }
    if (at_mierzy != 0U && --at_mierzy == 0U) {         /* koniec pomiaru */
        at_wynik(&at_dane[0], at_p,
                 (uint8_t)((at_ctrl & BMP280_OSRS_P_MASKA) >> BMP280_OSRS_P_POZ));
        at_wynik(&at_dane[3], at_t,
                 (uint8_t)((at_ctrl & BMP280_OSRS_T_MASKA) >> BMP280_OSRS_T_POZ));
        at_ctrl &= (uint8_t)~BMP280_MODE_MASKA;         /* powrót do snu */
    }
}

void atrapa_surowe(uint32_t adc_p, uint32_t adc_t)
{
    at_p = adc_p;
    at_t = adc_t;
}

void atrapa_kalibracja(const uint8_t *b)
{
    uint8_t i;

    for (i = 0; i < BMP280_KALIBRACJA_N; i++) {
        at_kal[i] = b[i];
    }
}

void atrapa_id(uint8_t id)
{
    at_id = id;
}

void atrapa_usterka(uint8_t rodzaj)
{
    at_usterka = rodzaj;
}

uint8_t atrapa_rejestr(uint8_t rejestr)
{
    if (rejestr >= BMP280_KALIBRACJA && rejestr < BMP280_KALIBRACJA + BMP280_KALIBRACJA_N) {
        return at_kal[rejestr - BMP280_KALIBRACJA];
    }
    if (rejestr >= BMP280_DANE && rejestr < BMP280_DANE + BMP280_DANE_N) {
        return at_dane[rejestr - BMP280_DANE];
    }
    switch (rejestr) {
    case BMP280_ID:
        return at_id;
    case BMP280_STATUS:
        return (uint8_t)(
            ((at_mierzy != 0U || at_usterka == AT_ZAJETY) ? BMP280_STATUS_MEASURING : 0U) |
            ((at_kopiuje != 0U || at_usterka == AT_KOPIUJE) ? BMP280_STATUS_IM_UPDATE : 0U));
    case BMP280_CTRL_MEAS:
        return at_ctrl;
    case BMP280_CONFIG:
        return at_config;
    default:
        return 0x00;                    /* rejestr reset i adresy nieopisane */
    }
}

static void at_zapisz_wpis(uint8_t zapis, uint8_t rejestr, uint8_t ile)
{
    if (at_n < AT_DZIENNIK) {
        at_wpisy[at_n].zapis = zapis;
        at_wpisy[at_n].rejestr = rejestr;
        at_wpisy[at_n].ile = ile;
        at_n++;
    }
}

uint8_t atrapa_dziennik(const at_wpis_t **wpisy)
{
    *wpisy = at_wpisy;
    return at_n;
}

void atrapa_dziennik_zeruj(void)
{
    at_n = 0;
}

/* ---- interfejs magistrali ---- */

void mag_init(void)
{
}

uint8_t mag_czytaj(uint8_t uklad, uint8_t rejestr, uint8_t *bufor, uint8_t n)
{
    uint8_t i;

    at_zapisz_wpis(0, rejestr, n);
    if (uklad != at_adres || at_usterka == AT_BRAK) {
        return MAG_BRAK;
    }
    if (at_usterka == AT_URWANA && rejestr == BMP280_DANE) {
        return MAG_CZAS;
    }
    for (i = 0; i < n; i++) {
        bufor[i] = atrapa_rejestr(rejestr++);           /* adres rośnie sam; po 0xFF jest 0x00 */
    }
    return MAG_OK;
}

uint8_t mag_zapisz(uint8_t uklad, uint8_t rejestr, uint8_t wartosc)
{
    uint8_t osrs_p;

    at_zapisz_wpis(1, rejestr, wartosc);
    if (uklad != at_adres || at_usterka == AT_BRAK) {
        return MAG_BRAK;
    }
    switch (rejestr) {
    case BMP280_RESET:
        if (wartosc == BMP280_RESET_SLOWO) {            /* inne wartości nic nie robią */
            at_po_resecie();
        }
        break;
    case BMP280_CTRL_MEAS:
        if (at_mierzy != 0U) {
            break;                      /* w czasie pomiaru zmiana trybu nie działa od razu */
        }
        at_ctrl = wartosc;
        if ((wartosc & BMP280_MODE_MASKA) == 0x01U || (wartosc & BMP280_MODE_MASKA) == 0x02U) {
            osrs_p = (uint8_t)((wartosc & BMP280_OSRS_P_MASKA) >> BMP280_OSRS_P_POZ);
            at_mierzy = CZAS_POMIARU[(osrs_p > 5U) ? 5U : osrs_p];
        }
        break;
    case BMP280_CONFIG:
        at_config = wartosc;
        break;
    default:                            /* rejestry tylko do odczytu: zapis bez skutku */
        break;
    }
    return MAG_OK;
}
