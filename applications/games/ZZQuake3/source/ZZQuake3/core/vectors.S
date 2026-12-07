/* SPDX-License-Identifier: GPL-2.0-or-later */
/* ZZQuake3 B2: Core1 exception vectors, after ZZQuake's zzquake_abort.S.
 *
 * B1d ran with the vector base left by the firmware: a Core1 fault slid
 * through low memory back into the firmware idle loop and nothing was
 * reported.  Here an undefined instruction, a prefetch abort or a data abort
 * publishes one record in the Core1 part of the mailbox (word indexes of
 * include/wire.h, checked there by b2_asm_idx), raises FAILURE and parks.
 * EXIT_SAFE is not published: the 68k treats the stop as "not drained".
 *
 * The handlers use their own small stack.  A fault inside a handler (for
 * instance while reading the interrupted stack) keeps the first record and
 * parks at once.  ASCII only.
 */
    .equ MAIL,        0x04B00000
    .equ OFF_FAILURE, (67*4)
    .equ OFF_MARK,    (88*4)
    .equ OFF_PC,      (89*4)
    .equ OFF_FAR,     (90*4)
    .equ OFF_FSR,     (91*4)
    .equ OFF_SPSR,    (92*4)
    .equ OFF_LR,      (93*4)
    .equ OFF_SP,      (94*4)
    .equ OFF_R0,      (95*4)
    .equ OFF_R1,      (112*4)
    .equ OFF_R2,      (113*4)
    .equ OFF_R3,      (114*4)
    .equ OFF_R12,     (115*4)
    .equ OFF_STK0,    (116*4)

    .equ MARK_UNDF,   0xBADB00DD
    .equ MARK_PABT,   0xBADB00AF
    .equ MARK_DABT,   0xBADD0DAB

    .section .text.vectors, "ax"
    .arm
    .align 5
    .global zz_vector_table
zz_vector_table:
    ldr     pc, .Lv_other
    ldr     pc, .Lv_undef
    ldr     pc, .Lv_other
    ldr     pc, .Lv_pabt
    ldr     pc, .Lv_dabt
    nop
    ldr     pc, .Lv_other
    ldr     pc, .Lv_other
.Lv_undef:  .word zz_undef_h
.Lv_pabt:   .word zz_pabt_h
.Lv_dabt:   .word zz_dabt_h
.Lv_other:  .word zz_other_h

zz_undef_h:
    ldr     sp, =zz_exc_stack_top
    stmfd   sp!, {r0-r7, r12, lr}
    ldr     r0, =MARK_UNDF
    sub     r1, lr, #4
    mov     r2, #0
    mov     r3, #0
    b       zz_fault_common

zz_pabt_h:
    ldr     sp, =zz_exc_stack_top
    stmfd   sp!, {r0-r7, r12, lr}
    ldr     r0, =MARK_PABT
    sub     r1, lr, #4
    mrc     p15, 0, r2, c6, c0, 2
    mrc     p15, 0, r3, c5, c0, 1
    b       zz_fault_common

zz_dabt_h:
    ldr     sp, =zz_exc_stack_top
    stmfd   sp!, {r0-r7, r12, lr}
    ldr     r0, =MARK_DABT
    sub     r1, lr, #8
    mrc     p15, 0, r2, c6, c0, 0
    mrc     p15, 0, r3, c5, c0, 0

    /* r0 mark, r1 faulting pc, r2 fault address, r3 fault status */
zz_fault_common:
    ldr     r12, =MAIL
    ldr     r4, =zz_fault_depth
    ldr     r5, [r4]
    add     r6, r5, #1
    str     r6, [r4]
    cmp     r5, #0
    bne     .Lpark                  /* nested: the first record stands */

    str     r1, [r12, #OFF_PC]
    str     r2, [r12, #OFF_FAR]
    str     r3, [r12, #OFF_FSR]
    mrs     r5, spsr
    str     r5, [r12, #OFF_SPSR]
    ldr     r6, [sp, #0]
    str     r6, [r12, #OFF_R0]
    ldr     r6, [sp, #4]
    str     r6, [r12, #OFF_R1]
    ldr     r6, [sp, #8]
    str     r6, [r12, #OFF_R2]
    ldr     r6, [sp, #12]
    str     r6, [r12, #OFF_R3]
    ldr     r6, [sp, #32]
    str     r6, [r12, #OFF_R12]

    /* sp and lr of the interrupted mode (never drop to user mode) */
    mrs     r4, cpsr
    and     r6, r5, #0x1F
    cmp     r6, #0x10
    moveq   r6, #0x1F
    bic     r7, r4, #0x1F
    orr     r7, r7, r6
    orr     r7, r7, #0xC0
    msr     cpsr_c, r7
    mov     r2, sp
    mov     r3, lr
    msr     cpsr_c, r4
    str     r3, [r12, #OFF_LR]
    str     r2, [r12, #OFF_SP]
    str     r0, [r12, #OFF_MARK]    /* the record is usable from here */
    dsb

    /* four words of the interrupted stack; a bad pointer nests and parks */
    bic     r2, r2, #3
    ldr     r6, [r2, #0]
    str     r6, [r12, #(OFF_STK0+0)]
    ldr     r6, [r2, #4]
    str     r6, [r12, #(OFF_STK0+4)]
    ldr     r6, [r2, #8]
    str     r6, [r12, #(OFF_STK0+8)]
    ldr     r6, [r2, #12]
    str     r6, [r12, #(OFF_STK0+12)]

.Lpark:
    ldr     r12, =MAIL
    mov     r6, #1
    str     r6, [r12, #OFF_FAILURE]
    clrex
    dsb
    b       zzq_park

    /* reset, SVC, IRQ, FIQ: none is expected (interrupts stay masked) */
zz_other_h:
    ldr     sp, =zz_exc_stack_top
    ldr     r12, =MAIL
    ldr     r0, =0xBAD2BAD2
    ldr     r1, [r12, #OFF_MARK]
    cmp     r1, #0
    streq   r0, [r12, #OFF_MARK]
    b       .Lpark
    .ltorg

    /* SCTLR.V = 0 (vectors at VBAR), VBAR = our table.  Called with the MMU
       off at entry: the blob is identity-mapped afterwards, same address. */
    .global zz_install_vectors
    .type   zz_install_vectors, %function
zz_install_vectors:
    mrc     p15, 0, r0, c1, c0, 0
    bic     r0, r0, #(1 << 13)
    mcr     p15, 0, r0, c1, c0, 0
    isb
    ldr     r0, =zz_vector_table
    mcr     p15, 0, r0, c12, c0, 0
    isb
    bx      lr
    .size   zz_install_vectors, . - zz_install_vectors
    .ltorg

    .section .data
    .align 3
    .global zz_fault_depth
zz_fault_depth:
    .word   0
    .word   0
zz_exc_stack:
    .space  512
zz_exc_stack_top:
    .end
