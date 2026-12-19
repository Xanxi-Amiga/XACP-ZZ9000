| crt0.S - reset vectors and startup of the SYNTHETIC System 16B 68000 test program (tests only).
| This is not Sega code: it exists so that the ZZSystem16 Core1 blob can be exercised without any
| commercial ROM. ASCII only.
    .section .vectors,"ax"
    .long 0x00FFF000            | initial SSP (work RAM, below the MCU mailbox at 0xFFF0xx)
    .long _start                | initial PC
    .rept 26
    .long _trap
    .endr
    .long _irq4                 | vector 28: level 4 autovector = vblank (System16BFrame)
    .rept 227
    .long _trap
    .endr

    .text
    .globl _start
_start:
    move.w  #0x2700,%sr
    lea     0x00FFF000,%sp
    lea     __bss_start,%a0
    lea     __bss_end,%a1
1:  cmp.l   %a1,%a0
    bcc.s   2f
    clr.w   (%a0)+
    bra.s   1b
2:  jsr     main
3:  bra.s   3b

_irq4:
    addq.w  #1,0x00FFC000       | vblank counter (result word 0x00)
    rte

_trap:
    addq.w  #1,0x00FFC01E       | unexpected exceptions (result word 0x1E)
    rte
