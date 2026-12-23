/* Rozdział 32: rachunki PWM bez sprzętu – te same wyniki na czterech układach.
   Nastawy z procentów i z formatu Q, jasność, serwomechanizm, napięcie średnie,
   kompromis między częstotliwością a rozdzielczością, kod czasu martwego. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "wypelnienie.h"
#include "martwy.h"

static const uint8_t PROCENTY[] = { 0, 1, 25, 33, 50, 75, 99, 100 };
static const uint16_t Q15[] = { 0x0000, 0x2000, 0x4000, 0x5555, 0x8000 };
static const uint8_t JASNOSCI[] = { 0, 16, 64, 128, 255 };
static const uint8_t KATY[] = { 0, 45, 90, 135, 180 };
static const uint32_t F_PWM[] = { 100UL, 1000UL, 20000UL, 62500UL, 250000UL };
static const uint16_t TAKTY[] = { 8, 24, 72, 200, 300, 1000 };

#define ILE(t)      ((uint8_t)(sizeof(t) / sizeof((t)[0])))
#define F_CLK       16000000UL

static void hex2(uint8_t b)
{
    static const char CYFRY[] = "0123456789ABCDEF";

    wyslij_znak(CYFRY[b >> 4]);
    wyslij_znak(CYFRY[b & 0x0F]);
}

static uint8_t bity(uint32_t kroki)     /* największe n, dla którego 2^n <= kroki */
{
    uint8_t n = 0;

    while (kroki > 1UL) {
        kroki >>= 1;
        n++;
    }
    return n;
}

int main(void)
{
    uint8_t i;

    start_init();

    wyslij_tekst("procent: nastawa dla okresu 256; 1000; 20000\r\n");
    for (i = 0; i < ILE(PROCENTY); i++) {
        wyslij_liczbe(PROCENTY[i]);
        wyslij_tekst(": ");
        wyslij_liczbe(pwm_z_procentow(PROCENTY[i], 256));
        wyslij_tekst("; ");
        wyslij_liczbe(pwm_z_procentow(PROCENTY[i], 1000));
        wyslij_tekst("; ");
        wyslij_liczbe(pwm_z_procentow(PROCENTY[i], 20000));
        wyslij_tekst("\r\n");
    }

    wyslij_tekst("Q1.15: nastawa dla okresu 1000\r\n");
    for (i = 0; i < ILE(Q15); i++) {
        hex2((uint8_t)(Q15[i] >> 8));
        hex2((uint8_t)Q15[i]);
        wyslij_tekst(": ");
        wyslij_liczbe(pwm_z_q15(Q15[i], 1000));
        wyslij_tekst("\r\n");
    }

    wyslij_tekst("jasnosc: nastawa 16-bitowa\r\n");
    for (i = 0; i < ILE(JASNOSCI); i++) {
        wyslij_liczbe(JASNOSCI[i]);
        wyslij_tekst(": ");
        wyslij_liczbe(jasnosc_na_wypelnienie(JASNOSCI[i]));
        wyslij_tekst("\r\n");
    }

    wyslij_tekst("kat: impuls [us]\r\n");
    for (i = 0; i < ILE(KATY); i++) {
        wyslij_liczbe(KATY[i]);
        wyslij_tekst(": ");
        wyslij_liczbe(serwo_impuls_us(KATY[i]));
        wyslij_tekst("\r\n");
    }

    wyslij_tekst("srednia przy 5000 mV, nastawa 250 z 1000: ");
    wyslij_liczbe(srednia_mv(250, 1000, 5000));
    wyslij_tekst(" mV\r\n");

    wyslij_tekst("f_PWM [Hz] przy 16 MHz: kroki; pelne bity\r\n");
    for (i = 0; i < ILE(F_PWM); i++) {
        wyslij_liczbe(F_PWM[i]);
        wyslij_tekst(": ");
        wyslij_liczbe(F_CLK / F_PWM[i]);
        wyslij_tekst("; ");
        wyslij_liczbe(bity(F_CLK / F_PWM[i]));
        wyslij_tekst("\r\n");
    }

    wyslij_tekst("czas martwy [takty]: kod DTG; takty naprawde\r\n");
    for (i = 0; i < ILE(TAKTY); i++) {
        wyslij_liczbe(TAKTY[i]);
        wyslij_tekst(": ");
        hex2(dtg_z_taktow(TAKTY[i]));
        wyslij_tekst("; ");
        wyslij_liczbe(takty_z_dtg(dtg_z_taktow(TAKTY[i])));
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
