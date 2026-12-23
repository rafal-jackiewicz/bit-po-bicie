/* Rozdział 46: regulator PID w arytmetyce stałoprzecinkowej.
   Uchyb i pomiar: int16_t w jednostkach czujnika (w przykładach 0,01 st. C).
   Wyjście: int16_t między wy_min i wy_max (w przykładach 0 .. 32767, wypełnienie PWM w Q15).
   Trzy współczynniki mają trzy różne formaty Q, bo bardzo różnią się wielkością (-> 46.5).
   Przesunięcie w prawo liczby ujemnej jest arytmetyczne na wszystkich kompilatorach książki
   (-> 12.11); w lewo liczb ujemnych nie przesuwamy, tylko mnożymy. */
#ifndef PID_H
#define PID_H
#include <stdint.h>

#define PID_KP_Q    8U                  /* kp w formacie Q8.8:  zakres do 128,  krok 1/256  */
#define PID_KI_Q    12U                 /* ki w formacie Q4.12: zakres do 8,    krok 1/4096 */
#define PID_KD_Q    4U                  /* kd w formacie Q12.4: zakres do 2048, krok 1/16   */

#define PID_D_MAX   2047                /* największa różnica pomiarów brana do członu D */
#define PID_D_K_MAX 4U                  /* największa stała filtru członu D */

/* Sposób ochrony całki przed nakręceniem (-> 46.6) */
#define PID_CALKA_SWOBODNA      0U      /* bez ochrony: tylko do pokazania zjawiska */
#define PID_CALKA_OGRANICZONA   1U      /* całka nie wychodzi poza zakres wyjścia */
#define PID_CALKA_WSTRZYMYWANA  2U      /* ograniczona i nie rośnie, gdy wyjście jest nasycone */

static inline int32_t pid_ogranicz(int32_t x, int32_t min, int32_t max)
{
    if (x < min) {
        return min;
    }
    return (x > max) ? max : x;
}

/* ---- 46.5-46.7. Postać pozycyjna ---- */
typedef struct {
    int16_t kp;                         /* Kp,          Q8.8  */
    int16_t ki;                         /* Kp * T / Ti, Q4.12 */
    int16_t kd;                         /* Kp * Td / T, Q12.4 */
    int16_t wy_min, wy_max;             /* granice wyjścia */
    uint8_t d_k;                        /* filtr członu D: 0 = brak, inaczej stała 2^d_k próbek */
    uint8_t ochrona;                    /* PID_CALKA_... */
    int32_t calka;                      /* człon I: suma ki * e, Q12 */
    int32_t d_stan;                     /* różnica pomiarów po filtrze, z d_k bitami ułamka */
    int16_t y_poprz;                    /* poprzedni pomiar */
    int32_t p, i, d;                    /* trzy składniki ostatniego wyniku, do podglądu */
} regulator_t;

static inline void pid_init(regulator_t *r, int16_t kp, int16_t ki, int16_t kd, int16_t pomiar)
{
    r->kp = kp;
    r->ki = ki;
    r->kd = kd;
    r->wy_min = 0;
    r->wy_max = 32767;
    r->d_k = 0;
    r->ochrona = PID_CALKA_WSTRZYMYWANA;
    r->calka = 0;
    r->d_stan = 0;
    r->y_poprz = pomiar;                /* pierwsza różnica wyjdzie zerowa */
    r->p = r->i = r->d = 0;
}

static inline int16_t pid_krok(regulator_t *r, int16_t zadana, int16_t pomiar)
{
    int32_t e, roznica, p, d, calka, wy;
    int32_t c_min = (int32_t)r->wy_min * (1L << PID_KI_Q);
    int32_t c_max = (int32_t)r->wy_max * (1L << PID_KI_Q);

    /* Uchyb: różnica dwóch liczb 16-bitowych ma 17 bitów, więc ją ograniczamy (-> 4.11) */
    e = pid_ogranicz((int32_t)zadana - pomiar, -32767, 32767);

    /* Człon P: Q8.8 * Q0 = Q8, iloczyn do 2^30 */
    p = ((int32_t)r->kp * e) >> PID_KP_Q;

    /* Człon D: z pomiaru, nie z uchybu; różnica ograniczona i przepuszczona przez filtr */
    roznica = pid_ogranicz((int32_t)pomiar - r->y_poprz, -PID_D_MAX, PID_D_MAX);
    r->y_poprz = pomiar;
    r->d_stan += roznica - (r->d_stan >> r->d_k);
    d = -(((int32_t)r->kd * r->d_stan) >> (PID_KD_Q + r->d_k));

    /* Człon I: sumujemy iloczyny ki * e z 12 bitami ułamka, nie same uchyby */
    calka = r->calka + (int32_t)r->ki * e;
    if (r->ochrona == PID_CALKA_SWOBODNA) {
        calka = pid_ogranicz(calka, -0x3FFFFFFFL, 0x3FFFFFFFL);    /* tylko przeciw przepełnieniu */
    } else {
        calka = pid_ogranicz(calka, c_min, c_max);
    }

    wy = p + (calka >> PID_KI_Q) + d;
    if (wy > r->wy_max) {
        wy = r->wy_max;
        if (r->ochrona == PID_CALKA_WSTRZYMYWANA && e > 0) {
            calka = r->calka;           /* wyjście na górnej granicy: całka nie rośnie */
        }
    } else if (wy < r->wy_min) {
        wy = r->wy_min;
        if (r->ochrona == PID_CALKA_WSTRZYMYWANA && e < 0) {
            calka = r->calka;           /* wyjście na dolnej granicy: całka nie maleje */
        }
    }
    r->calka = calka;
    r->p = p;
    r->i = calka >> PID_KI_Q;
    r->d = d;
    return (int16_t)wy;
}

/* ---- 46.5. Nastawy: z wielkości zrozumiałych dla człowieka na trzy współczynniki ----
   kp_q8: wzmocnienie w Q8.8; ti_ms, td_ms: czas zdwojenia i wyprzedzenia w milisekundach
   (ti_ms = 0 wyłącza człon I, td_ms = 0 wyłącza człon D); t_ms: okres próbkowania.
   Zwraca 0, jeśli któryś współczynnik nie mieści się w swoim formacie. */
static inline uint8_t pid_nastawy(regulator_t *r, int16_t kp_q8, uint32_t ti_ms, uint32_t td_ms,
                                  uint16_t t_ms)
{
    uint32_t ki = 0, kd = 0;

    if (ti_ms != 0UL) {                 /* ki = Kp * T / Ti; z Q8 do Q12: razy 16 */
        ki = ((uint32_t)kp_q8 * t_ms * 16UL + ti_ms / 2UL) / ti_ms;
    }
    if (td_ms != 0UL) {                 /* kd = Kp * Td / T; z Q8 do Q4: przez 16 */
        kd = ((uint32_t)kp_q8 * td_ms + 8UL * t_ms) / (16UL * t_ms);
    }
    if (kp_q8 < 0 || ki > 32767UL || kd > 32767UL) {
        return 0;
    }
    r->kp = kp_q8;
    r->ki = (int16_t)ki;
    r->kd = (int16_t)kd;
    return 1;
}

/* ---- 46.4. Postać przyrostowa: liczymy zmianę wyjścia i dodajemy do poprzedniego wyjścia ---- */
typedef struct {
    int16_t kp, ki, kd;                 /* formaty jak wyżej */
    int16_t wy_min, wy_max;
    int32_t wy;                         /* wyjście z 12 bitami ułamka (Q12) */
    int16_t e_poprz;                    /* poprzedni uchyb */
    int16_t y_poprz, y_poprz2;          /* dwa poprzednie pomiary */
} regulator_przyr_t;

static inline void pid_przyr_init(regulator_przyr_t *r, int16_t kp, int16_t ki, int16_t kd,
                                  int16_t pomiar)
{
    r->kp = kp;
    r->ki = ki;
    r->kd = kd;
    r->wy_min = 0;
    r->wy_max = 32767;
    r->wy = 0;
    r->e_poprz = 0;                     /* pierwszy krok doda do wyjścia całe kp * e */
    r->y_poprz = r->y_poprz2 = pomiar;
}

/* Przejęcie sterowania: regulator zaczyna od podanego wyjścia (np. ustawionego ręcznie)
   i od bieżącego uchybu, więc w chwili przełączenia wyjście nie skacze. */
static inline void pid_przyr_przejmij(regulator_przyr_t *r, int16_t zadana, int16_t pomiar,
                                      int16_t wyjscie)
{
    r->wy = (int32_t)wyjscie * (1L << PID_KI_Q);
    r->e_poprz = (int16_t)pid_ogranicz((int32_t)zadana - pomiar, -32767, 32767);
    r->y_poprz = r->y_poprz2 = pomiar;
}

#define PID_SKLADNIK_MAX    0x10000000L /* 2^28: w Q12 to dwa pełne zakresy wyjścia */

static inline int16_t pid_przyr_krok(regulator_przyr_t *r, int16_t zadana, int16_t pomiar)
{
    int32_t e, dp, di, dd;

    e = pid_ogranicz((int32_t)zadana - pomiar, -32767, 32767);

    /* P: kp * (e[n] - e[n-1]), z Q8 do Q12 */
    dp = pid_ogranicz(e - r->e_poprz, -32767, 32767);
    dp = pid_ogranicz((int32_t)r->kp * dp, -(PID_SKLADNIK_MAX >> 4), PID_SKLADNIK_MAX >> 4) * 16L;

    /* I: ki * e[n], już w Q12 */
    di = pid_ogranicz((int32_t)r->ki * e, -PID_SKLADNIK_MAX, PID_SKLADNIK_MAX);

    /* D: -kd * (y[n] - 2 y[n-1] + y[n-2]), z Q4 do Q12 */
    dd = pid_ogranicz((int32_t)pomiar - 2L * r->y_poprz + r->y_poprz2, -PID_D_MAX, PID_D_MAX);
    dd = pid_ogranicz((int32_t)r->kd * dd, -(PID_SKLADNIK_MAX >> 8), PID_SKLADNIK_MAX >> 8) * 256L;

    r->e_poprz = (int16_t)e;
    r->y_poprz2 = r->y_poprz;
    r->y_poprz = pomiar;

    /* Ograniczenie wyjścia jest tu zarazem ochroną przed nakręceniem: innej sumy nie ma */
    r->wy = pid_ogranicz(r->wy + dp + di - dd, (int32_t)r->wy_min * (1L << PID_KI_Q),
                         (int32_t)r->wy_max * (1L << PID_KI_Q));
    return (int16_t)(r->wy >> PID_KI_Q);
}

#endif
