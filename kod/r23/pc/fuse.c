/* Rozdział 23: test dekodowania fuse bitów na komputerze PC. */
#include <assert.h>
#include <stdio.h>
#include "../fuse.h"

int main(void)
{
    /* ustawienia fabryczne: low 0x62, high 0xD9, extended 0xFF */
    assert(fuse_podzial_zegara(0x62) == 8);
    assert((0x62 & FUSE_CKSEL_Msk) == 0x02);            /* wewnętrzny generator RC 8 MHz */
    assert(fuse_bootloader_B(0xD9) == 4096);
    assert(fuse_start_od_bootloadera(0xD9) == 0);
    assert(fuse_blokuje_isp(0xD9) == 0);

    /* Arduino Uno: low 0xFF, high 0xDE, extended 0xFD */
    assert(fuse_podzial_zegara(0xFF) == 1);
    assert((0xFF & FUSE_CKSEL_Msk) == 0x0F);            /* rezonator kwarcowy 8–16 MHz */
    assert(fuse_bootloader_B(0xDE) == 512);
    assert(fuse_start_od_bootloadera(0xDE) == 1);
    assert(fuse_blokuje_isp(0xDE) == 0);
    assert((0xFD & FUSE_BODLEVEL_Msk) == 0x05);

    /* pozostałe rozmiary bootloadera i ustawienia niebezpieczne */
    assert(fuse_bootloader_B(0xDC) == 1024 && fuse_bootloader_B(0xDA) == 2048);
    assert(fuse_blokuje_isp(0x5E) == 1);                /* RSTDISBL zaprogramowany */
    assert(fuse_blokuje_isp(0x9E) == 1);                /* DWEN zaprogramowany */
    assert(fuse_blokuje_isp(0xFE) == 1);                /* SPIEN niezaprogramowany */

    printf("rozdzial 23: dekodowanie fuse bitow zgodne z tabelami noty katalogowej\n");
    return 0;
}
