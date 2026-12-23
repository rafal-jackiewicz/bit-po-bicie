/* Rozdział 3, podrozdział 3.5: schemat Hornera.
   Zamienia napis z cyframi na liczbę w dowolnym systemie od 2 do 16.
   Program dla komputera PC:  gcc -Wall -o horner horner.c && ./horner */
#include <assert.h>
#include <stdio.h>

/* Wartość jednej cyfry: '0'-'9' -> 0-9, 'A'-'F' i 'a'-'f' -> 10-15; inny znak -> 255 */
static unsigned char wartosc_cyfry(char c)
{
    if (c >= '0' && c <= '9') return (unsigned char)(c - '0');
    if (c >= 'A' && c <= 'F') return (unsigned char)(c - 'A' + 10);
    if (c >= 'a' && c <= 'f') return (unsigned char)(c - 'a' + 10);
    return 255;
}

/* Schemat Hornera: dla każdej cyfry od lewej  wynik = wynik * podstawa + cyfra */
unsigned long z_napisu(const char *napis, unsigned char podstawa)
{
    unsigned long wynik = 0;

    while (*napis) {
        unsigned char cyfra = wartosc_cyfry(*napis++);
        if (cyfra >= podstawa) {
            break;              /* znak, który nie jest cyfrą tego systemu, kończy liczbę */
        }
        wynik = wynik * podstawa + cyfra;
    }
    return wynik;
}

int main(void)
{
    assert(z_napisu("1011", 2) == 11);
    assert(z_napisu("10100101", 2) == 165);
    assert(z_napisu("A5", 16) == 165);
    assert(z_napisu("245", 8) == 165);
    assert(z_napisu("4725", 10) == 4725);
    assert(z_napisu("FFFF", 16) == 65535);

    printf("1011 (2)      = %lu\n", z_napisu("1011", 2));
    printf("10100101 (2)  = %lu\n", z_napisu("10100101", 2));
    printf("A5 (16)       = %lu\n", z_napisu("A5", 16));
    printf("245 (8)       = %lu\n", z_napisu("245", 8));

    /* Pułapka z podrozdziału 3.9: zero na początku oznacza w C zapis ósemkowy */
    printf("100 = %d, ale 0100 = %d\n", 100, 0100);
    return 0;
}
