/* Rozdział 52.7: testy protokołu i sterownika na komputerze PC (make pc). Sprzętu nie ma:
   czujnik udaje atrapa magistrali (magistrala/atrapa.c), łącze – tablica bajtów.
     1 – pola: pakowanie i rozpakowanie dają tę samą liczbę
     2 – rachunek BMP280: przykład z noty i porównanie z wzorem zmiennoprzecinkowym noty
     3 – ramka: złożona ramka przechodzi przez odbiornik; przekłamania 1–3 bitów
     4 – odbiornik: strumień losowych bajtów, powrót do pracy po śmieciach
     5 – sterownik: kolejność wymian z układem, czasy, usterki
     6 – węzeł: każde polecenie, odmowy, adresy, losowe bajty na wejściu */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include "wezel.h"
#include "atrapa.h"
#include "bmp280_rachunek64.h"

static unsigned bledy;

#define SPRAWDZ(warunek, ...) \
    do { if (!(warunek)) { if (bledy < 20) { printf("BLAD: " __VA_ARGS__); printf("\n"); } \
         bledy++; } } while (0)

static uint64_t los_stan = 88172645463325252ULL;

static uint64_t los(void)               /* xorshift64 */
{
    los_stan ^= los_stan << 13;
    los_stan ^= los_stan >> 7;
    los_stan ^= los_stan << 17;
    return los_stan;
}

/* ---- odpowiedzi węzła trafiają do tablicy ---- */
static uint8_t odp[4 * RAMKA_MAX];
static unsigned odp_n;

void wezel_nadaj(uint8_t bajt)
{
    if (odp_n < sizeof odp) {
        odp[odp_n++] = bajt;
    }
}

/* ---- 1 ---- */
static void test_pola(void)
{
    uint8_t b[4];
    uint32_t x;

    for (x = 0; x <= 0xFFFFU; x++) {
        wstaw16_le(b, (uint16_t)x);
        SPRAWDZ(b[0] == (x & 0xFF) && b[1] == (x >> 8), "wstaw16_le %u", (unsigned)x);
        SPRAWDZ(wez16_le(b) == x, "wez16_le %u", (unsigned)x);
        SPRAWDZ(wez16s_le(b) == (int16_t)x, "wez16s_le %u", (unsigned)x);
        wstaw16_be(b, (uint16_t)x);
        SPRAWDZ(b[1] == (x & 0xFF) && b[0] == (x >> 8) && wez16_be(b) == x, "be %u", (unsigned)x);
    }
    for (x = 0; x <= 0xFFFFFFU; x += 251U) {
        wstaw24_le(b, x);
        SPRAWDZ(wez24_le(b) == x, "24 bity %u", (unsigned)x);
    }
    for (x = 0; x <= 0xFFFFFU; x++) {           /* każda 20-bitowa wartość surowa */
        b[0] = (uint8_t)(x >> 12);
        b[1] = (uint8_t)(x >> 4);
        b[2] = (uint8_t)(x << 4);
        SPRAWDZ(bmp280_surowy(b) == x, "surowy %u", (unsigned)x);
    }
    printf("1. pola: 65536 liczb 16-bitowych, 1048576 wartosci surowych\n");
}

/* ---- 2: wzory zmiennoprzecinkowe przepisane z dodatku 8.1 noty ---- */
static double wz_t_fine(const bmp280_kal_t *k, int32_t adc_t)
{
    double v1 = ((double)adc_t / 16384.0 - (double)k->t1 / 1024.0) * (double)k->t2;
    double v2 = ((double)adc_t / 131072.0 - (double)k->t1 / 8192.0);

    return v1 + v2 * v2 * (double)k->t3;
}

static double wz_cisnienie(const bmp280_kal_t *k, double t_fine, int32_t adc_p)
{
    double v1, v2, p;

    v1 = t_fine / 2.0 - 64000.0;
    v2 = v1 * v1 * (double)k->p6 / 32768.0;
    v2 = v2 + v1 * (double)k->p5 * 2.0;
    v2 = v2 / 4.0 + (double)k->p4 * 65536.0;
    v1 = ((double)k->p3 * v1 * v1 / 524288.0 + (double)k->p2 * v1) / 524288.0;
    v1 = (1.0 + v1 / 32768.0) * (double)k->p1;
    p = 1048576.0 - (double)adc_p;
    p = (p - v2 / 4096.0) * 6250.0 / v1;
    v1 = (double)k->p9 * p * p / 2147483648.0;
    v2 = p * (double)k->p8 / 32768.0;
    return p + (v1 + v2 + (double)k->p7) / 16.0;
}

static const bmp280_kal_t KAL_NOTY = { 27504U, 26435, -1000, 36477U, -10685, 3024, 2855, 140,
                                       -7, 15500, -14600, 6000 };

static int16_t rozrzut(int32_t x)               /* współczynnik zmieniony najwyżej o 10% */
{
    return (int16_t)(x + x * ((int32_t)(los() % 201U) - 100) / 1000);
}

/* Wartość surowa, przy której wzór wzorcowy daje podaną wielkość (szukanie połówkowe). */
static int32_t surowa_dla_t(const bmp280_kal_t *k, double stopnie)
{
    int32_t a = 0, b = 0xFFFFF;

    while (b - a > 1) {
        int32_t s = (a + b) / 2;

        if (wz_t_fine(k, s) / 5120.0 < stopnie) {
            a = s;
        } else {
            b = s;
        }
    }
    return a;
}

static int32_t surowa_dla_p(const bmp280_kal_t *k, double t_fine, double pa)
{
    int32_t a = 0, b = 0xFFFFF;                 /* ciśnienie maleje, gdy wartość surowa rośnie */

    while (b - a > 1) {
        int32_t s = (a + b) / 2;

        if (wz_cisnienie(k, t_fine, s) > pa) {
            a = s;
        } else {
            b = s;
        }
    }
    return a;
}

static void test_rachunek(void)
{
    bmp280_kal_t k = KAL_NOTY;
    int32_t t_fine = bmp280_t_fine(&k, 519888L);
    double max_t = 0, max32 = 0, max64 = 0, kw32 = 0, kw64 = 0, wt, wp, d;
    uint32_t i, ile = 0;

    SPRAWDZ(t_fine == 128422L, "t_fine %ld", (long)t_fine);
    SPRAWDZ(bmp280_temperatura(t_fine) == 2508, "temperatura z noty");
    SPRAWDZ(bmp280_cisnienie(&k, t_fine, 415148L) == 100656UL, "cisnienie 32");
    SPRAWDZ(bmp280_cisnienie_64(&k, t_fine, 415148L) == 25767233UL, "cisnienie 64");
    printf("2. przyklad z noty: T = %d, p32 = %lu, p64 = %lu (nota: 2508, 100653, 25767236)\n",
           bmp280_temperatura(t_fine),
           (unsigned long)bmp280_cisnienie(&k, t_fine, 415148L),
           (unsigned long)bmp280_cisnienie_64(&k, t_fine, 415148L));
    wt = wz_t_fine(&k, 519888L);
    printf("   wzor zmiennoprzecinkowy: T = %.4f, p = %.2f (nota: 25,08 i 100653,27)\n",
           wt / 5120.0, wz_cisnienie(&k, (double)(int32_t)wt, 415148L));

    for (i = 0; i < 2000000UL; i++) {
        int32_t adc_t, adc_p;
        uint32_t p32, p64;

        if ((i % 1000U) == 0U) {                /* co tysiąc prób inny egzemplarz czujnika */
            k.t1 = (uint16_t)rozrzut(KAL_NOTY.t1);
            k.t2 = rozrzut(KAL_NOTY.t2);
            k.t3 = rozrzut(KAL_NOTY.t3);
            k.p1 = (uint16_t)(KAL_NOTY.p1 + (int32_t)(los() % 7001U) - 3500);
            k.p2 = rozrzut(KAL_NOTY.p2);
            k.p3 = rozrzut(KAL_NOTY.p3);
            k.p4 = rozrzut(KAL_NOTY.p4);
            k.p5 = rozrzut(KAL_NOTY.p5);
            k.p6 = rozrzut(KAL_NOTY.p6);
            k.p7 = rozrzut(KAL_NOTY.p7);
            k.p8 = rozrzut(KAL_NOTY.p8);
            k.p9 = rozrzut(KAL_NOTY.p9);
        }
        /* cały zakres pracy układu: -40...+85 °C, 300...1100 hPa */
        adc_t = surowa_dla_t(&k, -40.0 + (double)(los() % 125001U) / 1000.0);
        wt = wz_t_fine(&k, adc_t);
        t_fine = bmp280_t_fine(&k, adc_t);
        adc_p = surowa_dla_p(&k, wt, 30000.0 + (double)(los() % 80001U));
        wp = wz_cisnienie(&k, wt, adc_p);
        if (wp < 30000.0 || wp > 110000.0) {
            continue;                           /* ten egzemplarz nie sięga tak daleko */
        }
        d = fabs((double)bmp280_temperatura(t_fine) - wt / 51.2);
        if (d > max_t) {
            max_t = d;
        }
        p32 = bmp280_cisnienie(&k, t_fine, adc_p);
        p64 = bmp280_cisnienie_64(&k, t_fine, adc_p);
        d = (double)p32 - wp;
        kw32 += d * d;
        if (fabs(d) > max32) {
            max32 = fabs(d);
        }
        d = (double)p64 / 256.0 - wp;
        kw64 += d * d;
        if (fabs(d) > max64) {
            max64 = fabs(d);
        }
        ile++;
    }
    printf("   %lu losowych punktow, 2000 zestawow wspolczynnikow\n", (unsigned long)ile);
    printf("   temperatura: najwieksza roznica %.2f setnej stopnia\n", max_t);
    printf("   cisnienie 32 bity: blad sredniokwadratowy %.2f Pa, najwiekszy %.1f Pa\n",
           sqrt(kw32 / ile), max32);
    printf("   cisnienie 64 bity: blad sredniokwadratowy %.3f Pa, najwiekszy %.2f Pa\n",
           sqrt(kw64 / ile), max64);
    SPRAWDZ(ile > 1900000UL, "za malo punktow: %lu", (unsigned long)ile);
    SPRAWDZ(max_t <= 1.0, "temperatura");
    SPRAWDZ(max32 < 10.0 && max64 < 1.0, "cisnienie");
}

/* ---- 3 ---- */
static uint8_t losowa_ramka(uint8_t *r)
{
    uint8_t d[RAMKA_DANE_MAX], len = (uint8_t)(los() % (RAMKA_DANE_MAX + 1U)), i;

    for (i = 0; i < len; i++) {
        d[i] = (uint8_t)los();
    }
    return ramka_zloz(r, (uint8_t)los(), (uint8_t)los(), (uint8_t)los(), d, len);
}

static void cisza(ro_t *o, uint8_t ms)
{
    while (ms--) {
        (void)ro_tyk(o);
    }
}

static void test_ramka(void)
{
    static ro_t o;
    uint8_t r[RAMKA_MAX + 1U], n, i, w;
    uint32_t proba, przyjete[4] = { 0, 0, 0, 0 }, w_len[4] = { 0, 0, 0, 0 };
    uint8_t ile_bitow;

    ro_init(&o);
    SPRAWDZ(ramka_zloz(r, 1, 2, 3, r, RAMKA_DANE_MAX + 1U) == 0, "za dluga ramka zlozona");
    for (proba = 0; proba < 200000UL; proba++) {
        n = losowa_ramka(r);
        for (i = 0; i < n; i++) {
            w = ro_bajt(&o, r[i]);
            SPRAWDZ(w == ((i == n - 1U) ? RO_RAMKA : RO_NIC), "krok %u z %u: %u", i, n, w);
        }
        SPRAWDZ(o.adr == r[1] && o.nr == r[2] && o.typ == r[3] && o.len == r[4] &&
                memcmp(o.dane, &r[5], o.len) == 0, "pola ramki");
    }
    SPRAWDZ(o.dobre == (uint16_t)200000UL && o.odrzucone == 0, "liczniki");

    /* przekłamania: 1, 2 i 3 bity w losowych miejscach; potem cisza, żeby automat wrócił */
    for (ile_bitow = 1; ile_bitow <= 3U; ile_bitow++) {
        for (proba = 0; proba < 3000000UL; proba++) {
            uint8_t zly[RAMKA_MAX], trafiony_len = 0, k;

            n = losowa_ramka(r);
            memcpy(zly, r, n);
            for (k = 0; k < ile_bitow; k++) {
                uint16_t bit;

                do {                            /* każdy bit inny */
                    bit = (uint16_t)(los() % (n * 8U));
                } while (zly[bit / 8U] != r[bit / 8U] &&
                         ((zly[bit / 8U] ^ r[bit / 8U]) >> (bit % 8U)) & 1U);
                zly[bit / 8U] ^= (uint8_t)(1U << (bit % 8U));
                if (bit / 8U == 4U) {
                    trafiony_len = 1;
                }
            }
            for (i = 0; i < n; i++) {
                if (ro_bajt(&o, zly[i]) == RO_RAMKA) {
                    przyjete[ile_bitow]++;
                    w_len[ile_bitow] += trafiony_len;
                }
            }
            cisza(&o, RAMKA_CISZA_MS);
        }
        printf("3. %u bit(y) przeklamane w 3 000 000 ramek: przyjeto %lu, "
               "z tego %lu z przeklamanym polem LEN\n", ile_bitow,
               (unsigned long)przyjete[ile_bitow], (unsigned long)w_len[ile_bitow]);
        SPRAWDZ(przyjete[ile_bitow] == w_len[ile_bitow], "zla ramka przyjeta mimo dobrego LEN");
    }
}

/* ---- 4 ---- */
static void test_odbiornik(void)
{
    static ro_t o;
    uint8_t r[RAMKA_MAX], n, i, w;
    uint32_t proba, przyjete = 0, zgubione = 0;

    ro_init(&o);
    for (proba = 0; proba < 20000000UL; proba++) {      /* same losowe bajty, czasem cisza */
        if (ro_bajt(&o, (uint8_t)los()) == RO_RAMKA) {
            przyjete++;
        }
        SPRAWDZ(o.n <= RAMKA_DANE_MAX && o.len <= RAMKA_DANE_MAX, "indeks poza tablica");
        if ((los() & 63U) == 0U) {
            (void)ro_tyk(&o);
        }
    }
    printf("4. 20 000 000 losowych bajtow: przyjeto %lu ramek\n", (unsigned long)przyjete);

    /* śmieci, cisza, dobra ramka: musi przejść zawsze */
    for (proba = 0; proba < 500000UL; proba++) {
        uint8_t ile = (uint8_t)(los() % 41U);

        for (i = 0; i < ile; i++) {
            (void)ro_bajt(&o, (uint8_t)((los() & 3U) ? los() : RAMKA_SOF));
        }
        cisza(&o, RAMKA_CISZA_MS);
        n = losowa_ramka(r);
        w = RO_NIC;
        for (i = 0; i < n; i++) {
            w = ro_bajt(&o, r[i]);
        }
        SPRAWDZ(w == RO_RAMKA, "ramka po smieciach i ciszy nieprzyjeta");
    }
    /* losowe bajty i zaraz po nich ramka, bez ciszy: część ramek przepada */
    for (proba = 0; proba < 500000UL; proba++) {
        uint8_t ile = (uint8_t)(los() % 41U);

        for (i = 0; i < ile; i++) {
            (void)ro_bajt(&o, (uint8_t)los());
        }
        n = losowa_ramka(r);
        w = RO_NIC;
        for (i = 0; i < n; i++) {
            w = ro_bajt(&o, r[i]);
        }
        if (w != RO_RAMKA) {
            zgubione++;
        }
        cisza(&o, RAMKA_CISZA_MS);
    }
    printf("   po smieciach i ciszy: 500 000 ramek przyjetych; bez ciszy zgubionych %lu "
           "z 500 000 (%.1f%%)\n", (unsigned long)zgubione, zgubione / 5000.0);
}

/* ---- 5 ---- */
static bmp280_t c;

static uint8_t czekaj_na(uint8_t zdarzenie, unsigned limit, unsigned *ms)
{
    unsigned t;
    uint8_t z;

    for (t = 1; t <= limit; t++) {
        atrapa_tyk();
        z = bmp280_krok(&c);
        if (z != BMP_NIC) {
            *ms = t;
            return (uint8_t)(z == zdarzenie);
        }
    }
    *ms = limit;
    return 0;
}

static void test_sterownik(void)
{
    static const at_wpis_t WZORZEC[] = {        /* tak ma wyglądać początek pracy z układem */
        { 1, BMP280_RESET, BMP280_RESET_SLOWO },
        { 0, BMP280_ID, 1 },
        { 0, BMP280_STATUS, 1 },
        { 0, BMP280_KALIBRACJA, BMP280_KALIBRACJA_N },
        { 0, BMP280_CONFIG, 1 },
        { 1, BMP280_CONFIG, 0x0C },             /* filtr 8 */
        { 1, BMP280_CTRL_MEAS, 0x2D },          /* nastawa standardowa, jeden pomiar */
        { 0, BMP280_STATUS, 1 },
        { 0, BMP280_DANE, BMP280_DANE_N }
    };
    static const uint8_t CTRL[BMP280_N_ILE] = { 0x25, 0x29, 0x2D, 0x31, 0x55 };
    const at_wpis_t *w;
    unsigned ms, i;
    uint8_t n, nastawa;

    atrapa_init(BMP280_ADRES_SDO_0);
    SPRAWDZ(bmp280_start(&c, BMP280_ADRES_SDO_0, BMP280_N_STANDARD, BMP280_FILTR_8) == BMP_NIC,
            "start");
    SPRAWDZ(czekaj_na(BMP_GOTOWY, 50, &ms), "gotowy");
    printf("5. sterownik gotowy po %u ms", ms);
    SPRAWDZ(bmp280_zlec(&c) == 1 && bmp280_zlec(&c) == 0, "zlecenie i drugie w trakcie");
    SPRAWDZ(czekaj_na(BMP_WYNIK, 100, &ms), "wynik");
    printf(", wynik po %u ms: %d, %lu\n", ms, c.temperatura, (unsigned long)c.cisnienie);
    SPRAWDZ(c.temperatura == 2508 && c.cisnienie == 100656UL, "wynik z przykladu noty");
    n = atrapa_dziennik(&w);
    SPRAWDZ(n == sizeof WZORZEC / sizeof WZORZEC[0], "liczba wymian %u", n);
    for (i = 0; i < n && i < sizeof WZORZEC / sizeof WZORZEC[0]; i++) {
        SPRAWDZ(w[i].zapis == WZORZEC[i].zapis && w[i].rejestr == WZORZEC[i].rejestr &&
                w[i].ile == WZORZEC[i].ile, "wymiana %u: %u %02X %02X", i, w[i].zapis,
                w[i].rejestr, w[i].ile);
    }
    printf("   wymiany:");
    for (i = 0; i < n; i++) {
        printf(" %c%02X/%02X", w[i].zapis ? 'W' : 'R', w[i].rejestr, w[i].ile);
    }
    printf("\n");
    SPRAWDZ(atrapa_rejestr(BMP280_CONFIG) == 0x0C, "config");

    for (nastawa = 0; nastawa < BMP280_N_ILE; nastawa++) {      /* każda nastawa */
        atrapa_init(BMP280_ADRES_SDO_1);
        atrapa_id(BME280_ID_WARTOSC);
        (void)bmp280_start(&c, BMP280_ADRES_SDO_1, nastawa, BMP280_FILTR_BRAK);
        SPRAWDZ(czekaj_na(BMP_GOTOWY, 50, &ms), "gotowy, nastawa %u", nastawa);
        atrapa_dziennik_zeruj();
        SPRAWDZ(bmp280_zlec(&c) == 1, "zlecenie");
        SPRAWDZ(czekaj_na(BMP_WYNIK, 100, &ms), "wynik, nastawa %u", nastawa);
        n = atrapa_dziennik(&w);
        SPRAWDZ(n == 3 && w[0].ile == CTRL[nastawa], "ctrl_meas nastawy %u", nastawa);
        SPRAWDZ(ms == BMP280_N_MS[nastawa] + 2U, "czas nastawy %u: %u ms", nastawa, ms);
        SPRAWDZ(c.temperatura == 2508 && c.cisnienie == 100656UL, "wynik nastawy %u", nastawa);
        SPRAWDZ((atrapa_rejestr(BMP280_CTRL_MEAS) & BMP280_MODE_MASKA) == BMP280_MODE_SEN,
                "po pomiarze uklad spi");
    }

    /* usterki */
    atrapa_init(BMP280_ADRES_SDO_0);
    atrapa_usterka(AT_BRAK);
    SPRAWDZ(bmp280_start(&c, BMP280_ADRES_SDO_0, 0, 0) == BMP_BLAD && c.blad == BMP_E_MAGISTRALA
            && c.blad_mag == MAG_BRAK && c.stan == BS_AWARIA, "brak ukladu");
    SPRAWDZ(bmp280_zlec(&c) == 0 && bmp280_krok(&c) == BMP_NIC, "po awarii nic sie nie dzieje");

    atrapa_init(BMP280_ADRES_SDO_0);
    (void)bmp280_start(&c, BMP280_ADRES_SDO_1, 0, 0);           /* zły adres */
    SPRAWDZ(c.blad == BMP_E_MAGISTRALA, "zly adres");

    atrapa_init(BMP280_ADRES_SDO_0);
    atrapa_id(0x55);
    (void)bmp280_start(&c, BMP280_ADRES_SDO_0, 0, 0);
    SPRAWDZ(!czekaj_na(BMP_GOTOWY, 50, &ms) && c.blad == BMP_E_ID && c.id == 0x55, "obcy uklad");

    atrapa_init(BMP280_ADRES_SDO_0);
    atrapa_usterka(AT_KOPIUJE);
    (void)bmp280_start(&c, BMP280_ADRES_SDO_0, 0, 0);
    SPRAWDZ(!czekaj_na(BMP_GOTOWY, 50, &ms) && c.blad == BMP_E_CZAS, "kopiowanie bez konca");
    SPRAWDZ(ms == BMP280_START_MS + 2U + BMP280_PROBY_KOPII + 1U, "czas kopiowania: %u", ms);

    atrapa_init(BMP280_ADRES_SDO_0);
    (void)bmp280_start(&c, BMP280_ADRES_SDO_0, BMP280_N_NAJWIEKSZA, 0);
    SPRAWDZ(czekaj_na(BMP_GOTOWY, 50, &ms), "gotowy przed usterka");
    atrapa_usterka(AT_ZAJETY);
    (void)bmp280_zlec(&c);
    SPRAWDZ(!czekaj_na(BMP_WYNIK, 200, &ms) && c.blad == BMP_E_CZAS, "pomiar bez konca");
    SPRAWDZ(ms == 2U * 44U + 2U, "czas oczekiwania na pomiar: %u", ms);

    atrapa_usterka(AT_URWANA);
    (void)bmp280_start(&c, BMP280_ADRES_SDO_0, 0, 0);
    SPRAWDZ(czekaj_na(BMP_GOTOWY, 50, &ms), "gotowy po awarii");
    (void)bmp280_zlec(&c);
    SPRAWDZ(!czekaj_na(BMP_WYNIK, 100, &ms) && c.blad == BMP_E_MAGISTRALA &&
            c.blad_mag == MAG_CZAS, "urwany odczyt");

    atrapa_usterka(AT_SPRAWNY);
    atrapa_surowe(BMP280_POMINIETY, 519888UL);
    (void)bmp280_start(&c, BMP280_ADRES_SDO_0, 0, 0);
    SPRAWDZ(czekaj_na(BMP_GOTOWY, 50, &ms), "gotowy");
    (void)bmp280_zlec(&c);
    SPRAWDZ(!czekaj_na(BMP_WYNIK, 100, &ms) && c.blad == BMP_E_POMINIETY, "pominiety pomiar");
    printf("   piec nastaw, szesc usterek: zachowanie zgodne z oczekiwanym\n");
}

/* ---- 6 ---- */
static unsigned pytanie(uint8_t adres, uint8_t nr, uint8_t typ, const uint8_t *d, uint8_t len)
{
    uint8_t r[RAMKA_MAX], n, i;

    odp_n = 0;
    n = ramka_zloz(r, adres, nr, typ, d, len);
    for (i = 0; i < n; i++) {
        (void)wezel_bajt(r[i]);
    }
    return odp_n;
}

static uint8_t odpowiedz_dobra(uint8_t nr, uint8_t typ, uint8_t len)
{
    return (uint8_t)(odp_n == 7U + len && crc16_od(0xFFFFU, odp, (uint16_t)odp_n) == 0U &&
                     odp[0] == RAMKA_SOF && odp[1] == WEZEL_ADRES && odp[2] == nr &&
                     odp[3] == typ && odp[4] == len);
}

static void test_wezel(void)
{
    uint8_t d[2];
    unsigned t;
    uint32_t i, odpowiedzi = 0;

    atrapa_init(BMP280_ADRES_SDO_0);
    wezel_init();
    for (t = 0; t < 1100; t++) {
        atrapa_tyk();
        (void)wezel_tyk();
    }
    (void)pytanie(WEZEL_ADRES, 9, P_KTO, d, 0);
    SPRAWDZ(odpowiedz_dobra(9, P_KTO | TYP_ODPOWIEDZ, 4) && odp[5] == WEZEL_URZADZENIE &&
            odp[7] == BMP280_ID_WARTOSC, "P_KTO");
    (void)pytanie(WEZEL_ADRES, 10, P_POMIAR, d, 0);
    SPRAWDZ(odpowiedz_dobra(10, P_POMIAR | TYP_ODPOWIEDZ, 8) && wez16_le(&odp[5]) == 1 &&
            wez16s_le(&odp[7]) == 2508 && wez24_le(&odp[9]) == 100656UL &&
            odp[12] == (STAN_WAZNY | (BS_SPOCZYNEK << STAN_AUTOMAT_POZ)), "P_POMIAR");
    SPRAWDZ(pytanie(0x31, 11, P_POMIAR, d, 0) == 0, "cudzy adres");
    SPRAWDZ(pytanie(WEZEL_ADRES, 12, P_POMIAR | TYP_ODPOWIEDZ, d, 0) == 0, "cudza odpowiedz");
    (void)pytanie(WEZEL_ADRES, 13, 0x3F, d, 0);
    SPRAWDZ(odpowiedz_dobra(13, 0x3F | TYP_ODPOWIEDZ | TYP_ODMOWA, 1) && odp[5] == E_POLECENIE,
            "nieznane polecenie");
    d[0] = 0;
    (void)pytanie(WEZEL_ADRES, 14, P_KTO, d, 1);
    SPRAWDZ(odpowiedz_dobra(14, P_KTO | TYP_ODPOWIEDZ | TYP_ODMOWA, 1) && odp[5] == E_DLUGOSC,
            "zla dlugosc");
    for (i = 0; i < 256U; i++) {                /* każdy możliwy bajt nastaw */
        uint8_t dobry = (uint8_t)((i & 0xC0U) == 0U && (i & 7U) <= 4U && ((i >> 3) & 7U) <= 4U);

        d[0] = (uint8_t)i;
        (void)pytanie(WEZEL_ADRES, (uint8_t)i, P_NASTAWY, d, 1);
        if (dobry) {
            SPRAWDZ(odpowiedz_dobra((uint8_t)i, P_NASTAWY | TYP_ODPOWIEDZ, 1) && odp[5] == i &&
                    w_nastawy == i, "nastawy %u", (unsigned)i);
        } else {
            SPRAWDZ(odpowiedz_dobra((uint8_t)i, P_NASTAWY | TYP_ODPOWIEDZ | TYP_ODMOWA, 1) &&
                    odp[5] == E_ARGUMENT, "zle nastawy %u", (unsigned)i);
        }
    }
    d[0] = 0x0A;
    SPRAWDZ(pytanie(ADRES_WSZYSCY, 1, P_NASTAWY, d, 1) == 0 && w_nastawy == 0x0A,
            "ramka do wszystkich");
    (void)pytanie(WEZEL_ADRES, 2, P_LICZNIKI, d, 0);
    SPRAWDZ(odpowiedz_dobra(2, P_LICZNIKI | TYP_ODPOWIEDZ, 8) && wez16_le(&odp[5]) == 264U,
            "liczniki: %u", wez16_le(&odp[5]));

    /* losowe bajty, dobre i zepsute ramki, losowy upływ czasu, losowe usterki czujnika:
       węzeł ma przetrwać, a wszystko, co nada, ma być poprawną ramką z właściwym numerem */
    for (i = 0; i < 3000000UL; i++) {
        static const uint8_t ADRESY[4] = { WEZEL_ADRES, WEZEL_ADRES, ADRES_WSZYSCY, 0x31 };
        uint64_t x = los();
        uint8_t r[RAMKA_MAX], n = 1, k, nr = (uint8_t)(x >> 8), adres = ADRESY[(x >> 4) & 3U];

        r[0] = (uint8_t)(x >> 24);
        if ((x & 3U) != 0U) {                   /* trzy razy na cztery: cała ramka */
            d[0] = (uint8_t)(x >> 32);
            d[1] = 0;
            n = ramka_zloz(r, adres, nr, (uint8_t)((x >> 16) & 0x87U), d,
                           (uint8_t)((x >> 40) % 3U));
            if ((x & 3U) == 3U) {               /* co trzecia z nich zepsuta */
                r[(x >> 44) % n] ^= (uint8_t)(1U << ((x >> 50) & 7U));
            }
        }
        odp_n = 0;
        for (k = 0; k < n; k++) {
            (void)wezel_bajt(r[k]);
        }
        if (odp_n != 0U) {
            odpowiedzi++;
            SPRAWDZ(crc16_od(0xFFFFU, odp, (uint16_t)odp_n) == 0U && odp_n == 7U + odp[4] &&
                    (odp[3] & TYP_ODPOWIEDZ) != 0U && odp[1] == WEZEL_ADRES,
                    "zla odpowiedz wezla");
            SPRAWDZ((x & 3U) == 3U || (odp[2] == nr && adres == WEZEL_ADRES),
                    "odpowiedz nie na to pytanie");
        }
        for (k = (uint8_t)((x >> 53) % 40U); k != 0U; k--) {
            atrapa_tyk();
            (void)wezel_tyk();
        }
        if ((x >> 20) % 5000U == 0U) {
            atrapa_usterka((uint8_t)((x >> 40) % 5U));
        }
    }
    printf("6. wezel: polecenia i odmowy zgodne\n   3 000 000 losowych ramek i bajtow, "
           "%lu odpowiedzi, wszystkie poprawne\n", (unsigned long)odpowiedzi);
}

int main(void)
{
    test_pola();
    test_rachunek();
    test_ramka();
    test_odbiornik();
    test_sterownik();
    test_wezel();
    if (bledy != 0U) {
        printf("BLEDOW: %u\n", bledy);
        return 1;
    }
    printf("wszystkie testy zaliczone\n");
    return 0;
}
