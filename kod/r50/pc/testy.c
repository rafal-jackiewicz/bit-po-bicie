/* Rozdział 50: testy na PC. Przeglądy pełne i losowe, których wynikiem jest jedno zdanie
   "wszystkie testy zaliczone" albo opis pierwszej niezgodności.
       make pc        (z katalogu kod/r50) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include "../przeliczenia.h"
#include "../termostat.h"
#include "../ramka.h"
#include "../sprzet.h"
#include "../model.h"

static unsigned bledy;
#define SPRAWDZ(w, opis) do { if (!(w)) { if (bledy++ < 20) printf("BLAD: %s (wiersz %d)\n", \
    opis, __LINE__); } } while (0)

static uint32_t ziarno = 12345;
static uint32_t los(void)
{
    ziarno = ziarno * 1664525UL + 1013904223UL;
    return ziarno >> 8;
}

/* Charakterystyka z noty Vishay (ten sam wzór co w pc/ntc_q15.py), liczona w double */
static double temp_wzor(double kod)
{
    double r = 10000.0 * kod / (32768.0 - kod), x = log(r / 10000.0);

    return 1.0 / (3.354016e-03 + 2.569850e-04 * x + 2.620131e-06 * x * x
                  + 6.383091e-08 * x * x * x) - 273.15;
}

/* --- 50.3: przeliczenia na styku sprzętu i obliczeń --- */
static void test_przeliczenia(void)
{
    uint32_t q, kod;
    uint16_t okresy[] = { 255, 256, 1000, 2000, 4096, 65535 }, poprz, n;
    unsigned i, bity;

    for (bity = 8; bity <= 14; bity++) {
        for (kod = 0; kod < (1UL << bity); kod++) {
            /* środek przedziału: (kod + 1/2) / 2^bity * 32768 */
            double srodek = (kod + 0.5) * 32768.0 / (double)(1UL << bity);
            SPRAWDZ(adc_na_q15((uint16_t)kod, (uint8_t)bity) == (uint16_t)srodek, "adc_na_q15");
            SPRAWDZ(adc_na_q15((uint16_t)kod, (uint8_t)bity) <= 32767, "adc_na_q15 zakres");
        }
    }
    for (i = 0; i < sizeof okresy / sizeof okresy[0]; i++) {
        poprz = 0;
        SPRAWDZ(q15_na_nastawe(0, okresy[i]) == 0, "nastawa dla zera");
        SPRAWDZ(q15_na_nastawe(32767, okresy[i]) == okresy[i], "nastawa dla pelnej mocy");
        for (q = 0; q <= 32767; q++) {
            n = q15_na_nastawe((uint16_t)q, okresy[i]);
            SPRAWDZ(n >= poprz && n <= okresy[i], "nastawa niemonotoniczna");
            SPRAWDZ(q == 32767 || fabs(n - q * (double)okresy[i] / 32768.0) <= 0.5,
                    "nastawa: blad ponad 1/2");
            poprz = n;
        }
    }
}

/* --- 50.2, 50.4: tablica termistora wobec wzoru z noty --- */
static void test_tablica(void)
{
    uint32_t kod;
    double blad, najw = 0, najw_szeroki = 0;
    int16_t poprz = 32767, t;

    for (kod = 256; kod <= 32512; kod++) {
        t = termostat_temp((uint16_t)kod);
        SPRAWDZ(t <= poprz, "temperatura nie maleje z kodem");
        poprz = t;
        blad = fabs(t / 100.0 - temp_wzor(kod));
        if (temp_wzor(kod) >= 20.0 && temp_wzor(kod) <= 90.0 && blad > najw) {
            najw = blad;
        }
        if (temp_wzor(kod) >= 0.0 && temp_wzor(kod) <= 100.0 && blad > najw_szeroki) {
            najw_szeroki = blad;
        }
    }
    printf("tablica 127 punktow: najwiekszy blad %.3f st. (20..90 st.), %.3f st. (0..100 st.)\n",
           najw, najw_szeroki);
    SPRAWDZ(najw < 0.06, "blad tablicy w zakresie pracy");
    SPRAWDZ(najw_szeroki < 0.1, "blad tablicy 0..100");
    SPRAWDZ(termostat_temp(0) == ntc_q15_temp[0], "ponizej tablicy");
    SPRAWDZ(termostat_temp(32767) == ntc_q15_temp[NTC_Q15_PUNKTOW - 1], "powyzej tablicy");
}

/* --- 50.4: automat stanu --- */
static void test_automat(void)
{
    termostat_t t;
    uint32_t i;
    uint16_t kod;
    int16_t moc;
    uint8_t stan_poprz, dobrych = 0;

    /* losowe kody, także złe: grzałka pracuje wyłącznie w stanie T_PRACA przy dobrym czujniku */
    termostat_init(&t, 6000, 16384);
    stan_poprz = t.stan;
    for (i = 0; i < 2000000UL; i++) {
        switch (los() % 8U) {
        case 0:  kod = (uint16_t)(los() % 256U); break;             /* zwarcie */
        case 1:  kod = (uint16_t)(32513U + los() % 255U); break;    /* przerwa */
        case 2:  kod = (uint16_t)(256U + los() % 2000U); break;     /* gorąco, także alarm */
        default: kod = (uint16_t)(3000U + los() % 16000U); break;
        }
        t.filtr.stan = (int32_t)kod << T_FILTR_K;
        t.blad_adc = (uint8_t)(los() % 16U == 0);
        moc = termostat_krok(&t);
        SPRAWDZ(moc >= 0, "moc ujemna");
        SPRAWDZ(t.stan == T_PRACA || moc == 0, "grzanie poza stanem PRACA");
        SPRAWDZ(t.czujnik == T_CZ_DOBRY || moc == 0, "grzanie przy zlym czujniku");
        SPRAWDZ(!(t.stan == T_PRACA && t.temp >= T_ALARM), "PRACA powyzej alarmu");
        if (stan_poprz == T_CZUJNIK) {
            dobrych = (uint8_t)((t.czujnik == T_CZ_DOBRY) ? dobrych + 1 : 0);
            SPRAWDZ((t.stan != T_CZUJNIK) == (dobrych >= T_DOBRYCH), "wyjscie z awarii");
        } else {
            dobrych = 0;
        }
        stan_poprz = t.stan;
    }
    /* histereza przegrzania: wejście od 95, wyjście poniżej 85 */
    termostat_init(&t, 6000, 16384);
    t.filtr.stan = (int32_t)2300 << T_FILTR_K;          /* około 96 st. */
    (void)termostat_krok(&t);
    SPRAWDZ(t.stan == T_PRZEGRZANIE && t.temp >= T_ALARM, "wejscie w przegrzanie");
    t.filtr.stan = (int32_t)2800 << T_FILTR_K;          /* około 89 st.: jeszcze nie */
    (void)termostat_krok(&t);
    SPRAWDZ(t.stan == T_PRZEGRZANIE, "histereza przegrzania");
    t.filtr.stan = (int32_t)3300 << T_FILTR_K;          /* około 83 st. */
    (void)termostat_krok(&t);
    SPRAWDZ(t.stan == T_PRACA, "wyjscie z przegrzania");
    /* nastawa spoza zakresu jest obcinana */
    termostat_zadaj(&t, 12000);
    SPRAWDZ(t.zadana == T_ZADANA_MAX, "nastawa za duza");
    termostat_zadaj(&t, -500);
    SPRAWDZ(t.zadana == T_ZADANA_MIN, "nastawa za mala");
    /* błąd przetwornika w jednej próbce okresu wystarcza */
    termostat_init(&t, 6000, 16384);
    for (i = 0; i < T_OKRES_MS; i++) {
        (void)termostat_ms(&t, (uint16_t)((i == 17) ? T_ADC_BLAD : 16384));
    }
    SPRAWDZ(t.stan == T_CZUJNIK && t.czujnik == T_CZ_ADC && t.moc == 0, "blad ADC");
    /* start z niedziałającym przetwornikiem */
    termostat_init(&t, 6000, T_ADC_BLAD);
    for (i = 0; i < T_OKRES_MS; i++) {
        (void)termostat_ms(&t, T_ADC_BLAD);
    }
    SPRAWDZ(t.stan == T_CZUJNIK && t.moc == 0, "start bez przetwornika");
}

/* --- 50.7: ramka --- */
/* 1, gdy obie ramki mają tę samą treść przed gwiazdką */
static int te_same_dane(const char *a, const char *b)
{
    size_t n = (size_t)(strchr(a, '*') - a);

    return strncmp(a, b, n + 1) == 0;
}

static void test_ramka(void)
{
    char r[RAMKA_MAX + 8], kopia[RAMKA_MAX + 8];
    uint32_t i, przyjete1 = 0, proby1 = 0, przyjete2 = 0, proby2 = 0;
    uint8_t n, najdluzsza = 0, bit, poz, bit2, poz2;

    memset(r, 0x55, sizeof r);
    n = ramka_zloz(r, 125, 6000, 5987, 13500, T_PRACA);
    SPRAWDZ(strcmp(r, "$T,125,6000,5987,412,0*BC50\r\n") == 0, "ramka wzorcowa");
    SPRAWDZ(n == strlen(r) && ramka_dobra(r), "dlugosc i kontrola");
    /* CRC-16/CCITT-FALSE napisu "123456789" to 0x29B1 (-> 42.6) */
    SPRAWDZ(crc16_od(0xFFFFU, (const uint8_t *)"123456789", 9) == 0x29B1U, "wzorzec CRC");
    for (i = 0; i < 300000UL; i++) {
        memset(r, 0x55, sizeof r);
        n = ramka_zloz(r, (uint16_t)los(), (int16_t)los(), (int16_t)los(),
                       (uint16_t)(los() & 0x7FFFU), (uint8_t)(los() % 3U));
        if (n > najdluzsza) {
            najdluzsza = n;
        }
        SPRAWDZ(n < RAMKA_MAX && r[n] == '\0' && r[n + 1] == 0x55, "ramka poza tablica");
        SPRAWDZ(ramka_dobra(r), "dobra ramka odrzucona");
        /* jeden przekłamany bit w dowolnym znaku przed CR */
        memcpy(kopia, r, sizeof r);
        poz = (uint8_t)(los() % (uint32_t)(n - 2));
        bit = (uint8_t)(1U << (los() % 8U));
        kopia[poz] = (char)(kopia[poz] ^ bit);
        proby1++;
        if (ramka_dobra(kopia)) {
            przyjete1++;                /* dozwolone tylko: mała litera zamiast wielkiej w CRC */
            SPRAWDZ(te_same_dane(r, kopia), "jeden zly bit zmienil dane");
        }
        /* dwa przekłamane bity */
        poz2 = (uint8_t)(los() % (uint32_t)(n - 2));
        bit2 = (uint8_t)(1U << (los() % 8U));
        if (poz2 != poz || bit2 != bit) {
            kopia[poz2] = (char)(kopia[poz2] ^ bit2);
            proby2++;
            if (ramka_dobra(kopia)) {
                przyjete2++;
                SPRAWDZ(te_same_dane(r, kopia), "dwa zle bity zmienily dane");
            }
        }
    }
    printf("ramka: najdluzsza %u znakow; jeden zly bit: %lu prob, %lu przyjetych; "
           "dwa zle bity: %lu prob, %lu przyjetych\n"
           "       (przyjete roznia sie tylko wielkoscia litery w zapisie CRC)\n", najdluzsza,
           (unsigned long)proby1, (unsigned long)przyjete1,
           (unsigned long)proby2, (unsigned long)przyjete2);
    SPRAWDZ(najdluzsza == 36, "najdluzsza ramka");
}

/* --- 50.5: cały tor na modelu --- */
static void test_model(void)
{
    termostat_t t;
    uint32_t ms;
    int16_t prawda;
    double blad, najw = 0;
    int32_t suma_mocy = 0;
    int16_t t_min = 32767, t_max = -32768;

    sprzet_init();
    termostat_init(&t, 6000, sprzet_adc_q15());
    for (ms = 1; ms <= 600000UL; ms++) {        /* 10 minut */
        prawda = model_temperatura();
        if (termostat_ms(&t, sprzet_adc_q15())) {
            sprzet_grzalka_q15((uint16_t)t.moc);
            blad = fabs((t.temp - prawda) / 100.0);
            if (blad > najw) {
                najw = blad;
            }
            if (ms > 300000UL) {                /* druga połowa: stan ustalony */
                suma_mocy += t.moc;
                if (prawda < t_min) {
                    t_min = prawda;
                }
                if (prawda > t_max) {
                    t_max = prawda;
                }
            }
        }
    }
    printf("model: najwieksza roznica pomiaru i modelu %.2f st.; w stanie ustalonym temperatura "
           "%.2f..%.2f st., srednia moc %.1f%%\n", najw, t_min / 100.0, t_max / 100.0,
           suma_mocy / 600.0 / 32768.0 * 100.0);
    SPRAWDZ(najw < 0.2, "pomiar daleko od modelu");
    SPRAWDZ(t_min > 5980 && t_max < 6020, "stan ustalony poza 60 +- 0,2 st.");
    SPRAWDZ(t.stan == T_PRACA, "stan na koncu");
}

int main(void)
{
    test_przeliczenia();
    test_tablica();
    test_automat();
    test_ramka();
    test_model();
    if (bledy == 0) {
        printf("wszystkie testy zaliczone\n");
        return 0;
    }
    printf("niezgodnosci: %u\n", bledy);
    return 1;
}
