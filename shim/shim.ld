/* Minimal linker script for S5PV210 smoke binary */
ENTRY(_start)
SECTIONS
{
    . = 0x0;
    .text : { *(.text) }
    .rodata : { *(.rodata) }
    .data : { *(.data) }
    .bss : { *(.bss) }
    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.attributes) *(.note*) *(.comment*) }
}
