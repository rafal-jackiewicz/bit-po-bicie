/* Skrypt linkera dla STM32F103C8T6: 64 KB Flash, 20 KB RAM. Wyjaśnienie: rozdział 25. */
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 64K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}
_estack = ORIGIN(RAM) + LENGTH(RAM);
ENTRY(Reset_Handler)
SECTIONS
{
    .text : { KEEP(*(.wektory)) KEEP(*(.wektory_irq)) *(.text*) *(.rodata*) . = ALIGN(4); _etext = .; } > FLASH
    /* .ARM.exidx: tablice dla obsługi wyjątków języka C++, które biblioteka libgcc dołącza
       razem z dzieleniem 64-bitowym. W programie w C są zbędne, a zostawione trafiłyby między
       kod i dane: dane inicjowane leżałyby wtedy dalej, niż wskazuje _etext, i procedura
       startowa kopiowałaby je z niewłaściwego miejsca (-> 52.6). */
    /DISCARD/ : { *(.ARM.exidx*) }
    .data : { _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > RAM AT > FLASH
    .bss  : { _sbss = .; *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } > RAM
}
