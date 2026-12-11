| crt0.S - reset vectors and startup of the SYNTHETIC CPS-2 68000 test program (tests only).
| This is not Capcom code: it exists so that the ZZCPS-2 Core1 blob can be exercised without any
| commercial ROM. The vector table stays in clear (the 68000 reads it as data); everything from
| 0x400 on is encrypted by tests/make_synth_cps2.py. ASCII only.
    .section .vectors,"ax"
    .long 0x00FFFF00            | initial SSP (work RAM)
    .long _start                | initial PC
    .rept 24
    .long _trap
    .endr
    .long _irq2                 | vector 26: level 2 autovector = vblank
    .long _trap                 | vector 27
    .long _irq4                 | vector 28: level 4 autovector = raster interrupt
    .long _trap                 | vector 29
    .long _irq6                 | vector 30: level 6 = raster at vblank
    .rept 225
    .long _trap
    .endr

    .text
    .globl _start
_start:
    move.w  #0x2700,%sr
    lea     0x00FFFF00,%sp
    lea     __bss_start,%a0
    lea     __bss_end,%a1
1:  cmp.l   %a1,%a0
    bcc.s   2f
    clr.w   (%a0)+
    bra.s   1b
2:  jsr     main
3:  bra.s   3b

_irq2:
    addq.w  #1,vbl
    move.w  #0xFFC0,0x0080410C  | scroll 1 X back to the top-slice value
    rte

_irq4:
    addq.w  #1,rast
    move.w  #0xFFC8,0x0080410C  | scroll 1 X + 8 pixels for the lower slice
    rte

_irq6:
    addq.w  #1,vbl
    addq.w  #1,rast
    rte

_trap:
    move.w  #0xDEAD,0x00FF8100
4:  bra.s   4b
