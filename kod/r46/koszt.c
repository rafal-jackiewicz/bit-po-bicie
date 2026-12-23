/* Rozdział 46.8: ile trwa jeden krok regulatora. 2000 wywołań każdej funkcji, czas mierzy
   licznik przerwań 1 ms. Każda funkcja ma własne opakowanie (-> 45.9). */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "sekcja.h"
#include "tyk.h"
#include "pid.h"
#include "obiekt.h"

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

static regulator_t reg;
static regulator_przyr_t reg_przyr;
static obiekt_t ob;

static int16_t f_pid(int16_t zadana, int16_t pomiar)
{
    return pid_krok(&reg, zadana, pomiar);
}

static int16_t f_przyr(int16_t zadana, int16_t pomiar)
{
    return pid_przyr_krok(&reg_przyr, zadana, pomiar);
}

static int16_t f_obiekt(int16_t moc)
{
    return obiekt_krok(&ob, moc);
}

static uint16_t licz(uint8_t wariant, uint16_t n)
{
    int16_t zadana = (int16_t)(6000U + (n & 0xFFU));
    int16_t pomiar = (int16_t)(5500U + ((n * 37U) & 0x3FFU));

    switch (wariant) {
    case 0:  return (uint16_t)(zadana + pomiar);
    case 1:  return (uint16_t)f_pid(zadana, pomiar);
    case 2:  return (uint16_t)f_pid(zadana, pomiar);
    case 3:  return (uint16_t)f_przyr(zadana, pomiar);
    default: return (uint16_t)f_obiekt((int16_t)(pomiar << 2));
    }
}

int main(void)
{
    static const char *const nazwy[] = {
        "same argumenty        ", "pid_krok, bez filtru  ", "pid_krok, filtr k = 2 ",
        "pid_przyr_krok        ", "obiekt_krok           " };
    uint8_t wariant;
    uint16_t n, start, czas, suma;

    start_init();
    tyk_init();
    PRZERWANIA_WLACZ();
    wyslij_tekst("kolumny: funkcja, liczba wywolan, czas [ms], suma kontrolna\r\n");
    for (wariant = 0; wariant < 5U; wariant++) {
        pid_init(&reg, 13978, 7455, 6290, 5500);
        reg.d_k = (uint8_t)((wariant == 2U) ? 2U : 0U);
        pid_przyr_init(&reg_przyr, 13978, 7455, 6290, 5500);
        obiekt_init(&ob, 2500);
        suma = 0;
        start = teraz();
        for (n = 0; n < 2000U; n++) {
            suma = (uint16_t)(suma + licz(wariant, n));
        }
        czas = (uint16_t)(teraz() - start);     /* różnica modulo 2^16 (-> 16.5) */
        wyslij_tekst("  ");
        wyslij_tekst(nazwy[wariant]);
        wyslij_tekst("  2000  ");
        wyslij_liczbe(czas);
        wyslij_tekst("  ");
        wyslij_liczbe(suma);
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
