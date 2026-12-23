/* Rozdział 48.7: wyświetlacz HD44780. Zamiast wyświetlacza działa model z pliku model_lcd.h,
   który pilnuje czasów z noty katalogowej; zawartość ekranu program wypisuje przez UART. */
#include <stdint.h>
#include "start.h"
#include "tekst.h"
#include "model_lcd.h"
#include "lcd.h"

static char t[24], pole[8];

/* Polskie litery: osiem wierszy po pięć punktów, bit 4 to lewa kolumna. Kod znaku = numer. */
static const uint8_t litery[7][8] = {
    { 0x00, 0x00, 0x0E, 0x01, 0x0F, 0x11, 0x0F, 0x02 },    /* 0 (i 8): a z ogonkiem */
    { 0x00, 0x00, 0x0E, 0x11, 0x1F, 0x10, 0x0E, 0x04 },    /* 1: e z ogonkiem */
    { 0x0C, 0x04, 0x06, 0x04, 0x0C, 0x04, 0x0E, 0x00 },    /* 2: l z kreską */
    { 0x02, 0x04, 0x0E, 0x11, 0x11, 0x11, 0x0E, 0x00 },    /* 3: o z kreską */
    { 0x02, 0x04, 0x0E, 0x10, 0x0E, 0x01, 0x1E, 0x00 },    /* 4: s z kreską */
    { 0x04, 0x00, 0x1F, 0x02, 0x04, 0x08, 0x1F, 0x00 },    /* 5: z z kropką */
    { 0x02, 0x04, 0x0E, 0x10, 0x10, 0x11, 0x0E, 0x00 }     /* 6: c z kreską */
};

static void liczba(uint32_t x)
{
    (void)u32_na_tekst_czesci(x, t);
    wyslij_tekst(t);
}

/* Zawartość pamięci ekranu: 16 znaków jako tekst (kody spoza ASCII jako kropka) i szesnastkowo. */
static void drukuj_wiersz(uint8_t adres)
{
    uint8_t i, z;

    wyslij_tekst("  |");
    for (i = 0; i < 16U; i++) {
        z = ml_ddram[adres + i];
        wyslij_znak((z >= 0x20U && z < 0x7FU) ? (char)z : '.');
    }
    wyslij_tekst("| ");
    for (i = 0; i < 16U; i++) {
        (void)u8_na_hex(ml_ddram[adres + i], t);
        wyslij_tekst(" ");
        wyslij_tekst(t);
    }
    wyslij_tekst("\r\n");
}

static void drukuj_ekran(void)
{
    drukuj_wiersz(0x00U);
    drukuj_wiersz(0x40U);
}

static void drukuj_wzor(uint8_t numer)      /* wzór własnego znaku z pamięci CGRAM modelu */
{
    uint8_t w, k, bajt;

    for (w = 0; w < 8U; w++) {
        bajt = ml_cgram[(uint8_t)(numer * 8U + w)];
        wyslij_tekst("  ");
        for (k = 0; k < 5U; k++) {
            wyslij_znak((bajt & (uint8_t)(0x10U >> k)) ? '#' : '.');
        }
        wyslij_tekst("  0x");
        (void)u8_na_hex(bajt, t);
        wyslij_tekst(t);
        wyslij_tekst("\r\n");
    }
}

/* Rozruch skrócony: od razu "magistrala 4-bitowa". Działa tylko czasem (wydruk poniżej). */
static void rozruch_skrocony(void)
{
    LCD_E(0);
    LCD_RS(0);
    LCD_CZEKAJ_US(50000U);
    LCD_CZEKAJ_US(50000U);
    lcd_polbajt(0x2U);
    LCD_CZEKAJ_US(60);
    lcd_rozkaz(LCD_4BITY_2WIERSZE);
    lcd_rozkaz(LCD_WYLACZ);
    lcd_rozkaz(LCD_KASUJ);
    lcd_rozkaz(LCD_TRYB);
    lcd_rozkaz(LCD_WLACZ);
}

/* Rozruch według noty, ale z przerwą 150 us zamiast ponad 4,1 ms po pierwszym półbajcie. */
static void rozruch_niecierpliwy(void)
{
    LCD_E(0);
    LCD_RS(0);
    LCD_CZEKAJ_US(50000U);
    LCD_CZEKAJ_US(50000U);
    lcd_polbajt(0x3U);
    LCD_CZEKAJ_US(150);
    lcd_polbajt(0x3U);
    LCD_CZEKAJ_US(150);
    lcd_polbajt(0x3U);
    LCD_CZEKAJ_US(60);
    lcd_polbajt(0x2U);
    LCD_CZEKAJ_US(60);
    lcd_rozkaz(LCD_4BITY_2WIERSZE);
    lcd_rozkaz(LCD_WYLACZ);
    lcd_rozkaz(LCD_KASUJ);
    lcd_rozkaz(LCD_TRYB);
    lcd_rozkaz(LCD_WLACZ);
}

static void proba_rozruchu(uint8_t rodzaj)
{
    static const char *const stany[3] = { "po wlaczeniu zasilania  ", "zostal w trybie 4 bitow ",
                                          "czeka na drugi polbajt  " };
    uint8_t stan, dobry;

    for (stan = 0; stan < 3U; stan++) {
        ml_zasilanie(stan);
        if (rodzaj == 1U) {
            rozruch_skrocony();
        } else if (rodzaj == 2U) {
            rozruch_niecierpliwy();
        } else {
            lcd_init();
        }
        lcd_tekst("OK");
        dobry = (uint8_t)(ml_4bity && ml_dwa_wiersze && ml_wlaczony && ml_za_wczesnie == 0
                          && ml_ddram[0] == (uint8_t)'O' && ml_ddram[1] == (uint8_t)'K');
        wyslij_tekst("  ");
        wyslij_tekst(stany[stan]);
        wyslij_tekst(dobry ? "dziala    " : "NIE DZIALA");
        wyslij_tekst("  ");
        liczba(ml_czas);
        wyslij_tekst("\r\n");
    }
}

/* Pasek z 16 pól po 5 kolumn: wartość 0...80. Znaki 1...4 to pola z 1...4 kolumnami. */
static void lcd_pasek(uint8_t wiersz, uint8_t wartosc)
{
    uint8_t i, pelnych = (uint8_t)(wartosc / 5U), reszta = (uint8_t)(wartosc % 5U);

    lcd_pozycja(wiersz, 0);
    for (i = 0; i < 16U; i++) {
        if (i < pelnych) {
            lcd_znak((char)0xFF);           /* pełne pole jest w pamięci ROM sterownika */
        } else if (i == pelnych && reszta != 0) {
            lcd_znak((char)reszta);
        } else {
            lcd_znak(' ');
        }
    }
}

static void ustaw_pasek(void)
{
    uint8_t n, w, wzor[8];

    for (n = 1; n <= 4U; n++) {
        for (w = 0; w < 8U; w++) {
            wzor[w] = (uint8_t)((0x1FU << (5U - n)) & 0x1FU);   /* n kolumn od lewej */
        }
        lcd_wlasny_znak(n, wzor);
    }
}

/* Temperatura w formacie Q12.4 w polu pięciu znaków, po niej stopień i litera C. */
static void pokaz_temperature(int16_t q4)
{
    static const uint8_t bitow_ulamka = 4U, miejsc = 1U;    /* przez zmienne: SDCC (-> 45.9) */
    uint8_t n = q_na_tekst(q4, bitow_ulamka, miejsc, t);

    do_prawej(t, n, pole, 5, ' ');
    lcd_pozycja(0, 0);
    lcd_tekst("Temp: ");
    lcd_tekst(pole);
    lcd_znak((char)0xDF);                   /* znak stopnia w zestawie A00 */
    lcd_znak('C');
}

int main(void)
{
    uint32_t start;
    uint8_t i;

    start_init();

    wyslij_tekst("rozruch wedlug noty; kolumny: stan sterownika, wynik, czas [us]\r\n");
    proba_rozruchu(0);
    wyslij_tekst("rozruch skrocony:\r\n");
    proba_rozruchu(1);
    wyslij_tekst("rozruch z przerwa 150 us zamiast 4,1 ms:\r\n");
    proba_rozruchu(2);

    wyslij_tekst("polskie litery z pamieci CGRAM:\r\n");
    ml_zasilanie(ML_START_8BITOW);
    lcd_init();
    for (i = 0; i < 7U; i++) {
        lcd_wlasny_znak(i, litery[i]);
    }
    lcd_pozycja(0, 0);
    lcd_tekst("Za\005\003\002\006 g\001\004l\010");     /* kod 8 to ten sam znak co kod 0 */
    lcd_pozycja(1, 0);
    lcd_tekst("\\ ~ 20x4");
    drukuj_ekran();
    wyslij_tekst("wzor znaku 0:\r\n");
    drukuj_wzor(0);

    wyslij_tekst("pomiar z paskiem, 25,06 st. C i 37 z 80:\r\n");
    ustaw_pasek();
    lcd_rozkaz(LCD_KASUJ);
    start = ml_czas;
    pokaz_temperature(0x0191);
    lcd_pasek(1, 37);
    start = ml_czas - start;
    drukuj_ekran();
    wyslij_tekst("  czas zapisu obu wierszy [us]: ");
    liczba(start);
    wyslij_tekst("\r\n");
    wyslij_tekst("nowe wartosci, -9,94 st. C i 5 z 80:\r\n");
    pokaz_temperature(-0x009F);
    lcd_pasek(1, 5);
    drukuj_ekran();

    wyslij_tekst("liczba bez pola: najpierw 100, potem 99 w tym samym miejscu:\r\n");
    lcd_rozkaz(LCD_KASUJ);
    lcd_pozycja(0, 0);
    (void)u16_na_tekst(100U, t);
    lcd_tekst(t);
    lcd_pozycja(0, 0);
    (void)u16_na_tekst(99U, t);
    lcd_tekst(t);
    drukuj_wiersz(0x00U);

    wyslij_tekst("rozkazy odrzucone do tej pory: ");
    liczba(ml_za_wczesnie);
    wyslij_tekst("\r\n");
    wyslij_tekst("kasowanie ekranu z czekaniem 60 us zamiast 3 ms, potem 40 znakow:\r\n");
    lcd_pozycja(0, 0);
    lcd_bajt(0, LCD_KASUJ);
    lcd_tekst("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcd");
    drukuj_ekran();
    wyslij_tekst("  znaki odrzucone przez sterownik: ");
    liczba(ml_za_wczesnie);
    wyslij_tekst("\r\nkoniec\r\n");
    while (1) {
    }
}
