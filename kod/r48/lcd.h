/* Rozdział 48.7: wyświetlacz znakowy ze sterownikiem HD44780, magistrala 4-bitowa, sam zapis
   (nóżka R/W wyświetlacza połączona z masą).
   Czasy wykonania rozkazów w nocie katalogowej (37 us i 1,52 ms) dotyczą generatora 270 kHz.
   Nota dopuszcza generator od 190 kHz, przy którym są o 42% dłuższe: 53 us i 2,16 ms.
   Stąd czekanie 60 us i 3 ms.
   Program dostarcza cztery makra:
     LCD_RS(x)         – ustaw linię RS: 0 = rozkaz, 1 = dane
     LCD_E(x)          – ustaw linię E
     LCD_DANE(p)       – wystaw półbajt p na linie D4...D7 (bit 0 półbajtu na D4)
     LCD_CZEKAJ_US(us) – odczekaj co najmniej podaną liczbę mikrosekund */
#ifndef LCD_H
#define LCD_H
#include <stdint.h>

#define LCD_KASUJ        0x01U      /* wyczyść ekran, kursor na początek (długi: 1,52 ms) */
#define LCD_TRYB         0x06U      /* po każdym znaku kursor w prawo, ekran stoi */
#define LCD_WYLACZ       0x08U      /* ekran wyłączony */
#define LCD_WLACZ        0x0CU      /* ekran włączony, bez kursora */
#define LCD_WLACZ_KURSOR 0x0EU      /* ekran włączony, kursor jako kreska */
#define LCD_4BITY_2WIERSZE 0x28U    /* magistrala 4-bitowa, dwa wiersze, znak 5 x 8 */
#define LCD_ADRES_CGRAM  0x40U      /* + adres 0...63 w pamięci wzorów własnych znaków */
#define LCD_ADRES_DDRAM  0x80U      /* + adres 0...127 w pamięci ekranu */

/* Jeden półbajt: dane na linie, impuls na E. Sterownik czyta linie na zboczu opadającym E. */
static void lcd_polbajt(uint8_t p)
{
    LCD_DANE(p);
    LCD_E(1);
    LCD_CZEKAJ_US(1);               /* impuls co najmniej 450 ns */
    LCD_E(0);
    LCD_CZEKAJ_US(1);
}

static void lcd_bajt(uint8_t rs, uint8_t b)
{
    LCD_RS(rs);
    lcd_polbajt((uint8_t)(b >> 4)); /* najpierw starszy półbajt */
    lcd_polbajt((uint8_t)(b & 0x0FU));
    LCD_CZEKAJ_US(60);              /* wykonanie: do 53 us; flagi zajętości nie czytamy */
}

static void lcd_rozkaz(uint8_t b)
{
    lcd_bajt(0, b);
    if (b < 4U) {                   /* kasowanie ekranu i powrót kursora: do 2,16 ms */
        LCD_CZEKAJ_US(3000);
    }
}

static void lcd_znak(char z)
{
    lcd_bajt(1, (uint8_t)z);
}

/* Rozruch według rysunku 24 noty katalogowej: działa bez względu na stan sterownika. */
static void lcd_init(void)
{
    LCD_E(0);
    LCD_RS(0);
    LCD_CZEKAJ_US(50000U);          /* ponad 40 ms od włączenia zasilania: czekamy 100 ms */
    LCD_CZEKAJ_US(50000U);
    lcd_polbajt(0x3U);              /* trzy razy "magistrala 8-bitowa" */
    LCD_CZEKAJ_US(10000);           /* ponad 4,1 ms */
    lcd_polbajt(0x3U);
    LCD_CZEKAJ_US(200);             /* ponad 100 us */
    lcd_polbajt(0x3U);
    LCD_CZEKAJ_US(60);
    lcd_polbajt(0x2U);              /* "magistrala 4-bitowa"; odtąd rozkazy w dwóch półbajtach */
    LCD_CZEKAJ_US(60);
    lcd_rozkaz(LCD_4BITY_2WIERSZE);
    lcd_rozkaz(LCD_WYLACZ);
    lcd_rozkaz(LCD_KASUJ);
    lcd_rozkaz(LCD_TRYB);
    lcd_rozkaz(LCD_WLACZ);
}

/* Kursor na wiersz 0...3 i kolumnę. Adresy początków wierszy dla ekranów 16 x 2 i 20 x 4. */
static void lcd_pozycja(uint8_t wiersz, uint8_t kolumna)
{
    static const uint8_t poczatek[4] = { 0x00U, 0x40U, 0x14U, 0x54U };

    lcd_rozkaz((uint8_t)(LCD_ADRES_DDRAM | (poczatek[wiersz & 3U] + kolumna)));
}

static void lcd_tekst(const char *t)
{
    while (*t != '\0') {
        lcd_znak(*t++);
    }
}

/* Własny znak numer 0...7: osiem wierszy wzoru, w każdym pięć młodszych bitów to punkty.
   Po zapisie trzeba ustawić kursor funkcją lcd_pozycja(), bo licznik adresu wskazuje CGRAM. */
static void lcd_wlasny_znak(uint8_t numer, const uint8_t *wzor)
{
    uint8_t i;

    lcd_rozkaz((uint8_t)(LCD_ADRES_CGRAM | ((numer & 7U) << 3)));
    for (i = 0; i < 8; i++) {
        lcd_bajt(1, wzor[i]);
    }
}

#endif
