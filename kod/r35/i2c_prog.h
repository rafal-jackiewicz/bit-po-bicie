/* Rozdział 35.1–35.2, 35.6: I2C programowe, układ nadrzędny.
   Przed dołączeniem pliku program definiuje makra dostępu do linii:
       I2C_SDA(poziom), I2C_SCL(poziom)    0 – ściągnij linię do masy, 1 – zwolnij ją
       I2C_SDA_CZYTAJ(), I2C_SCL_CZYTAJ()  rzeczywisty stan linii
       I2C_ZWLOKA()                        ćwierć okresu zegara
   „Zwolnij” nie znaczy „ustaw stan wysoki”: linię podnosi rezystor, a inny układ może ją
   nadal trzymać w stanie niskim. */
#ifndef I2C_PROG_H
#define I2C_PROG_H
#include <stdint.h>

#define I2C_LIMIT_SCL   1000U           /* ile razy sprawdzamy, czy SCL się podniosła */

static uint8_t i2c_blad_czasu;

/* Zwolnij SCL i poczekaj, aż naprawdę będzie wysoka: układ podrzędny może ją przytrzymać */
static void i2c_scl_w_gore(void)
{
    uint16_t limit = I2C_LIMIT_SCL;

    I2C_SCL(1);
    while (!I2C_SCL_CZYTAJ()) {
        if (--limit == 0) {
            i2c_blad_czasu = 1;
            break;
        }
    }
    I2C_ZWLOKA();
}

/* START: SDA opada przy wysokiej SCL. Działa też jako powtórzony START. */
static void i2c_start(void)
{
    I2C_SDA(1);
    I2C_ZWLOKA();
    i2c_scl_w_gore();
    I2C_SDA(0);                         /* to jest warunek START */
    I2C_ZWLOKA();
    I2C_SCL(0);
    I2C_ZWLOKA();
}
#define i2c_restart()   i2c_start()

/* STOP: SDA rośnie przy wysokiej SCL */
static void i2c_stop(void)
{
    I2C_SDA(0);
    I2C_ZWLOKA();
    i2c_scl_w_gore();
    I2C_SDA(1);                         /* to jest warunek STOP */
    I2C_ZWLOKA();
}

/* Jeden bit: SDA zmienia się tylko przy niskiej SCL, odczyt przy wysokiej */
static uint8_t i2c_bit(uint8_t wy)
{
    uint8_t we;

    I2C_SDA(wy);
    I2C_ZWLOKA();
    i2c_scl_w_gore();
    we = (uint8_t)(I2C_SDA_CZYTAJ() != 0);
    I2C_SCL(0);
    I2C_ZWLOKA();
    return we;
}

/* Wyślij bajt od najstarszego bitu; dziewiąty bit nadaje odbiorca. Zwraca 0 dla ACK. */
static uint8_t i2c_wyslij(uint8_t bajt)
{
    uint8_t i;

    for (i = 0; i < 8; i++) {
        i2c_bit((uint8_t)((bajt & 0x80U) != 0));
        bajt <<= 1;
    }
    return i2c_bit(1);                  /* zwolnij SDA i odczytaj potwierdzenie */
}

/* Odbierz bajt; dziewiąty bit nadajemy my: 0 (ACK), gdy chcemy następny bajt */
static uint8_t i2c_odbierz(uint8_t ack)
{
    uint8_t i, bajt = 0;

    for (i = 0; i < 8; i++) {
        bajt = (uint8_t)((bajt << 1) | i2c_bit(1));     /* SDA zwolniona: nadaje układ podrzędny */
    }
    i2c_bit((uint8_t)!ack);
    return bajt;
}

#endif
