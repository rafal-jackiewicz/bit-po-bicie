/* Rozdział 35: model magistrali I2C z układami podrzędnymi, do sprawdzania układu
   nadrzędnego bez sprzętu. Układ wzorowany na czujniku temperatury LM75: wskaźnik
   rejestru i cztery rejestry (0 – temperatura, 2 bajty; 1 – konfiguracja, 1 bajt;
   2 i 3 – progi, po 2 bajty).
   Każdy uczestnik magistrali może linię tylko ściągnąć do masy albo zwolnić.
   Stan linii to iloczyn logiczny tego, co robią wszyscy. */
#ifndef MODEL_I2C_H
#define MODEL_I2C_H
#include <stdint.h>

typedef struct {
    uint8_t adres;                      /* adres 7-bitowy */
    uint8_t sda;                        /* 0 – układ ściąga SDA, 1 – zwalnia */
    uint8_t stan;                       /* 0 – nie słucha, 1 – odbiera bajt, 2 – nadaje bajt */
    uint8_t zbocza;                     /* numer zbocza narastającego SCL w bajcie: 1..9 */
    uint8_t bajt;                       /* rejestr przesuwny */
    uint8_t adresowany;                 /* 1 – trwa wymiana z tym układem */
    uint8_t pierwszy;                   /* 1 – następny odebrany bajt to bajt adresowy */
    uint8_t po_adresie;                 /* 1 – następny bajt danych to numer rejestru */
    uint8_t wskaznik;                   /* numer rejestru 0..3 */
    uint8_t nr;                         /* numer bajtu w rejestrze */
    uint8_t pamiec[4][2];
} uklad_i2c_t;

static const uint8_t MODEL_ROZMIAR[4] = { 2, 1, 2, 2 };

/* Układ skompletował bajt. Zwraca 1, gdy go potwierdza. */
static uint8_t uklad_odebral(uklad_i2c_t *u)
{
    if (u->pierwszy) {                  /* bajt adresowy */
        u->pierwszy = 0;
        if ((u->bajt >> 1) != u->adres) {
            return 0;
        }
        u->adresowany = 1;
        u->nr = 0;
        if (u->bajt & 1U) {
            u->stan = 2;                /* bit R/W = 1: po potwierdzeniu nadajemy */
        } else {
            u->po_adresie = 1;
        }
        return 1;
    }
    if (u->po_adresie) {                /* pierwszy bajt danych: numer rejestru */
        u->po_adresie = 0;
        u->wskaznik = (uint8_t)(u->bajt & 3U);
        u->nr = 0;
        return 1;
    }
    if (u->wskaznik == 0 || u->nr >= MODEL_ROZMIAR[u->wskaznik]) {
        return 0;                       /* temperatura jest tylko do odczytu; nadmiar bajtów */
    }
    u->pamiec[u->wskaznik][u->nr++] = u->bajt;
    return 1;
}

static void uklad_laduj(uklad_i2c_t *u)    /* następny bajt do nadania */
{
    u->bajt = u->pamiec[u->wskaznik][u->nr];
    u->nr = (uint8_t)((u->nr + 1U) % MODEL_ROZMIAR[u->wskaznik]);
}

/* Zdarzenia na magistrali widziane przez układ; 'sda' to stan linii */
static void uklad_start(uklad_i2c_t *u)
{
    u->stan = 1;
    u->zbocza = 0;
    u->pierwszy = 1;
    u->adresowany = 0;
    u->sda = 1;
}

static void uklad_stop(uklad_i2c_t *u)
{
    u->stan = 0;
    u->adresowany = 0;
    u->sda = 1;
}

static void uklad_scl_rosnie(uklad_i2c_t *u, uint8_t sda)
{
    if (u->stan == 0) {
        return;
    }
    u->zbocza++;
    if (u->stan == 1 && u->zbocza <= 8) {
        u->bajt = (uint8_t)((u->bajt << 1) | sda);      /* odbiór bitu */
    }
    if (u->stan == 2 && u->zbocza == 9 && sda) {
        u->stan = 0;                    /* nadrzędny nie potwierdził: koniec nadawania */
    }
}

static void uklad_scl_opada(uklad_i2c_t *u)
{
    if (u->stan == 1) {                 /* odbiór */
        if (u->zbocza == 8) {           /* po ósmym bicie: potwierdzenie albo jego brak */
            if (uklad_odebral(u)) {
                u->sda = 0;
            } else if (!u->adresowany) {
                u->stan = 0;
            }
            if (u->stan == 0) {
                u->sda = 1;
            }
        } else if (u->zbocza == 9) {    /* po bicie potwierdzenia: zwolnij linię */
            u->sda = 1;
            u->zbocza = 0;
        }
    } else if (u->stan == 2) {          /* nadawanie */
        if (u->zbocza == 9) {
            u->zbocza = 0;
        }
        if (u->zbocza == 0) {
            uklad_laduj(u);
        }
        if (u->zbocza < 8) {
            u->sda = (uint8_t)((u->bajt >> (7U - u->zbocza)) & 1U);     /* kolejny bit */
        } else {
            u->sda = 1;                 /* dziewiąty bit należy do układu nadrzędnego */
        }
    }
}

/* --- Magistrala: układ nadrzędny i dwa układy podrzędne ---------------------------------- */
#define MODEL_ILE   2U

typedef struct {
    uint8_t nad_sda, nad_scl;           /* co robi układ nadrzędny: 0 – ściąga, 1 – zwalnia */
    uint8_t sda, scl;                   /* stan linii po ostatniej zmianie */
    uklad_i2c_t uklad[MODEL_ILE];
} magistrala_t;

static uint8_t magistrala_sda(const magistrala_t *m)   /* iloczyn „na drucie” */
{
    uint8_t i, sda = m->nad_sda;

    for (i = 0; i < MODEL_ILE; i++) {
        sda &= m->uklad[i].sda;
    }
    return sda;
}

/* Wołać po każdej zmianie linii przez układ nadrzędny */
static void magistrala_zmiana(magistrala_t *m)
{
    uint8_t i;
    uint8_t sda = magistrala_sda(m);
    uint8_t scl = m->nad_scl;

    for (i = 0; i < MODEL_ILE; i++) {
        uklad_i2c_t *u = &m->uklad[i];

        if (scl && m->scl && m->sda && !sda) {
            uklad_start(u);             /* SDA opadła przy wysokiej SCL */
        } else if (scl && m->scl && !m->sda && sda) {
            uklad_stop(u);              /* SDA wzrosła przy wysokiej SCL */
        } else if (scl && !m->scl) {
            uklad_scl_rosnie(u, sda);
        } else if (!scl && m->scl) {
            uklad_scl_opada(u);
        }
    }
    m->scl = scl;
    m->sda = magistrala_sda(m);
}

#endif
