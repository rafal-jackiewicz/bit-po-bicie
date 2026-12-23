/* avr_slad – uruchamia program ATmega328P w symulatorze simavr i wypisuje
   każdą zmianę portów B, C i D razem z numerem taktu zegara i czasem.
   Budowanie:  gcc -O2 -o avr_slad avr_slad.c -I/usr/include/simavr -lsimavr -lelf
   Użycie:     ./avr_slad program.elf [czas_w_ms] [częstotliwość_Hz]            */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sim_avr.h"
#include "sim_elf.h"
#include "avr_ioport.h"

static avr_t *avr;
static uint64_t poprzedni[3];

static void zmiana(struct avr_irq_t *irq, uint32_t wartosc, void *param)
{
    int nr = (int)(long)param;
    uint64_t t = avr->cycle;
    printf("takt %10llu  t = %9.3f ms  (+%8llu taktow)  PORT%c = 0x%02X\n",
           (unsigned long long)t, 1000.0 * t / avr->frequency,
           (unsigned long long)(t - poprzedni[nr]), "BCD"[nr], wartosc & 0xFF);
    poprzedni[nr] = t;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "uzycie: %s program.elf [czas_ms] [czestotliwosc_Hz]\n", argv[0]);
        return 1;
    }
    double czas_ms = argc > 2 ? atof(argv[2]) : 1000.0;
    uint32_t f = argc > 3 ? (uint32_t)atol(argv[3]) : 16000000UL;

    elf_firmware_t fw;
    memset(&fw, 0, sizeof fw);
    if (elf_read_firmware(argv[1], &fw) != 0) {
        fprintf(stderr, "nie moge wczytac %s\n", argv[1]);
        return 1;
    }
    avr = avr_make_mcu_by_name("atmega328p");
    avr_init(avr);
    avr_load_firmware(avr, &fw);
    avr->frequency = f;

    for (int i = 0; i < 3; i++) {
        avr_irq_register_notify(
            avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ("BCD"[i]), IOPORT_IRQ_REG_PORT),
            zmiana, (void *)(long)i);
    }
    uint64_t koniec = (uint64_t)(czas_ms / 1000.0 * f);
    while (avr->cycle < koniec) {
        int stan = avr_run(avr);
        if (stan == cpu_Done || stan == cpu_Crashed) break;
    }
    return 0;
}
