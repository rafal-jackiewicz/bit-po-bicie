/* Rozdział 35.6: I2C programowe na pinach CH552, który sprzętowego I2C nie ma.
   P3.3 – SCL, P3.4 – SDA. Piny portu P3 pracują po resecie jak w klasycznym 8051:
   zero ściąga linię do masy, jedynka ją zwalnia (słabe podciąganie). To dokładnie
   zachowanie, jakiego wymaga I2C. Zewnętrzne rezystory są mimo to potrzebne.
   Tylko do kompilacji. */
#include <stdint.h>
#include "ch552.h"

#define I2C_SDA(poziom)     (P3_4 = (poziom))
#define I2C_SCL(poziom)     (P3_3 = (poziom))
#define I2C_SDA_CZYTAJ()    (P3_4)
#define I2C_SCL_CZYTAJ()    (P3_3)
#define I2C_ZWLOKA()        zwloka()

static void zwloka(void)                /* kilka mikrosekund przy Fsys = 6 MHz */
{
    uint8_t i;

    for (i = 0; i < 2; i++) {
    }
}

#include "i2c_prog.h"
#include "i2c_wymiana.h"
#include "nastawy_i2c.h"

static volatile int16_t temperatura;    /* w połówkach stopnia */

int main(void)
{
    uint8_t bufor[2];

    while (1) {
        if (i2c_czytaj_rejestry(0x48, 0, bufor, 2) == I2C_OK) {
            temperatura = lm75_polowki(bufor[0], bufor[1]);
        }
    }
}
