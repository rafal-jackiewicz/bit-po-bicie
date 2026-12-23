/* Dalszy ciąg tablicy wektorów STM32F103: przerwania układów peryferyjnych (rozdział 29).
   Plik dołączamy do programu, który takich przerwań używa. Skrypt linkera układa tę tablicę
   zaraz za szesnastoma wektorami rdzenia z pliku start_rdzenia.c.
   Program definiuje funkcję o jednej z poniższych nazw; pozostałe wektory prowadzą
   do Default_Handler, czyli do pętli bez końca. */
void Default_Handler(void);

#define SLABA   __attribute__((weak, alias("Brak_Obslugi")))
void Brak_Obslugi(void) { Default_Handler(); }

void EXTI0_IRQHandler(void) SLABA;      void EXTI1_IRQHandler(void) SLABA;
void EXTI2_IRQHandler(void) SLABA;      void EXTI3_IRQHandler(void) SLABA;
void EXTI4_IRQHandler(void) SLABA;      void EXTI9_5_IRQHandler(void) SLABA;
void EXTI15_10_IRQHandler(void) SLABA;  void ADC1_2_IRQHandler(void) SLABA;
void TIM1_UP_IRQHandler(void) SLABA;    void TIM2_IRQHandler(void) SLABA;
void TIM3_IRQHandler(void) SLABA;       void TIM4_IRQHandler(void) SLABA;
void I2C1_EV_IRQHandler(void) SLABA;    void SPI1_IRQHandler(void) SLABA;
void USART1_IRQHandler(void) SLABA;

__attribute__((section(".wektory_irq"), used))
static void (*const wektory_irq[43])(void) = {      /* indeks = numer przerwania (IRQ) */
    [0 ... 42] = Brak_Obslugi,                      /* najpierw wszystkie, potem wyjątki */
    [6]  = EXTI0_IRQHandler,        [7]  = EXTI1_IRQHandler,
    [8]  = EXTI2_IRQHandler,        [9]  = EXTI3_IRQHandler,
    [10] = EXTI4_IRQHandler,        [18] = ADC1_2_IRQHandler,
    [23] = EXTI9_5_IRQHandler,      [25] = TIM1_UP_IRQHandler,
    [28] = TIM2_IRQHandler,         [29] = TIM3_IRQHandler,
    [30] = TIM4_IRQHandler,         [31] = I2C1_EV_IRQHandler,
    [35] = SPI1_IRQHandler,         [37] = USART1_IRQHandler,
    [40] = EXTI15_10_IRQHandler,
};
