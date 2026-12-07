ENTRY(zzq_entry)
SECTIONS {
 . = 0x04900000;
 .text : { KEEP(*(.text.zzq_entry)) *(.text*) *(.rodata*) }
 .data : { *(.data*) *(.sdata*) }
 .ARM.extab : { *(.ARM.extab*) }
 .ARM.exidx : { __exidx_start = .; *(.ARM.exidx*) __exidx_end = .; }
 .local_bss (NOLOAD) : { *zzquake_mmu.c.o(.bss* COMMON) }
 ASSERT(. <= 0x04A80000, "blob / MMU table overlaps 512 KiB stack")
 .bss 0x30000000 (NOLOAD) : { _bss_start = .; *(.bss* COMMON) . = ALIGN(16); _bss_end = .; }
 ASSERT(_bss_end < 0x33000000, "excess engine BSS")
}
