/* Rozdział 18: test tablicy sinusa na komputerze PC. Porównuje sinus8() z funkcją sin()
   dla wszystkich 256 faz i sprawdza symetrie, z których korzysta ćwiartka tablicy. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "../sinus.h"

int main(void)
{
    const double PI = 3.14159265358979323846;
    double najgorszy = 0;
    int f;

    for (f = 0; f < 256; f++) {
        double wzor = 128.0 + 127.0 * sin((f + 0.5) * 2.0 * PI / 256.0);
        double blad = fabs(sinus8((uint8_t)f) - wzor);
        if (blad > najgorszy) {
            najgorszy = blad;
        }
        assert(sinus8((uint8_t)f) + sinus8((uint8_t)(f + 128)) == 256);    /* sin(x + pi) = -sin(x) */
        assert(sinus8((uint8_t)f) == sinus8((uint8_t)(127 - f)));          /* sin(pi - x) = sin(x) */
    }
    printf("sinus8: najwiekszy blad %.3f (tablica 64 bajty zamiast 256)\n", najgorszy);
    assert(najgorszy <= 0.5);
    printf("rozdzial 18: test tablicy sinusa przeszedl\n");
    return 0;
}
