/* Rozdział 46: regulator PID w stałym przecinku na modelu grzałki. Bez sprzętu: obiekt regulacji
   zastępuje model z pliku obiekt.h, więc wydruk jest taki sam na każdym układzie. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "pid.h"
#include "obiekt.h"

#define T_MS        OB_KROK_MS          /* okres próbkowania regulatora: 0,5 s */
#define OTOCZENIE   2500                /* 25,00 st. C */
#define ZADANA      6000                /* 60,00 st. C */
#define PASMO       50                  /* „ustalone” znaczy: nie dalej niż 0,50 st. C od zadanej */
#define KROKOW      1200U               /* 600 s */
#define KROK_ZAKL   600U                /* w 300. sekundzie włącza się wentylator */
#define ZAKLOCENIE  1000                /* chłodzi o 10,00 st. C */

/* Nastawy znalezione w podrozdziale 46.9 */
#define KP_PID      13978               /* 54,6 w Q8.8 */
#define TI_PID      15000UL             /* 15 s */
#define TD_PID      3600UL              /* 3,6 s */

static void wyslij_ze_znakiem(int32_t x)
{
    if (x < 0) {
        wyslij_znak('-');
        x = -x;
    }
    wyslij_liczbe((uint32_t)x);
}

static void kolumna(int32_t x)
{
    wyslij_tekst("  ");
    wyslij_ze_znakiem(x);
}

static void setne(int32_t x)            /* 6012 -> 60,12 */
{
    uint8_t r;

    wyslij_tekst("  ");
    if (x < 0) {
        wyslij_znak('-');
        x = -x;
    }
    wyslij_liczbe((uint32_t)x / 100UL);
    r = (uint8_t)((uint32_t)x % 100UL);
    wyslij_znak(',');
    wyslij_znak((char)('0' + r / 10U));
    wyslij_znak((char)('0' + r % 10U));
}

/* Szum pomiaru: generator xorshift jak w rozdziale 44, wynik od -8 do +8 */
static uint16_t szum_stan;

static int16_t szum(void)
{
    szum_stan ^= (uint16_t)(szum_stan << 7);
    szum_stan ^= (uint16_t)(szum_stan >> 9);
    szum_stan ^= (uint16_t)(szum_stan << 8);
    return (int16_t)((int16_t)(szum_stan & 0x0FU) - 8 + (int16_t)((szum_stan >> 8) & 1U));
}

/* Wynik jednej próby */
typedef struct {
    int16_t y_max;                      /* najwyższa temperatura przed zakłóceniem */
    uint16_t t_ust;                     /* od tej sekundy temperatura nie opuszcza pasma */
    int16_t y_300;                      /* temperatura tuż przed zakłóceniem */
    int16_t y_min;                      /* najniższa temperatura po zakłóceniu */
    uint16_t t_powrot;                  /* tyle sekund po zakłóceniu temperatura wraca do pasma */
    int16_t y_600;                      /* temperatura na końcu */
    int16_t u_min, u_max;               /* skrajne wyjścia regulatora między 200. a 300. sekundą */
} proba_t;

/* Regulatory, modele grzałki i wynik próby są wspólne dla całego pliku i statyczne.
   Jako zmienne lokalne nie zmieściłyby się na stosie 8051 (256 bajtów wewnętrznej pamięci RAM,
   -> 18.5), a osobny komplet w każdej funkcji nie zmieściłby się w 2 KB pamięci ATmega328P. */
static regulator_t reg;
static regulator_przyr_t reg_przyr;
static obiekt_t ob1, ob2;
static proba_t wynik;

#define OPCJA_SZUM      0x01U           /* pomiar zaokrąglony do 0,1 st. C i zaszumiony */
#define OPCJA_CO_4      0x02U           /* regulator liczony co czwarty krok modelu (co 2 s) */

/* Jedna próba: 600 s od zimnego startu, w 300. sekundzie zakłócenie.
   r == 0 oznacza układ otwarty ze stałą mocą 'stala_moc'. */
static void proba(regulator_t *r, int16_t stala_moc, uint8_t opcje, proba_t *w)
{
    int16_t y = OTOCZENIE, pomiar, u = stala_moc;
    uint16_t n, poza = 0, poza_zakl = KROK_ZAKL;

    obiekt_init(&ob1, OTOCZENIE);
    szum_stan = 12345U;
    w->y_max = y;
    w->y_min = 32767;
    w->u_min = 32767;
    w->u_max = -32767;
    for (n = 0; n < KROKOW; n++) {
        if (n == KROK_ZAKL) {
            w->y_300 = y;
            ob1.zaklocenie = ZAKLOCENIE;
        }
        pomiar = y;
        if (opcje & OPCJA_SZUM) {
            pomiar = (int16_t)(((pomiar + szum() + 5) / 10) * 10);
        }
        if (r != 0 && (!(opcje & OPCJA_CO_4) || (n & 3U) == 0U)) {
            u = pid_krok(r, ZADANA, pomiar);
        }
        y = obiekt_krok(&ob1, u);
        if (n < KROK_ZAKL) {
            if (y > w->y_max) {
                w->y_max = y;
            }
            if (y > ZADANA + PASMO || y < ZADANA - PASMO) {
                poza = n + 1U;
            }
            if (n >= 400U) {
                if (u < w->u_min) {
                    w->u_min = u;
                }
                if (u > w->u_max) {
                    w->u_max = u;
                }
            }
        } else {
            if (y < w->y_min) {
                w->y_min = y;
            }
            if (y > ZADANA + PASMO || y < ZADANA - PASMO) {
                poza_zakl = n + 1U;
            }
        }
    }
    w->t_ust = poza / 2U;               /* dwa kroki na sekundę */
    w->t_powrot = (uint16_t)((poza_zakl - KROK_ZAKL) / 2U);
    w->y_600 = y;
}

/* Wiersz tabeli: przeregulowanie, czas ustalania, temperatura w 300. s, spadek po zakłóceniu,
   czas powrotu, temperatura w 600. s. Kreska: temperatura nie weszła do pasma na stałe. */
static void wiersz(const char *nazwa, const proba_t *w)
{
    wyslij_tekst(nazwa);
    setne((int32_t)w->y_max - ZADANA);
    if (w->t_ust >= KROK_ZAKL / 2U) {
        wyslij_tekst("  -");
    } else {
        kolumna(w->t_ust);
    }
    setne(w->y_300);
    setne((int32_t)ZADANA - w->y_min);
    if (w->t_powrot >= (KROKOW - KROK_ZAKL) / 2U) {
        wyslij_tekst("  -");
    } else {
        kolumna(w->t_powrot);
    }
    setne(w->y_600);
    wyslij_tekst("\r\n");
}

static const char NAGLOWEK[] =
    "  kolumny: przeregulowanie, czas ustalania [s], T(300 s), spadek po zakloceniu,\r\n"
    "           czas powrotu [s], T(600 s); temperatury w st. C\r\n";

static void regulator(regulator_t *r, int16_t kp_q8, uint32_t ti_ms, uint32_t td_ms, uint16_t t_ms)
{
    pid_init(r, 0, 0, 0, OTOCZENIE);
    if (!pid_nastawy(r, kp_q8, ti_ms, td_ms, t_ms)) {
        wyslij_tekst("  nastawy poza zakresem!\r\n");
    }
}

/* ---- 46.1 i 46.2 ---- */
static void czlony(void)
{

    wyslij_tekst("uklad otwarty i regulatory P, PI, PID\r\n");
    wyslij_tekst(NAGLOWEK);
    proba(0, 11469, 0, &wynik);             /* 35% mocy: tyle trzeba do 60 st. C bez zakłóceń */
    wiersz("  otwarty, moc 35%  ", &wynik);
    regulator(&reg, 10752, 0, 0, T_MS);                   /* Kp = 42 */
    proba(&reg, 0, 0, &wynik);
    wiersz("  P                 ", &wynik);
    regulator(&reg, 9677, 25500UL, 0, T_MS);              /* Kp = 37,8, Ti = 25,5 s */
    proba(&reg, 0, 0, &wynik);
    wiersz("  PI                ", &wynik);
    regulator(&reg, KP_PID, TI_PID, TD_PID, T_MS);
    proba(&reg, 0, 0, &wynik);
    wiersz("  PID               ", &wynik);
}

/* ---- 46.3: ślad regulatora PID krok po kroku ---- */
static void slad(void)
{
    int16_t y = OTOCZENIE, u;
    uint16_t n;

    wyslij_tekst("PID krok po kroku; kolumny: czas [s], temperatura, uchyb, P, I, D, wyjscie\r\n");
    regulator(&reg, KP_PID, TI_PID, TD_PID, T_MS);
    wyslij_tekst("  wspolczynniki kp, ki, kd:");
    kolumna(reg.kp);
    kolumna(reg.ki);
    kolumna(reg.kd);
    wyslij_tekst("\r\n");
    obiekt_init(&ob1, OTOCZENIE);
    for (n = 0; n <= 240U; n++) {
        int16_t e = (int16_t)(ZADANA - y);

        u = pid_krok(&reg, ZADANA, y);
        if (n % 10U == 0U && (n <= 120U || n % 40U == 0U)) {
            kolumna(n / 2U);
            setne(y);
            kolumna(e);
            kolumna(reg.p);
            kolumna(reg.i);
            kolumna(reg.d);
            kolumna(u);
            wyslij_tekst("\r\n");
        }
        y = obiekt_krok(&ob1, u);
    }
}

/* ---- 46.4: postać pozycyjna i przyrostowa ---- */
static void postacie(void)
{
    int16_t y1 = OTOCZENIE, y2 = OTOCZENIE, u1 = 0, u2 = 0, zadana = ZADANA, max1 = 0, max2 = 0;
    int16_t roznica_max = 0;
    uint16_t n, t60_1 = 0, t60_2 = 0;

    wyslij_tekst("postac pozycyjna i przyrostowa, kazda ze swoja grzalka; kolumny: czas [s],\r\n");
    wyslij_tekst("    temperatura i wyjscie (pozycyjna), temperatura i wyjscie (przyrostowa)\r\n");
    regulator(&reg, KP_PID, TI_PID, TD_PID, T_MS);
    pid_przyr_init(&reg_przyr, reg.kp, reg.ki, reg.kd, OTOCZENIE);
    obiekt_init(&ob1, OTOCZENIE);
    obiekt_init(&ob2, OTOCZENIE);
    for (n = 0; n < 502U; n++) {
        u1 = pid_krok(&reg, ZADANA, y1);
        u2 = pid_przyr_krok(&reg_przyr, ZADANA, y2);
        if (n <= 4U || n == 20U || n == 40U || n == 80U || n == 160U || n == 400U) {
            kolumna(n / 2U);
            if (n & 1U) {
                wyslij_tekst(",5");
            }
            setne(y1);
            kolumna(u1);
            setne(y2);
            kolumna(u2);
            wyslij_tekst("\r\n");
        }
        y1 = obiekt_krok(&ob1, u1);
        y2 = obiekt_krok(&ob2, u2);
        if (y1 > max1) {
            max1 = y1;
        }
        if (y2 > max2) {
            max2 = y2;
        }
        if (t60_1 == 0U && y1 >= ZADANA - PASMO) {
            t60_1 = n / 2U;
        }
        if (t60_2 == 0U && y2 >= ZADANA - PASMO) {
            t60_2 = n / 2U;
        }
    }
    wyslij_tekst("  czas dojscia do 59,50 st. C [s]:");
    kolumna(t60_1);
    kolumna(t60_2);
    wyslij_tekst("\r\n  najwyzsza temperatura:");
    setne(max1);
    setne(max2);
    wyslij_tekst("\r\n");

    /* Druga część: obie postacie dostają te same pomiary z jednej grzałki, którą steruje postać
       pozycyjna. Przyrostowa przejmuje jej wyjście i od tej chwili tylko liczy obok. */
    wyslij_tekst("te same pomiary, skok zadanej o 2 st. C; kolumny: czas [s], temperatura,\r\n");
    wyslij_tekst("    wyjscie pozycyjnej, wyjscie przyrostowej\r\n");
    pid_przyr_przejmij(&reg_przyr, zadana, y1, u1);
    for (n = 502U; n <= 800U; n++) {
        if (n == 504U) {
            zadana = ZADANA + 200;      /* mały skok: wyjście nie dochodzi do granic */
        }
        u1 = pid_krok(&reg, zadana, y1);
        u2 = pid_przyr_krok(&reg_przyr, zadana, y1);
        if ((u1 > u2 ? u1 - u2 : u2 - u1) > roznica_max) {
            roznica_max = (int16_t)(u1 > u2 ? u1 - u2 : u2 - u1);
        }
        if (n <= 507U || n == 520U || n == 540U || n == 600U || n == 800U) {
            kolumna(n / 2U);
            if (n & 1U) {
                wyslij_tekst(",5");
            }
            setne(y1);
            kolumna(u1);
            kolumna(u2);
            wyslij_tekst("\r\n");
        }
        y1 = obiekt_krok(&ob1, u1);
    }
    wyslij_tekst("  najwieksza roznica wyjsc:");
    kolumna(roznica_max);
    wyslij_tekst("\r\n");
}

/* ---- 46.5: formaty współczynników i całka bez ułamka ---- */
/* Całka liczona „po prostu”: każdy składnik jest od razu obcinany do liczby całkowitej.
   Przykład błędu, nie do naśladowania. */
static int16_t calka_naiwna(int16_t ki, int16_t e, uint16_t krokow)
{
    int32_t calka = 0;

    while (krokow-- != 0U) {
        calka += ((int32_t)ki * e) >> PID_KI_Q;
    }
    return (int16_t)calka;
}

static int16_t calka_q12(int16_t ki, int16_t e, uint16_t krokow)
{
    int32_t calka = 0;

    while (krokow-- != 0U) {
        calka += (int32_t)ki * e;       /* ułamek zostaje w sumie */
    }
    return (int16_t)(calka >> PID_KI_Q);
}

static void formaty(void)
{
    static const int16_t uchyby[] = { 10, 23, 24, 100, -1, -10 };
    /* Dwa zestawy, których nie da się zapisać: ki = 50 (ponad 8) i kd = 6000 (ponad 2048) */
    static const int16_t zle_kp[] = { 2560, 25600 };
    static const uint32_t zle_ti[] = { 100UL, 0UL }, zle_td[] = { 0UL, 30000UL };
    uint8_t i;

    wyslij_tekst("lagodny regulator PI: Kp = 10, Ti = 120 s\r\n");
    regulator(&reg, 2560, 120000UL, 0, T_MS);
    wyslij_tekst("  wspolczynniki kp, ki:");
    kolumna(reg.kp);
    kolumna(reg.ki);
    wyslij_tekst("\r\n  czlon I po 100 krokach stalego uchybu; kolumny: uchyb, suma w Q12,");
    wyslij_tekst(" suma bez ulamka\r\n");
    for (i = 0; i < 6U; i++) {
        kolumna(uchyby[i]);
        kolumna(calka_q12(reg.ki, uchyby[i], 100));
        kolumna(calka_naiwna(reg.ki, uchyby[i], 100));
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("  nastawy niemozliwe do zapisania (wynik 0 = blad):");
    for (i = 0; i < 2U; i++) {
        kolumna(pid_nastawy(&reg, zle_kp[i], zle_ti[i], zle_td[i], T_MS));
    }
    wyslij_tekst("\r\n");
}

/* ---- 46.6: trzy sposoby traktowania całki ---- */
static void nakrecanie(void)
{
    static const char *const nazwy[] = {
        "  calka swobodna    ", "  calka ograniczona ", "  calka wstrzymywana" };
    uint8_t i;

    wyslij_tekst("nakrecanie calki: ten sam regulator PID, trzy sposoby ochrony\r\n");
    wyslij_tekst(NAGLOWEK);
    for (i = 0; i < 3U; i++) {
        regulator(&reg, KP_PID, TI_PID, TD_PID, T_MS);
        reg.ochrona = i;
        proba(&reg, 0, 0, &wynik);
        wiersz(nazwy[i], &wynik);
    }
}

/* ---- 46.7: człon D przy pomiarze z szumem i z rozdzielczością 0,1 st. C ---- */
static void rozniczka(void)
{
    static const char *const nazwy[] = {
        "  bez filtru  ", "  filtr k = 1 ", "  filtr k = 2 ", "  filtr k = 3 " };
    uint8_t k;

    wyslij_tekst("czlon D a szum pomiaru; kolumny: najmniejsze i najwieksze wyjscie\r\n");
    wyslij_tekst("    w stanie ustalonym (200-300 s), rozstep, przeregulowanie [st. C]\r\n");
    for (k = 0; k < 5U; k++) {
        regulator(&reg, KP_PID, TI_PID, TD_PID, T_MS);
        if (k == 0U) {
            proba(&reg, 0, 0, &wynik);
            wyslij_tekst("  pomiar dokladny, bez filtru:");
        } else {
            reg.d_k = (uint8_t)(k - 1U);
            proba(&reg, 0, OPCJA_SZUM, &wynik);
            wyslij_tekst("  pomiar z szumem,");
            wyslij_tekst(nazwy[k - 1U]);
        }
        kolumna(wynik.u_min);
        kolumna(wynik.u_max);
        kolumna((int32_t)wynik.u_max - wynik.u_min);
        setne((int32_t)wynik.y_max - ZADANA);
        wyslij_tekst("\r\n");
    }
}

/* ---- 46.8: okres próbkowania ---- */
static void okres(void)
{

    wyslij_tekst("okres probkowania: te same Kp, Ti, Td, rozne T\r\n");
    wyslij_tekst(NAGLOWEK);
    regulator(&reg, KP_PID, TI_PID, TD_PID, T_MS);
    proba(&reg, 0, 0, &wynik);
    wiersz("  T = 0,5 s                  ", &wynik);
    regulator(&reg, KP_PID, TI_PID, TD_PID, 4U * T_MS);
    wyslij_tekst("  wspolczynniki dla T = 2 s:");
    kolumna(reg.kp);
    kolumna(reg.ki);
    kolumna(reg.kd);
    wyslij_tekst("\r\n");
    proba(&reg, 0, OPCJA_CO_4, &wynik);
    wiersz("  T = 2 s, przeliczone       ", &wynik);
    regulator(&reg, KP_PID, TI_PID, TD_PID, T_MS);
    proba(&reg, 0, OPCJA_CO_4, &wynik);
    wiersz("  T = 2 s, nastawy dla 0,5 s ", &wynik);
}

/* ---- 46.9: strojenie metodą Zieglera-Nicholsa: szukanie wzmocnienia krytycznego ---- */
static void drgania(int16_t kp_q8)
{
    int16_t y = OTOCZENIE, poprz = OTOCZENIE, szczyt = 0, u;
    int8_t kierunek = 1;
    uint8_t wypisany = 0;
    uint16_t n, ile = 0;

    regulator(&reg, kp_q8, 0, 0, T_MS);
    obiekt_init(&ob1, OTOCZENIE);
    wyslij_tekst("  Kp * 256 =");
    kolumna(kp_q8);
    wyslij_tekst(":");
    for (n = 0; n < KROKOW && ile < 5U; n++) {
        u = pid_krok(&reg, ZADANA, y);
        y = obiekt_krok(&ob1, u);
        if (kierunek > 0 && y < poprz) {            /* temperatura zaczęła spadać: był szczyt */
            kierunek = -1;
            szczyt = poprz;
            wypisany = (uint8_t)(n > 300U);         /* pierwsze 150 s pomijamy: rozruch */
            if (wypisany) {
                wyslij_tekst("  ");
                wyslij_liczbe((n - 1U) / 2U);
                wyslij_tekst(" s");
            }
        } else if (kierunek < 0 && y > poprz) {     /* zaczęła rosnąć: był dołek */
            kierunek = 1;
            if (wypisany) {
                setne((int32_t)szczyt - poprz);
                wyslij_tekst(";");
                ile++;
            }
        }
        poprz = y;
    }
    wyslij_tekst("\r\n");
}

static void strojenie(void)
{

    wyslij_tekst("strojenie: sam czlon P; czas szczytu i rozstep drgan (szczyt - dolek)\r\n");
    drgania(15360);                     /* Kp = 60 */
    drgania(19200);                     /* Kp = 75 */
    drgania(21504);                     /* Kp = 84 */
    wyslij_tekst("nastawy z tabeli i po poprawce; pomiar z szumem, filtr k = 2\r\n");
    wyslij_tekst(NAGLOWEK);
    regulator(&reg, KP_PID, TI_PID, TD_PID, T_MS);
    reg.d_k = 2;
    proba(&reg, 0, OPCJA_SZUM, &wynik);
    wiersz("  z tabeli: Kp = 54,6, Ti = 15 s, Td = 3,6 s ", &wynik);
    regulator(&reg, 11520, 35000UL, 5000UL, T_MS);
    reg.d_k = 2;
    proba(&reg, 0, OPCJA_SZUM, &wynik);
    wiersz("  po poprawce: Kp = 45, Ti = 35 s, Td = 5 s  ", &wynik);
}

int main(void)
{
    start_init();
    czlony();
    slad();
    postacie();
    formaty();
    nakrecanie();
    rozniczka();
    okres();
    strojenie();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
