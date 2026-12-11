/* prog.ld - synthetic CPS-2 68000 test program (tests only): code below 0x100000 (the encrypted
   range of the test key), the constant data read with absolute addresses at 0x200000, in clear. */
ENTRY(_start)
MEMORY { rom : ORIGIN = 0x000000, LENGTH = 0x280000  ram : ORIGIN = 0xFF0000, LENGTH = 0x8000 }
SECTIONS {
  .vectors 0x000000 : { KEEP(*(.vectors)) } > rom
  .text 0x000400 : { *(.text*) __text_end = .; } > rom
  .rodata 0x200000 : { *(.rodata*) } > rom
  .bss (NOLOAD) : { __bss_start = .; *(.bss*) *(COMMON) . = ALIGN(2); __bss_end = .; } > ram
  /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) *(.data*) }
}
