/* Rozdział 41.5–41.6: CAN w trybie pętli zwrotnej (nadajnik połączony wewnętrznie z odbiornikiem,
   bez układu nadawczo-odbiorczego i bez drugiego węzła). Program ustawia 125 kb/s, filtr
   przepuszczający identyfikatory 0x120..0x123 i wysyła trzy ramki. Blue Pill, zegar 8 MHz. */
#include <stdint.h>
#include "stm32f103xb.h"
#include "start.h"
#include "liczby.h"
#include "can_rachunki.h"

#define F_PCLK1     8000000UL
#define PREDKOSC    125000UL

static can_bit_t bit;

static uint8_t can_init(void)
{
    if (!can_dobierz(F_PCLK1, PREDKOSC, 875, &bit)) {
        return 0;
    }
    RCC->APB1ENR |= RCC_APB1ENR_CAN1EN;
    CAN1->MCR = CAN_MCR_INRQ;                       /* wyjście z uśpienia, żądanie inicjalizacji */
    while (!(CAN1->MSR & CAN_MSR_INAK)) {
    }
    CAN1->BTR = can_btr(&bit, 1) | CAN_BTR_LBKM;    /* nastawy bitu; pętla zwrotna */

    CAN1->FMR |= CAN_FMR_FINIT;                     /* filtry wolno zmieniać tylko w tym trybie */
    CAN1->FA1R &= ~1UL;                             /* bank 0 wyłączony na czas zmian */
    CAN1->FS1R |= 1UL;                              /* jeden filtr 32-bitowy */
    CAN1->FM1R &= ~1UL;                             /* tryb: wzorzec i maska */
    CAN1->sFilterRegister[0].FR1 = CAN_F32_STD(0x120);
    CAN1->sFilterRegister[0].FR2 = CAN_F32_MASKA(0x7FC);
    CAN1->FFA1R &= ~1UL;                            /* pasujące ramki do kolejki FIFO 0 */
    CAN1->FA1R |= 1UL;
    CAN1->FMR &= ~CAN_FMR_FINIT;

    CAN1->MCR &= ~CAN_MCR_INRQ;                     /* praca normalna */
    while (CAN1->MSR & CAN_MSR_INAK) {
    }
    return 1;
}

/* Wyślij ramkę z identyfikatorem 11-bitowym i najwyżej czterema bajtami danych */
static void can_wyslij(uint16_t id, uint32_t dane, uint8_t dlugosc)
{
    while (!(CAN1->TSR & CAN_TSR_TME0)) {           /* skrzynka nadawcza 0 wolna? */
    }
    CAN1->sTxMailBox[0].TDTR = dlugosc;
    CAN1->sTxMailBox[0].TDLR = dane;
    CAN1->sTxMailBox[0].TIR = ((uint32_t)id << 21) | CAN_TI0R_TXRQ;     /* start nadawania */
    while (!(CAN1->TSR & CAN_TSR_RQCP0)) {          /* żądanie zakończone */
    }
    CAN1->TSR = CAN_TSR_RQCP0;                      /* kasowanie zapisem jedynki */
}

/* Odbierz ramkę z kolejki FIFO 0; zwraca 0, gdy kolejka jest pusta */
static uint8_t can_odbierz(uint16_t *id, uint32_t *dane)
{
    if (!(CAN1->RF0R & CAN_RF0R_FMP0)) {
        return 0;
    }
    *id = (uint16_t)(CAN1->sFIFOMailBox[0].RIR >> 21);
    *dane = CAN1->sFIFOMailBox[0].RDLR;
    CAN1->RF0R = CAN_RF0R_RFOM0;            /* zwolnij skrzynkę: następna ramka na wierzch */
    return 1;
}

static void hex3(uint16_t x)
{
    static const char znaki[] = "0123456789ABCDEF";

    wyslij_znak(znaki[(x >> 8) & 0x0FU]);
    wyslij_znak(znaki[(x >> 4) & 0x0FU]);
    wyslij_znak(znaki[x & 0x0FU]);
}

int main(void)
{
    static const uint16_t wysylane[] = { 0x120, 0x200, 0x123 };
    uint16_t id;
    uint32_t dane;
    uint8_t i, odebranych = 0;

    start_init();
    if (!can_init()) {
        wyslij_tekst("brak nastaw\r\n");
    }
    wyslij_tekst("BRP ");
    wyslij_liczbe(bit.brp);
    wyslij_tekst(", BS1 ");
    wyslij_liczbe(bit.bs1);
    wyslij_tekst(", BS2 ");
    wyslij_liczbe(bit.bs2);
    wyslij_tekst("\r\n");
    for (i = 0; i < 3; i++) {
        can_wyslij(wysylane[i], 0x1000UL + i, 4);
        wyslij_tekst("wyslano 0x");
        hex3(wysylane[i]);
        wyslij_tekst("\r\n");
    }
    while (can_odbierz(&id, &dane)) {
        wyslij_tekst("odebrano 0x");
        hex3(id);
        wyslij_tekst(" dane ");
        wyslij_liczbe(dane);
        wyslij_tekst("\r\n");
        odebranych++;
    }
    wyslij_tekst("odebranych ");
    wyslij_liczbe(odebranych);
    wyslij_tekst("\r\nkoniec\r\n");
    while (1) {
    }
}
