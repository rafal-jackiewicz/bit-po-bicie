/* Minimalny start programu na STM32F103: tablica wektorów i procedura resetu.
   Wyjaśnienie: rozdział 25. */
#include <stdint.h>

extern uint32_t _etext, _sdata, _edata, _sbss, _ebss, _estack;
int main(void);

void Reset_Handler(void)
{
    uint32_t *zrodlo = &_etext, *cel = &_sdata;
    while (cel < &_edata) *cel++ = *zrodlo++;   /* wartości początkowe zmiennych: Flash -> RAM */
    for (cel = &_sbss; cel < &_ebss; cel++) *cel = 0;   /* zmienne bez wartości początkowej = 0 */
    main();
    while (1) { }
}

void Default_Handler(void) { while (1) { } }

void NMI_Handler(void)       __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)   __attribute__((weak, alias("Default_Handler")));

__attribute__((section(".wektory"), used))
static void (*const wektory[16])(void) = {
    (void (*)(void))&_estack,   /* 0: początkowa wartość wskaźnika stosu */
    Reset_Handler,              /* 1: reset */
    NMI_Handler,                /* 2 */
    HardFault_Handler,          /* 3 */
    [15] = SysTick_Handler,
};
/* Wektory przerwań układów peryferyjnych są w osobnym pliku wektory_irq.c (rozdział 29). */
