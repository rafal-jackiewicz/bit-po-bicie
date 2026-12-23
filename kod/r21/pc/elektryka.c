/* Rozdział 21: test funkcji z pliku elektryka.h na komputerze PC. */
#include <assert.h>
#include <stdio.h>
#include "../elektryka.h"

int main(void)
{
    uint32_t r;
    uint8_t i;

    /* szereg E24: wartości z szeregu przechodzą bez zmiany w obie strony, w każdej dekadzie */
    for (r = 1; r <= 100000UL; r *= 10UL) {
        for (i = 0; i < 24; i++) {
            assert(e24_w_gore(E24[i] * r) == E24[i] * r);
            assert(e24_w_dol(E24[i] * r) == E24[i] * r);
        }
    }
    /* wynik w górę nie jest mniejszy od argumentu, w dół nie jest większy, a dzieli je najwyżej 16% (13 i 15) */
    for (r = 10; r <= 1000000UL; r++) {
        uint32_t g = e24_w_gore(r), d = e24_w_dol(r);
        assert(d <= r && r <= g);
        assert((g - d) * 100UL <= 16UL * d);
    }
    assert(e24_w_gore(300) == 300 && e24_w_gore(301) == 330 && e24_w_gore(92) == 100);
    assert(e24_w_dol(2047) == 2000 && e24_w_dol(1238) == 1200 && e24_w_dol(99) == 91);
    assert(e24_w_dol(950) == 910 && e24_w_gore(9101) == 10000);

    /* dioda przy 5 V i przy 3,3 V */
    assert(rezystor_om(3000, 10000) == 300);
    assert(rezystor_om(1300, 10000) == 130);
    assert(rezystor_om(3000, 7000) == 429);                 /* 428,6 zaokrąglone w górę */
    assert(prad_uA(3000, 330) == 9090);
    assert(prad_uA(1300, 330) == 3939);
    assert(moc_uW(3000, 9090) == 27270);

    /* dzielnik, klucz, stała czasowa */
    assert(dzielnik_mV(5000, 10000, 20000) == 3333);
    assert(dzielnik_mV(12000, 30000, 10000) == 3000);
    assert(rezystor_bazy_om(5000, 70000, 100, 3) == 2047);
    assert(rezystor_bazy_om(3300, 70000, 100, 3) == 1238);
    assert(tau_us(10000, 100) == 1000);
    assert(tau_us(4700, 400) == 1880);

    printf("rozdzial 21: rachunki elektryczne zgodne z obliczeniami recznymi\n");
    return 0;
}
