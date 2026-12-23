/* Rozdział 41.5–41.6: CAN – dobór nastaw czasu bitu i filtry akceptacji. Bez sprzętu. */
#ifndef CAN_RACHUNKI_H
#define CAN_RACHUNKI_H
#include <stdint.h>

/* --- czas bitu ------------------------------------------------------------------------------- */
/* Bit składa się z N kwantów: 1 (synchronizacja) + BS1 + BS2. Kwant trwa BRP / f_zegara.
   Próbkowanie następuje po kwancie synchronizacji i segmencie BS1. */
typedef struct {
    uint16_t brp;                       /* dzielnik zegara, 1..1024 */
    uint8_t bs1;                        /* segment 1, 1..16 kwantów */
    uint8_t bs2;                        /* segment 2, 1..8 kwantów */
    uint8_t n;                          /* kwantów w bicie */
    uint16_t punkt;                     /* punkt próbkowania w promilach czasu bitu */
} can_bit_t;

/* Szukaj nastaw dających dokładnie zadaną prędkość i punkt próbkowania bliski żądanemu.
   Kandydatów przeglądamy od największej liczby kwantów w bicie (drobniejszy podział);
   mniejsza liczba wygrywa tylko wtedy, gdy trafia w punkt lepiej o więcej niż CAN_ZAPAS.
   Zwraca 1, gdy rozwiązanie istnieje. */
#define CAN_ZAPAS   15U                 /* promile */
static inline uint8_t can_dobierz(uint32_t f_zegara, uint32_t predkosc, uint16_t punkt,
                                  can_bit_t *w)
{
    uint32_t kwantow = f_zegara / predkosc;         /* łączna liczba: BRP * N */
    uint16_t brp, blad, najlepszy = 0xFFF0U;

    if (kwantow * predkosc != f_zegara) {
        return 0;                                   /* prędkość nieosiągalna dokładnie */
    }
    for (brp = 1; brp <= 1024U; brp++) {
        uint32_t n = kwantow / brp;
        uint8_t bs1, bs2;
        uint16_t p;

        if (n < 8UL) {
            break;                                  /* za mało kwantów na rozsądny podział */
        }
        if (n > 25UL || n * brp != kwantow) {
            continue;
        }
        bs1 = (uint8_t)((n * punkt + 500UL) / 1000UL - 1UL);
        if (bs1 > 16U) {
            bs1 = 16;
        }
        bs2 = (uint8_t)(n - 1UL - bs1);
        if (bs1 < 1U || bs2 < 1U || bs2 > 8U) {
            continue;
        }
        p = (uint16_t)((1000UL * (1UL + bs1)) / n);
        blad = (p > punkt) ? (uint16_t)(p - punkt) : (uint16_t)(punkt - p);
        if (blad + CAN_ZAPAS < najlepszy) {         /* wyraźnie lepszy niż dotychczasowy */
            najlepszy = blad;
            w->brp = brp;
            w->bs1 = bs1;
            w->bs2 = bs2;
            w->n = (uint8_t)n;
            w->punkt = p;
        }
    }
    return (uint8_t)(najlepszy != 0xFFF0U);
}

/* Wartość rejestru CAN_BTR: pola przechowują liczby pomniejszone o 1 */
static inline uint32_t can_btr(const can_bit_t *w, uint8_t sjw)
{
    return ((uint32_t)(sjw - 1U) << 24) | ((uint32_t)(w->bs2 - 1U) << 20)
         | ((uint32_t)(w->bs1 - 1U) << 16) | (uint32_t)(w->brp - 1U);
}

/* Dopuszczalna odchyłka zegara jednego węzła w ppm: mniejsza z dwóch granic.
   1) korekta SJW musi nadążyć za błędem zebranym przez 10 bitów bez zbocza: SJW / (20 N)
   2) próbkowanie nie może wypaść z bitu przez 13 bitów ramki błędu:
      min(BS1, BS2) / (2 (13 N - BS2)) */
static inline uint32_t can_tolerancja_ppm(const can_bit_t *w, uint8_t sjw)
{
    uint32_t a = (1000000UL * sjw) / (20UL * w->n);
    uint8_t m = (w->bs1 < w->bs2) ? w->bs1 : w->bs2;
    uint32_t b = (1000000UL * m) / (2UL * (13UL * w->n - w->bs2));

    return (a < b) ? a : b;
}

/* --- filtry akceptacji ------------------------------------------------------------------------ */

/* Ramka przechodzi, gdy na pozycjach wskazanych jedynkami maski identyfikator równa się
   wzorcowi (-> 12.7: porównanie pod maską) */
static inline uint8_t can_pasuje(uint16_t id, uint16_t wzorzec, uint16_t maska)
{
    return (uint8_t)(((id ^ wzorzec) & maska) == 0);
}

/* Najciaśniejsza para (wzorzec, maska) przepuszczająca wszystkie podane identyfikatory:
   maska ma zera tam, gdzie którakolwiek para identyfikatorów się różni */
static inline void can_maska_grupy(const uint16_t *id, uint8_t n, uint16_t *wzorzec,
                                   uint16_t *maska)
{
    uint16_t rozne = 0;
    uint8_t i;

    for (i = 1; i < n; i++) {
        rozne |= (uint16_t)(id[i] ^ id[0]);
    }
    *maska = (uint16_t)(~rozne & 0x07FFU);
    *wzorzec = (uint16_t)(id[0] & *maska);
}

/* Ile różnych identyfikatorów 11-bitowych przepuszcza maska: 2 do potęgi (liczba zer) */
static inline uint16_t can_ile_przechodzi(uint16_t maska)
{
    uint16_t ile = 1;
    uint8_t i;

    for (i = 0; i < 11; i++) {
        if (!(maska & (1U << i))) {
            ile = (uint16_t)(ile << 1);
        }
    }
    return ile;
}

/* Rejestr filtra 32-bitowego: identyfikator standardowy w bitach 31..21,
   bit 2 (IDE): ramka rozszerzona, bit 1 (RTR): ramka zdalna */
#define CAN_F32_STD(id)         ((uint32_t)(id) << 21)
#define CAN_F32_MASKA(maska)    (((uint32_t)(maska) << 21) | 0x6UL) /* IDE i RTR też sprawdzaj */

#endif
