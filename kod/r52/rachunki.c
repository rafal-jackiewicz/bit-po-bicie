/* Rozdział 52: wydruki do tekstu rozdziału. Program nie używa sprzętu poza UART-em zestawu,
   więc wynik jest taki sam na każdym układzie.
     A – pakowanie i rozpakowywanie pól (52.2)
     B – ramka pytania i odpowiedzi, CRC całej ramki (52.1)
     C – stałe sterownika złożone z pól noty BMP280 (52.4)
     D – przykład rachunkowy z noty: kalibracja, wartości surowe, temperatura, ciśnienie */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "pola.h"
#include "ramka.h"
#include "bmp280_rej.h"
#include "bmp280_rachunek.h"
#include "bmp280_rachunek64.h"
#include "bmp280.h"
#include "atrapa.h"

static uint8_t b[RAMKA_MAX];
static bmp280_kal_t kal;

static void wyslij_ze_znakiem(int32_t x)
{
    wyslij_znak(' ');
    if (x < 0) {
        wyslij_znak('-');
        x = -x;
    }
    wyslij_liczbe((uint32_t)x, 0);
}

static void czesc_a(void)
{
    wyslij_tekst("A: pola\r\n  0x1234 mlodszy pierwszy:");
    wstaw16_le(b, 0x1234U);
    wyslij_bajty(b, 2);
    wyslij_tekst("   starszy pierwszy:");
    wstaw16_be(b, 0x1234U);
    wyslij_bajty(b, 2);
    wyslij_tekst("\r\n  100653 w 24 bitach:");
    wstaw24_le(b, 100653UL);
    wyslij_bajty(b, 3);
    wyslij_tekst("   z powrotem: ");
    wyslij_liczbe(wez24_le(b), 0);
    wyslij_tekst("\r\n  -1000 w 16 bitach:");
    wstaw16_le(b, (uint16_t)-1000);
    wyslij_bajty(b, 2);
    wyslij_tekst("   bez znaku: ");
    wyslij_liczbe(wez16_le(b), 0);
    wyslij_tekst("   ze znakiem:");
    wyslij_ze_znakiem(wez16s_le(b));
    wyslij_tekst("\r\n");
}

static uint16_t crc_calosci(const uint8_t *r, uint8_t n)
{
    uint16_t crc = 0xFFFFU;
    uint8_t i;

    for (i = 0; i < n; i++) {
        crc = crc16_krok(crc, r[i]);
    }
    return crc;
}

static void wyslij_crc(uint16_t crc)
{
    wyslij_hex8((uint8_t)(crc >> 8));
    wyslij_hex8((uint8_t)crc);
}

static void czesc_b(void)
{
    uint8_t d[8], n;

    wyslij_tekst("B: ramki\r\n  pytanie  :");
    n = ramka_zloz(b, 0x52U, 7, 2, d, 0);
    wyslij_bajty(b, n);
    wyslij_tekst("\r\n  odpowiedz:");
    wstaw16_le(&d[0], 1);
    wstaw16_le(&d[2], (uint16_t)2508);
    wstaw24_le(&d[4], 100653UL);
    d[7] = 0x07U;
    n = ramka_zloz(b, 0x52U, 7, (uint8_t)(2U | TYP_ODPOWIEDZ), d, 8);
    wyslij_bajty(b, n);
    wyslij_tekst("\r\n  CRC calej ramki: ");
    wyslij_crc(crc_calosci(b, n));
    b[6] ^= 0x10U;                              /* jeden przekłamany bit */
    wyslij_tekst("   po zmianie jednego bitu: ");
    wyslij_crc(crc_calosci(b, n));
    wyslij_tekst("\r\n");
}

static void czesc_c(void)
{
    uint8_t i;

    wyslij_tekst("C: stale\r\n  ctrl_meas dla pieciu nastaw:");
    wyslij_bajty(BMP280_N_CTRL, BMP280_N_ILE);
    wyslij_tekst("\r\n  config z filtrem 4:");
    b[0] = (uint8_t)((unsigned)BMP280_FILTR_4 << BMP280_FILTR_POZ);
    wyslij_bajty(b, 1);
    wyslij_tekst("\r\n  SPI, rejestr F7: odczyt");
    b[0] = BMP280_SPI_ODCZYT(BMP280_DANE);
    b[1] = BMP280_SPI_ZAPIS(BMP280_DANE);
    wyslij_bajty(&b[0], 1);
    wyslij_tekst(", zapis");
    wyslij_bajty(&b[1], 1);
    wyslij_tekst("\r\n  kalibracja:");
    atrapa_init(BMP280_ADRES_SDO_0);
    for (i = 0; i < BMP280_KALIBRACJA_N; i++) {
        b[i] = atrapa_rejestr((uint8_t)(BMP280_KALIBRACJA + i));
    }
    wyslij_bajty(b, 12);
    wyslij_tekst("\r\n             ");
    wyslij_bajty(&b[12], 12);
    wyslij_tekst("\r\n");
    bmp280_kal_rozpakuj(&kal, b);
}

static void czesc_d(void)
{
    static const uint8_t surowe[6] = { 0x65, 0x5A, 0xC0, 0x7E, 0xED, 0x00 };
    uint32_t sp, st, p, q;
    int32_t t_fine;

    wyslij_tekst("D: przyklad z noty\r\n  T:");
    wyslij_ze_znakiem(kal.t1);
    wyslij_ze_znakiem(kal.t2);
    wyslij_ze_znakiem(kal.t3);
    wyslij_tekst("\r\n  P:");
    wyslij_ze_znakiem(kal.p1);
    wyslij_ze_znakiem(kal.p2);
    wyslij_ze_znakiem(kal.p3);
    wyslij_ze_znakiem(kal.p4);
    wyslij_ze_znakiem(kal.p5);
    wyslij_ze_znakiem(kal.p6);
    wyslij_ze_znakiem(kal.p7);
    wyslij_ze_znakiem(kal.p8);
    wyslij_ze_znakiem(kal.p9);
    sp = bmp280_surowy(&surowe[0]);
    st = bmp280_surowy(&surowe[3]);
    wyslij_tekst("\r\n  surowe: cisnienie ");
    wyslij_liczbe(sp, 0);
    wyslij_tekst(", temperatura ");
    wyslij_liczbe(st, 0);
    t_fine = bmp280_t_fine(&kal, (int32_t)st);
    wyslij_tekst("\r\n  t_fine ");
    wyslij_liczbe((uint32_t)t_fine, 0);
    wyslij_tekst(", temperatura ");
    wyslij_setne(bmp280_temperatura(t_fine));
    wyslij_tekst(" C\r\n  cisnienie, rachunek 32-bitowy: ");
    p = bmp280_cisnienie(&kal, t_fine, (int32_t)sp);
    wyslij_liczbe(p, 0);
    wyslij_tekst(" Pa\r\n  cisnienie, rachunek 64-bitowy: ");
    q = bmp280_cisnienie_64(&kal, t_fine, (int32_t)sp);
    wyslij_liczbe(q, 0);
    wyslij_tekst(" / 256 = ");
    wyslij_liczbe(q >> 8, 0);
    wyslij_znak(',');
    wyslij_liczbe(((q & 0xFFU) * 100UL) >> 8, 2);       /* części setne, obcięte */
    wyslij_tekst(" Pa\r\n");
}

int main(void)
{
    start_init();
    czesc_a();
    czesc_b();
    czesc_c();
    czesc_d();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
