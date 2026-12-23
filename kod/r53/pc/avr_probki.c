/* Rozdział 53.5: analizator stanów logicznych dołączony do symulatora simavr.
   Uruchamia program ATmega328P i zapisuje przebiegi ośmiu linii w formacie VCD, próbkowane
   ze stałą częstotliwością, tak jak robi to prawdziwy analizator. Udaje też układ podrzędny
   I2C o adresie 0x76 na liniach PC4 (SDA) i PC5 (SCL): potwierdza każdy bajt wymiany,
   która zaczęła się od jego adresu.
   Budowanie:  gcc -O2 -o avr_probki avr_probki.c -I/usr/include/simavr -lsimavr -lelf
   Użycie:     ./avr_probki program.elf czas_ms probek_na_sekunde przebieg.vcd
   Kanały:     uart = PD3, cs = PB2, mosi = PB3, miso = PB4, sck = PB5, sda = PC4, scl = PC5,
               diag = PB0 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sim_avr.h"
#include "sim_elf.h"
#include "avr_ioport.h"

#define F_CPU_HZ    16000000UL
#define ADRES_I2C   0x76

static avr_t *avr;
static uint8_t port[3], kier[3];        /* rejestry PORTB, PORTC, PORTD i DDRB, DDRC, DDRD */

/* Układ podrzędny I2C */
static int i2c_sda = 1, i2c_scl = 1;    /* stan linii widziany na magistrali */
static int i2c_trzymam;                 /* układ podrzędny ściąga SDA do masy (ACK) */
static int i2c_bit = -1;                /* numer bitu w bajcie, -1 = poza wymianą */
static int i2c_bajt, i2c_nr_bajtu, i2c_moj;

static void zmiana(struct avr_irq_t *irq, uint32_t wartosc, void *param)
{
    long nr = (long)param;

    (void)irq;
    if (nr < 3) {
        port[nr] = (uint8_t)wartosc;
    } else {
        kier[nr - 3] = (uint8_t)wartosc;
    }
}

/* Linia z otwartym drenem: niska, gdy ściąga ją mikrokontroler albo układ podrzędny */
static void i2c_krok(void)
{
    int sda = !((kier[1] >> 4) & 1) && !i2c_trzymam;
    int scl = !((kier[1] >> 5) & 1);

    if (scl && i2c_scl && sda != i2c_sda) {             /* SDA zmienia się przy wysokiej SCL */
        i2c_bit = sda ? -1 : 0;                         /* STOP albo START */
        i2c_bajt = 0;
        i2c_nr_bajtu = 0;
        i2c_moj = 0;
    } else if (scl && !i2c_scl && i2c_bit >= 0 && i2c_bit < 8) {   /* zbocze narastające */
        i2c_bajt = (i2c_bajt << 1) | sda;
        i2c_bit++;
    } else if (!scl && i2c_scl && i2c_bit >= 0) {       /* zbocze opadające */
        if (i2c_bit == 8) {                             /* po ósmym bicie: czas na ACK */
            if (i2c_nr_bajtu == 0) {
                i2c_moj = ((i2c_bajt >> 1) == ADRES_I2C);
            }
            i2c_trzymam = i2c_moj;
            i2c_bit = 9;
        } else if (i2c_bit == 9) {                      /* po bicie ACK: zwolnij linię */
            i2c_trzymam = 0;
            i2c_bit = 0;
            i2c_bajt = 0;
            i2c_nr_bajtu++;
        }
    }
    i2c_scl = scl;
    i2c_sda = !((kier[1] >> 4) & 1) && !i2c_trzymam;
    avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('C'), 4), (uint32_t)i2c_sda);
    avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('C'), 5), (uint32_t)i2c_scl);
}

static unsigned linie(void)             /* osiem kanałów analizatora jako bity jednej liczby */
{
    return ((port[2] >> 3) & 1U)                /* 0: uart */
         | (((port[0] >> 2) & 1U) << 1)         /* 1: cs */
         | (((port[0] >> 3) & 1U) << 2)         /* 2: mosi */
         | (1U << 3)                            /* 3: miso – nic jej nie steruje, podciągnięta */
         | (((port[0] >> 5) & 1U) << 4)         /* 4: sck */
         | ((unsigned)i2c_sda << 5)             /* 5: sda */
         | ((unsigned)i2c_scl << 6)             /* 6: scl */
         | ((port[0] & 1U) << 7);               /* 7: diag */
}

int main(int argc, char *argv[])
{
    static const char *nazwa[8] = { "uart", "cs", "mosi", "miso", "sck", "sda", "scl", "diag" };
    elf_firmware_t fw;
    unsigned poprzednie = 0x100, teraz;
    double czas_ms, probek;
    unsigned long long nr = 0, koniec;
    FILE *vcd;
    int i;

    if (argc < 5 || (vcd = fopen(argv[4], "w")) == NULL) {
        fprintf(stderr, "uzycie: %s program.elf czas_ms probek_na_s plik.vcd\n", argv[0]);
        return 1;
    }
    czas_ms = atof(argv[2]);
    probek = atof(argv[3]);
    memset(&fw, 0, sizeof fw);
    if (elf_read_firmware(argv[1], &fw) != 0) {
        fprintf(stderr, "nie moge wczytac %s\n", argv[1]);
        return 1;
    }
    avr = avr_make_mcu_by_name("atmega328p");
    avr_init(avr);
    avr_load_firmware(avr, &fw);
    avr->frequency = F_CPU_HZ;
    for (i = 0; i < 3; i++) {
        avr_irq_register_notify(
            avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ("BCD"[i]), IOPORT_IRQ_REG_PORT),
            zmiana, (void *)(long)i);
        avr_irq_register_notify(
            avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ("BCD"[i]), IOPORT_IRQ_DIRECTION_ALL),
            zmiana, (void *)(long)(i + 3));
    }
    avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('B'), 4), 1);     /* MISO wysoka */

    fprintf(vcd, "$timescale 1 ns $end\n$scope module analizator $end\n");
    for (i = 0; i < 8; i++) {
        fprintf(vcd, "$var wire 1 %c %s $end\n", '!' + i, nazwa[i]);
    }
    fprintf(vcd, "$upscope $end\n$enddefinitions $end\n");

    koniec = (unsigned long long)(czas_ms / 1000.0 * probek);
    while (nr < koniec) {
        uint64_t takt_probki = (uint64_t)((double)nr * F_CPU_HZ / probek);

        while (avr->cycle < takt_probki) {              /* symuluj do chwili próbki */
            int stan = avr_run(avr);

            i2c_krok();
            if (stan == cpu_Done || stan == cpu_Crashed) {
                fclose(vcd);
                return 0;
            }
        }
        teraz = linie();
        if (teraz != poprzednie) {
            fprintf(vcd, "#%.0f\n", (double)nr * 1e9 / probek);
            for (i = 0; i < 8; i++) {
                if (poprzednie == 0x100 || ((teraz ^ poprzednie) >> i) & 1U) {
                    fprintf(vcd, "%u%c\n", (teraz >> i) & 1U, '!' + i);
                }
            }
            poprzednie = teraz;
        }
        nr++;
    }
    fprintf(vcd, "#%.0f\n", (double)nr * 1e9 / probek);
    fclose(vcd);
    return 0;
}
