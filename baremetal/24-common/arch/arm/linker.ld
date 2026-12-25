ENTRY(_start)
MEMORY { DDR (rwx) : ORIGIN = 0x87800000, LENGTH = 2M }
PHDRS { code PT_LOAD FLAGS(5); data PT_LOAD FLAGS(6); }
SECTIONS {
 .vectors : { KEEP(*(.vectors)) } > DDR :code
 .text : { *(.text.boot) *(.text*) } > DDR :code
 .rodata : { *(.rodata*) } > DDR :code
 .data : { *(.data*) } > DDR :data
 __image_end = .;
 .bss (NOLOAD) : ALIGN(8) {
  __bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(8); __bss_end = .;
 } > DDR :data
 .stacks (NOLOAD) : ALIGN(8) {
  . += 16384; __irq_top = .; . += 16384; __svc_top = .;
 } > DDR :data
 /DISCARD/ : { *(.comment) *(.note*) *(.ARM.exidx*) *(.ARM.extab*) }
}
ASSERT(__svc_top <= 0x87a00000, "DDR image/stack overflow")
ASSERT(__image_end - 0x87800000 <= 0x1ff000, "ROM payload too large")
