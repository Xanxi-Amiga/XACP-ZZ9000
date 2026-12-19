/* prog.ld - synthetic System 16B 68000 test program (tests only). */
ENTRY(_start)
MEMORY { rom : ORIGIN = 0x000000, LENGTH = 0x40000  ram : ORIGIN = 0xFFC000, LENGTH = 0x2000 }
SECTIONS {
  .vectors 0x000000 : { KEEP(*(.vectors)) } > rom
  .text 0x000400 : { *(.text*) *(.rodata*) __text_end = .; } > rom
  .bss (NOLOAD) : { __bss_start = .; *(.bss*) *(COMMON) . = ALIGN(2); __bss_end = .; } > ram
  /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) *(.data*) }
}
