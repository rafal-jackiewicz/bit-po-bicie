/* Rozdział 35.1–35.5: rachunki bez sprzętu.
   1. Bajt adresowy. 2. I2C programowe na tle modelu magistrali z dwoma układami.
   3. Nastawy zegara w czterech rodzinach. 4. Rezystory podciągające. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "nastawy_i2c.h"
#include "model_i2c.h"

static void wyslij_hex(uint8_t x)
{
    static const char CYFRY[] = "0123456789ABCDEF";

    wyslij_znak(CYFRY[x >> 4]);
    wyslij_znak(CYFRY[x & 0x0FU]);
}

/* --- Linie I2C programowego prowadzą do modelu, a nie do pinów --------------------------- */
#if defined(__SDCC)
#define W_XDATA     __xdata                 /* 8051: duże zmienne do pamięci rozszerzonej (-> 22.7) */
#else
#define W_XDATA
#endif

static W_XDATA magistrala_t m;
static W_XDATA char slad_scl[48], slad_sda[48];     /* stan linii po każdej zmianie */
static uint8_t slad_n, slad_wlaczony;
static uint16_t takty;                      /* liczba zboczy narastających SCL */

static void linie(uint8_t sda, uint8_t scl)
{
    if (scl && !m.nad_scl) {
        takty++;
    }
    m.nad_sda = sda;
    m.nad_scl = scl;
    magistrala_zmiana(&m);
    if (slad_wlaczony && slad_n < 47) {
        slad_scl[slad_n] = m.scl ? '1' : '0';
        slad_sda[slad_n] = m.sda ? '1' : '0';
        slad_n++;
    }
}

#define I2C_SDA(poziom)     linie((uint8_t)((poziom) != 0), m.nad_scl)
#define I2C_SCL(poziom)     linie(m.nad_sda, (uint8_t)((poziom) != 0))
#define I2C_SDA_CZYTAJ()    (m.sda)
#define I2C_SCL_CZYTAJ()    (m.scl)
#define I2C_ZWLOKA()
#include "i2c_prog.h"
#include "i2c_wymiana.h"

static void wyslij_wynik(uint8_t wynik)
{
    static const char *const NAZWY[] = { "OK", "BRAK UKLADU", "ODMOWA", "CZAS" };

    wyslij_tekst(NAZWY[wynik]);
}

static void wyslij_polowki(int16_t t)       /* połówki stopnia jako liczba z jedną cyfrą po przecinku */
{
    if (t < 0) {
        wyslij_znak('-');
        t = (int16_t)-t;
    }
    wyslij_liczbe((uint32_t)(t / 2));
    wyslij_tekst((t & 1) ? ",5" : ",0");
}

static void temperatura(uint8_t adres)
{
    uint8_t bufor[2], wynik;

    takty = 0;
    wynik = i2c_czytaj_rejestry(adres, 0, bufor, 2);
    wyslij_tekst("temperatura z ");
    wyslij_hex(adres);
    wyslij_tekst(": ");
    wyslij_wynik(wynik);
    if (wynik == I2C_OK) {
        wyslij_tekst(", bajty ");
        wyslij_hex(bufor[0]);
        wyslij_znak(' ');
        wyslij_hex(bufor[1]);
        wyslij_tekst(", ");
        wyslij_polowki(lm75_polowki(bufor[0], bufor[1]));
        wyslij_tekst(" C, taktow SCL: ");
        wyslij_liczbe(takty);
    }
    wyslij_tekst("\r\n");
}

static void nastawa(const char *nazwa, uint32_t wartosc, uint32_t f_scl)
{
    wyslij_tekst("  ");
    wyslij_tekst(nazwa);
    wyslij_liczbe(wartosc);
    wyslij_tekst(", f_SCL = ");
    wyslij_liczbe(f_scl);
    wyslij_tekst(" Hz\r\n");
}

static void nastawy(uint32_t f_scl)
{
    uint32_t n;

    wyslij_tekst("f_SCL <= ");
    wyslij_liczbe(f_scl);
    wyslij_tekst(" Hz\r\n");
    n = MSSPEED_Z(24000000UL, f_scl);
    nastawa("STC8H 24 MHz: MSSPEED = ", n, MSSPEED_F_SCL(24000000UL, n));
    n = TWBR_Z(16000000UL, f_scl);
    nastawa("ATmega 16 MHz: TWBR = ", n, TWBR_F_SCL(16000000UL, n));
    n = SSPADD_Z(16000000UL, f_scl);
    nastawa("PIC18 16 MHz: SSPADD = ", n, SSPADD_F_SCL(16000000UL, n));
    if (f_scl <= 100000UL) {
        n = CCR_STD_Z(8000000UL, f_scl);
        nastawa("STM32 8 MHz: CCR = ", n, 8000000UL / (2UL * n));
        n = CCR_STD_Z(36000000UL, f_scl);
        nastawa("STM32 36 MHz: CCR = ", n, 36000000UL / (2UL * n));
    } else {
        n = CCR_FAST_Z(8000000UL, f_scl);
        nastawa("STM32 8 MHz: CCR = ", n, 8000000UL / (3UL * n));
        n = CCR_FAST_Z(36000000UL, f_scl);
        nastawa("STM32 36 MHz: CCR = ", n, 36000000UL / (3UL * n));
    }
}

static void rezystory(uint16_t t_r_ns)
{
    static const uint16_t POJEMNOSCI[] = { 50, 100, 200, 400 };
    uint8_t i;

    wyslij_tekst("czas narastania ");
    wyslij_liczbe(t_r_ns);
    wyslij_tekst(" ns:");
    for (i = 0; i < 4; i++) {
        wyslij_tekst("  ");
        wyslij_liczbe(POJEMNOSCI[i]);
        wyslij_tekst(" pF -> ");
        wyslij_liczbe(r_max_om(t_r_ns, POJEMNOSCI[i]));
    }
    wyslij_tekst(" om\r\n");
}

int main(void)
{
    uint8_t adres, wynik, bufor[2];

    start_init();
    m.nad_sda = m.nad_scl = m.sda = m.scl = 1;
    m.uklad[0].adres = 0x48;
    m.uklad[0].sda = 1;
    m.uklad[0].pamiec[0][0] = 0x19;     /* +25,5 stopnia */
    m.uklad[0].pamiec[0][1] = 0x80;
    m.uklad[1].adres = 0x4B;
    m.uklad[1].sda = 1;
    m.uklad[1].pamiec[0][0] = 0xF5;     /* -10,5 stopnia */
    m.uklad[1].pamiec[0][1] = 0x80;

    wyslij_tekst("adres 48: bajt zapisu ");
    wyslij_hex(I2C_ZAPIS(0x48));
    wyslij_tekst(", bajt odczytu ");
    wyslij_hex(I2C_ODCZYT(0x48));
    wyslij_tekst("\r\n");

    slad_wlaczony = 1;                  /* przebieg: START, bajt 0x90, potwierdzenie, STOP */
    wynik = i2c_obecny(0x48);
    slad_wlaczony = 0;
    slad_scl[slad_n] = 0;
    slad_sda[slad_n] = 0;
    wyslij_tekst("SCL ");
    wyslij_tekst(slad_scl);
    wyslij_tekst("\r\nSDA ");
    wyslij_tekst(slad_sda);
    wyslij_tekst("\r\n");

    wyslij_tekst("uklady na magistrali:");
    for (adres = 0x08; adres <= 0x77; adres++) {
        if (i2c_obecny(adres)) {
            wyslij_znak(' ');
            wyslij_hex(adres);
        }
    }
    wyslij_tekst("\r\n");

    temperatura(0x48);
    temperatura(0x4B);
    temperatura(0x50);

    wyslij_tekst("zapis konfiguracji 48: ");
    wyslij_wynik(i2c_zapisz_rejestr(0x48, 1, 0x02));
    wynik = i2c_czytaj_rejestry(0x48, 1, bufor, 1);
    wyslij_tekst(", odczyt: ");
    wyslij_wynik(wynik);
    wyslij_znak(' ');
    wyslij_hex(bufor[0]);
    wyslij_tekst("\r\nzapis temperatury 48: ");
    wyslij_wynik(i2c_zapisz_rejestr(0x48, 0, 0x55));
    wyslij_tekst("\r\n");

    nastawy(100000UL);
    nastawy(400000UL);
    wyslij_tekst("TRISE: 8 MHz ");
    wyslij_liczbe(TRISE_Z(8UL, 1000UL));
    wyslij_tekst(" i ");
    wyslij_liczbe(TRISE_Z(8UL, 300UL));
    wyslij_tekst(", 36 MHz ");
    wyslij_liczbe(TRISE_Z(36UL, 1000UL));
    wyslij_tekst(" i ");
    wyslij_liczbe(TRISE_Z(36UL, 300UL));
    wyslij_tekst("\r\n");

    wyslij_tekst("R_min: 5 V -> ");
    wyslij_liczbe(r_min_om(5000));
    wyslij_tekst(" om, 3,3 V -> ");
    wyslij_liczbe(r_min_om(3300));
    wyslij_tekst(" om\r\nR_max:\r\n");
    rezystory(1000);
    rezystory(300);
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
