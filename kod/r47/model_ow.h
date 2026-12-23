/* Rozdział 47.6: model czujnika DS18B20 do prób bez sprzętu. Czas płynie tylko w makrze
   OW_CZEKAJ(); model pilnuje granic czasowych z noty katalogowej i liczy ich naruszenia. */
#ifndef MODEL_OW_H
#define MODEL_OW_H
#include <stdint.h>

static uint32_t mo_czas;            /* czas modelu w mikrosekundach */
static uint32_t mo_zbocze;          /* chwila ostatniego ściągnięcia linii przez układ nadrzędny */
static uint32_t mo_zero_od, mo_zero_do;     /* okno, w którym czujnik trzyma linię w zerze */
static uint8_t mo_nadrzedny_niski;
static uint8_t mo_tryb;             /* 0: czeka na reset, 1: odbiera rozkaz, 2: nadaje pamięć */
static uint8_t mo_bajt, mo_bitow, mo_nr;
static uint8_t mo_odczyt;          /* 1: bieżąca szczelina jest szczeliną odczytu */
static uint8_t mo_pamiec[9];
static uint8_t mo_bledy;            /* naruszenia czasów */
static uint8_t mo_odlaczony;        /* 1: czujnika nie ma na magistrali */
static uint8_t mo_przeklamanie;     /* numer bitu odpowiedzi do odwrócenia, 0 = brak */
static int16_t mo_kod = 0x0550;     /* po włączeniu zasilania: +85 st. C */
static int16_t mo_nowy_kod = 0x0550;

static void mo_ustaw_temperature(int16_t kod)   /* wynik następnego pomiaru */
{
    mo_nowy_kod = kod;
}

static void mo_niski(void)
{
    if (mo_tryb != 0U && mo_czas - mo_zbocze < 61UL) {
        mo_bledy++;                 /* szczelina krótsza niż 60 us + 1 us przerwy */
    }
    mo_nadrzedny_niski = 1;
    mo_zbocze = mo_czas;
    mo_odczyt = (uint8_t)(mo_tryb == 2U);
    if (mo_tryb == 2U && !mo_odlaczony) {
        uint8_t bit = (uint8_t)((mo_pamiec[mo_nr] >> mo_bitow) & 1U);

        if (mo_przeklamanie && --mo_przeklamanie == 0U) {
            bit ^= 1U;
        }
        if (bit == 0U) {
            mo_zero_od = mo_czas;   /* zero: czujnik przedłuża stan niski */
            mo_zero_do = mo_czas + 30UL;
        }
        if (++mo_bitow == 8U) {
            mo_bitow = 0;
            if (++mo_nr == 9U) {
                mo_tryb = 0;
            }
        }
    }
}

static void mo_zwolnij(void)
{
    uint32_t niski = mo_czas - mo_zbocze;
    uint8_t i;

    mo_nadrzedny_niski = 0;
    if (mo_odlaczony) {
        return;
    }
    if (niski >= 480UL) {                       /* reset: impuls obecności */
        mo_zero_od = mo_czas + 30UL;
        mo_zero_do = mo_czas + 150UL;
        mo_tryb = 1;
        mo_bajt = 0;
        mo_bitow = 0;
    } else if (mo_tryb == 1U) {                 /* bit rozkazu: czujnik próbkuje 15–60 us */
        if (niski > 15UL && niski < 60UL) {
            mo_bledy++;                         /* ani zero, ani jedynka */
        }
        mo_bajt >>= 1;
        if (niski <= 15UL) {
            mo_bajt |= 0x80U;
        }
        if (++mo_bitow == 8U) {
            mo_bitow = 0;
            if (mo_bajt == 0x44U) {             /* pomiar: nowa temperatura do pamięci */
                mo_kod = mo_nowy_kod;
                mo_tryb = 0;
            } else if (mo_bajt == 0xBEU) {
                mo_pamiec[0] = (uint8_t)mo_kod;
                mo_pamiec[1] = (uint8_t)((uint16_t)mo_kod >> 8);
                mo_pamiec[2] = 0x4B;            /* progi alarmu: +75 i +70 st. C */
                mo_pamiec[3] = 0x46;
                mo_pamiec[4] = 0x7F;            /* konfiguracja: 12 bitów */
                mo_pamiec[5] = 0xFF;
                mo_pamiec[6] = 0x0C;
                mo_pamiec[7] = 0x10;
                mo_pamiec[8] = 0;
                for (i = 0; i < 8U; i++) {      /* CRC: tu liczone bit po bicie wiadomości */
                    uint8_t b = mo_pamiec[i], k;

                    for (k = 0; k < 8U; k++) {
                        uint8_t r = (uint8_t)((mo_pamiec[8] ^ b) & 1U);

                        mo_pamiec[8] >>= 1;
                        if (r) {
                            mo_pamiec[8] ^= 0x8CU;
                        }
                        b >>= 1;
                    }
                }
                mo_nr = 0;
                mo_tryb = 2;
            }
        }
    } else if (mo_odczyt && niski >= 15UL) {
        mo_bledy++;                             /* szczelina odczytu: zwolnij przed 15 us */
    }
}

static uint8_t mo_stan(void)
{
    if (mo_nadrzedny_niski) {
        return 0;
    }
    if (mo_odczyt && mo_czas - mo_zbocze > 15UL) {
        mo_bledy++;                 /* dane czujnika są ważne tylko przez 15 us od zbocza */
    }
    return (uint8_t)!(mo_czas >= mo_zero_od && mo_czas < mo_zero_do);
}

#define OW_NISKI()      mo_niski()
#define OW_ZWOLNIJ()    mo_zwolnij()
#define OW_STAN()       mo_stan()
#define OW_CZEKAJ(us)   (mo_czas += (us))

#endif
