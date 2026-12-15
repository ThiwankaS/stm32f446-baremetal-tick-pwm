/* Entry point symbol for debugger and ELF header */
ENTRY(Reset_Handler)

/* Physical memory regions of the STM32F446RE */
MEMORY
{
  FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 512K
  RAM   (xrw) : ORIGIN = 0x20000000, LENGTH = 128K
}

/* Top of SRAM (0x20000000 + 128 KB = 0x20020000) */
_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
  /* 1. Interrupt Vector Table at very start of Flash */
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(4);
  } >FLASH

  /* 2. Executable code and read-only constants in Flash */
  .text :
  {
    . = ALIGN(4);
    *(.text)
    *(.text*)
    *(.rodata)
    *(.rodata*)
    KEEP(*(.init))
    KEEP(*(.fini))
    . = ALIGN(4);
  } >FLASH

  /* 3. C++ global constructor function pointer table in Flash */
  .init_array :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN(__init_array_start = .);
    KEEP(*(SORT(.init_array.*)))
    KEEP(*(.init_array*))
    PROVIDE_HIDDEN(__init_array_end = .);
    . = ALIGN(4);
  } >FLASH

  /* Flash source address where initial values of .data are stored */
  _sidata = LOADADDR(.data);

  /* 4. Initialized global/static variables (stored in Flash, copied to RAM) */
  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)
    . = ALIGN(4);
    _edata = .;
  } >RAM AT> FLASH

  /* 5. Zero-initialized global/static variables (RAM only) */
  .bss :
  {
    . = ALIGN(4);
    _sbss = .;
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
    __bss_end__ = _ebss;
  } >RAM

  /* 6. End of static RAM usage (used by _sbrk if malloc/new is called) */
  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE(end = .);
    PROVIDE(_end = .);
    . = . + 0x400; /* Reserve minimum 1 KB heap */
    . = . + 0x800; /* Reserve minimum 2 KB stack */
    . = ALIGN(8);
  } >RAM
}