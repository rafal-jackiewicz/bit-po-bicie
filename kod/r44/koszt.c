/* Rozdział 44.10: koszt jednego kroku filtru na czterech rdzeniach.
   Każdy filtr przetwarza 2000 próbek; czas mierzy licznik przerwań 1 ms. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "sekcja.h"
#include "tyk.h"
#include "filtry.h"
#include "fir_wsp.h"
#include "sygnal.h"

#if defined(__SDCC)
#define W_XDATA     __xdata
#else
#define W_XDATA
#endif

#define PROBEK      2000U

static volatile uint16_t milisekundy;

void tyk_przerwanie(void)               /* wykonuje się w przerwaniu, co 1 ms */
{
    milisekundy++;
}

static uint16_t teraz(void)
{
    sekcja_t s;
    uint16_t t;

    SEKCJA_START(s);                    /* 16 bitów na rdzeniu 8-bitowym: atomowo (-> 17.6) */
    t = milisekundy;
    SEKCJA_KONIEC(s);
    return t;
}

static W_XDATA kroczaca_t kr;
static W_XDATA wykl_t wy;
static W_XDATA fir_t fi;
static W_XDATA int16_t okno[5];

/* Jeden krok wybranego filtru; wariant 0 to sam generator sygnału (koszt do odjęcia) */
static int16_t krok(uint8_t wariant, int16_t x)
{
    switch (wariant) {
    case 0:  return x;
    case 1:  return (int16_t)kroczaca_krok(&kr, (uint16_t)x);
    case 2:  return wykl_krok(&wy, x);
    case 3:  return fir_krok(&fi, fir_wsp, FIR_N, x);
    case 4:  okno[2] = okno[1];
             okno[1] = okno[0];
             okno[0] = x;
             return mediana3(okno[0], okno[1], okno[2]);
    default: okno[4] = okno[3];
             okno[3] = okno[2];
             okno[2] = okno[1];
             okno[1] = okno[0];
             okno[0] = x;
             return mediana5(okno);
    }
}

int main(void)
{
    static const char *const nazwy[] = { "sam sygnal        ", "srednia kroczaca 8",
                                         "wykladniczy k=3   ", "FIR 7, Q15        ",
                                         "mediana z 3       ", "mediana z 5       " };
    uint8_t wariant;
    uint16_t n, start, czas;
    uint32_t suma;

    start_init();
    tyk_init();
    PRZERWANIA_WLACZ();
    wyslij_tekst("czas 2000 probek [ms]\r\n");
    for (wariant = 0; wariant < 6U; wariant++) {
        szum_od_nowa();
        kroczaca_init(&kr, 1000);
        wykl_init(&wy, 3, 1000);
        fir_init(&fi, 1000);
        for (n = 0; n < 5U; n++) {
            okno[n] = 1000;
        }
        suma = 0;
        start = teraz();
        for (n = 0; n < PROBEK; n++) {
            suma += (uint16_t)krok(wariant, (int16_t)(1000 + szum()));
        }
        czas = (uint16_t)(teraz() - start);     /* różnica modulo 2^16 (-> 16.5) */
        wyslij_tekst("  ");
        wyslij_tekst(nazwy[wariant]);
        wyslij_tekst("  ");
        wyslij_liczbe(czas);
        wyslij_tekst("  suma ");
        wyslij_liczbe(suma);
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
