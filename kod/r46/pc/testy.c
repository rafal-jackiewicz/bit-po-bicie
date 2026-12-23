/* Rozdział 46: testy regulatora na PC (-> 19.6).
   Budowanie i uruchomienie: make pc. Kompilujemy z -fsanitize=undefined, więc każde
   przepełnienie liczby ze znakiem zatrzymuje program z komunikatem. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "pid.h"
#include "obiekt.h"

static int bledy;

static void sprawdz(int warunek, const char *opis)
{
    if (!warunek) {
        printf("BLAD: %s\n", opis);
        bledy++;
    }
}

static uint32_t los_stan = 2463534242UL;

static uint32_t los(void)               /* xorshift 32-bitowy */
{
    los_stan ^= los_stan << 13;
    los_stan ^= los_stan >> 17;
    los_stan ^= los_stan << 5;
    return los_stan;
}

/* Wzorzec: ten sam algorytm na liczbach double, bez zaokrągleń współczynników i składników */
typedef struct {
    double kp, ki, kd, calka, y_poprz;
} wzorzec_t;

static double wzorzec_krok(wzorzec_t *w, double zadana, double pomiar)
{
    double e = zadana - pomiar, p = w->kp * e, d = -w->kd * (pomiar - w->y_poprz);
    double calka = w->calka + w->ki * e, wy;

    w->y_poprz = pomiar;
    if (calka < 0.0) {
        calka = 0.0;
    } else if (calka > 32767.0) {
        calka = 32767.0;
    }
    wy = p + calka + d;
    if (wy > 32767.0) {
        wy = 32767.0;
        if (e > 0.0) {
            calka = w->calka;
        }
    } else if (wy < 0.0) {
        wy = 0.0;
        if (e < 0.0) {
            calka = w->calka;
        }
    }
    w->calka = calka;
    return wy;
}

/* 1. Regulator całkowity i wzorzec sterują dwiema jednakowymi grzałkami */
static void test_wzorzec(void)
{
    regulator_t r;
    wzorzec_t w = { 54.6, 54.6 * 0.5 / 15.0, 54.6 * 3.6 / 0.5, 0.0, 2500.0 };
    obiekt_t o1, o2;
    int16_t y1 = 2500, y2 = 2500;
    int n, dy_max = 0;

    pid_init(&r, 0, 0, 0, 2500);
    sprawdz(pid_nastawy(&r, 13978, 15000UL, 3600UL, 500), "nastawy");
    sprawdz(r.ki == 7455 && r.kd == 6290, "wartosci nastaw");
    obiekt_init(&o1, 2500);
    obiekt_init(&o2, 2500);
    for (n = 0; n < 2400; n++) {
        if (n == 1200) {
            o1.zaklocenie = o2.zaklocenie = 1000;
        }
        y1 = obiekt_krok(&o1, pid_krok(&r, 6000, y1));
        y2 = obiekt_krok(&o2, (int16_t)lround(wzorzec_krok(&w, 6000.0, y2)));
        if (abs(y1 - y2) > dy_max) {
            dy_max = abs(y1 - y2);
        }
    }
    printf("1. wzorzec double: najwieksza roznica temperatur %d (0,01 st. C)\n", dy_max);
    sprawdz(dy_max <= 5, "regulator odbiega od wzorca");
}

/* 2. Skrajne i losowe argumenty: wyjście zawsze w granicach, całka w granicach, bez przepełnień */
static void test_skrajne(void)
{
    static const int16_t skraj[] = { -32768, -32767, -1, 0, 1, 32767 };
    regulator_t r;
    regulator_przyr_t rp;
    long n;
    int ochrona, k;

    for (ochrona = 0; ochrona < 3; ochrona++) {
        for (k = 0; k <= (int)PID_D_K_MAX; k++) {
            pid_init(&r, 32767, 32767, 32767, 0);
            pid_przyr_init(&rp, 32767, 32767, 32767, 0);
            r.ochrona = (uint8_t)ochrona;
            r.d_k = (uint8_t)k;
            for (n = 0; n < 400000L; n++) {
                uint32_t x = los();
                int16_t zad = (x & 1U) ? skraj[(x >> 1) % 6U] : (int16_t)(x >> 8);
                int16_t pom = (x & 2U) ? skraj[(x >> 4) % 6U] : (int16_t)(x >> 16);
                int16_t u;

                if ((n & 0xFFFL) == 0L) {       /* co jakiś czas inne współczynniki i granice */
                    r.kp = rp.kp = (int16_t)(los() & 0x7FFFU);
                    r.ki = rp.ki = (int16_t)(los() & 0x7FFFU);
                    r.kd = rp.kd = (int16_t)(los() & 0x7FFFU);
                    r.wy_min = rp.wy_min = (int16_t)-(int16_t)(los() & 0x7FFFU);
                    r.wy_max = rp.wy_max = (int16_t)(los() & 0x7FFFU);
                    r.calka = 0;
                    rp.wy = 0;
                }
                u = pid_krok(&r, zad, pom);
                if (u < r.wy_min || u > r.wy_max) {
                    sprawdz(0, "wyjscie poza granicami");
                    return;
                }
                if (ochrona != 0 && (r.calka < (int32_t)r.wy_min * 4096L
                                     || r.calka > (int32_t)r.wy_max * 4096L)) {
                    sprawdz(0, "calka poza granicami");
                    return;
                }
                u = pid_przyr_krok(&rp, zad, pom);
                if (u < rp.wy_min || u > rp.wy_max) {
                    sprawdz(0, "wyjscie przyrostowej poza granicami");
                    return;
                }
            }
        }
    }
    printf("2. skrajne argumenty: 6 milionow krokow, wyjscia i calka w granicach\n");
}

/* 3. Bez nasycenia obie postacie dają to samo z dokładnością do zaokrągleń */
static void test_postacie(void)
{
    regulator_t r;
    regulator_przyr_t rp;
    int16_t y = 5000, zad = 5000;
    long n;
    int d_max = 0;

    pid_init(&r, 2560, 2048, 800, y);           /* Kp = 10, ki = 0,5, kd = 50 */
    pid_przyr_init(&rp, 2560, 2048, 800, y);
    r.wy_min = rp.wy_min = -32767;
    r.calka = 0;
    for (n = 0; n < 200000L; n++) {
        int16_t u1, u2;

        if ((n % 50L) == 0L) {
            zad = (int16_t)(5000 + (int16_t)(los() % 201U) - 100);
        }
        y = (int16_t)(y + (zad - y) / 8 + (int16_t)(los() % 7U) - 3);  /* pomiar goni zadaną */
        u1 = pid_krok(&r, zad, y);
        u2 = pid_przyr_krok(&rp, zad, y);
        sprawdz(u1 > -32000 && u1 < 32000, "test 3: wyjscie doszlo do granicy");
        if (abs(u1 - u2) > d_max) {
            d_max = abs(u1 - u2);
        }
    }
    printf("3. pozycyjna i przyrostowa bez nasycenia: najwieksza roznica wyjsc %d\n", d_max);
    sprawdz(d_max <= 2, "postacie sie roznia");
}

/* 4. Całka bez ułamka: łagodny regulator PI zatrzymuje się poniżej wartości zadanej */
static void test_calka(void)
{
    regulator_t r;
    obiekt_t o1, o2;
    int16_t y1 = 2500, y2 = 2500;
    int32_t naiwna = 0;
    long n;

    pid_init(&r, 0, 0, 0, 2500);
    pid_nastawy(&r, 2560, 120000UL, 0, 500);
    obiekt_init(&o1, 2500);
    obiekt_init(&o2, 2500);
    for (n = 0; n < 21600L; n++) {              /* 3 godziny */
        int32_t e = 6000 - y2;

        y1 = obiekt_krok(&o1, pid_krok(&r, 6000, y1));
        naiwna = pid_ogranicz(naiwna + ((r.ki * e) >> PID_KI_Q), 0, 32767);
        y2 = obiekt_krok(&o2, (int16_t)pid_ogranicz(((r.kp * e) >> PID_KP_Q) + naiwna, 0, 32767));
    }
    printf("4. po 3 godzinach: calka w Q12 -> %d, calka bez ulamka -> %d (zadana 6000)\n", y1, y2);
    sprawdz(abs(y1 - 6000) <= 1, "calka Q12 nie doszla do zadanej");
    sprawdz(y2 < 6000 - 5, "calka naiwna miala zostac ponizej zadanej");
}

/* 5. Przejęcie sterowania przez postać przyrostową: wyjście nie skacze */
static void test_przejecie(void)
{
    regulator_przyr_t rp;
    int16_t u;

    pid_przyr_init(&rp, 13978, 7455, 6290, 5000);
    pid_przyr_przejmij(&rp, 6000, 5000, 20000);
    u = pid_przyr_krok(&rp, 6000, 5000);
    printf("5. przejecie przy wyjsciu 20000 i uchybie 1000: pierwszy krok %d\n", u);
    sprawdz(u == 20000 + (int16_t)((7455L * 1000L) >> 12), "skok przy przejeciu");
}

/* 6. Nastawy: zaokrąglenia i odmowa dla wartości spoza formatu */
static void test_nastawy(void)
{
    regulator_t r;

    pid_init(&r, 0, 0, 0, 0);
    sprawdz(pid_nastawy(&r, 256, 1000UL, 1000UL, 1000) && r.ki == 4096 && r.kd == 16, "Kp=1");
    sprawdz(pid_nastawy(&r, 256, 0, 0, 500) && r.ki == 0 && r.kd == 0, "samo P");
    sprawdz(!pid_nastawy(&r, 2560, 100UL, 0, 500), "ki = 50 mialo byc odrzucone");
    sprawdz(!pid_nastawy(&r, 25600, 0, 30000UL, 500), "kd = 6000 mialo byc odrzucone");
    sprawdz(!pid_nastawy(&r, -1, 0, 0, 500), "ujemne Kp mialo byc odrzucone");
    printf("6. nastawy: przeliczenia i kontrola zakresu\n");
}

int main(void)
{
    test_wzorzec();
    test_skrajne();
    test_postacie();
    test_calka();
    test_przejecie();
    test_nastawy();
    printf(bledy ? "BLEDOW: %d\n" : "wszystkie testy zaliczone\n", bledy);
    return bledy != 0;
}
