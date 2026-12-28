ENTRY(_start)

SECTIONS
{
    . = 0x87800000;
    .text : {
        KEEP(*(.text._start))
        *(.text*)
    }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) }
    .bss : { *(.bss*) *(COMMON) }
    ASSERT(SIZEOF(.bss) == 0, "Startup does not initialize .bss")
}
