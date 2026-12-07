/* SPDX-License-Identifier: GPL-2.0-or-later */

    .section .text.zzq_entry, "ax"
    .global  zzq_entry
    .type    zzq_entry, %function

zzq_entry:

    ldr     r1, =zzq_saved
    str     sp, [r1, #0]
    str     lr, [r1, #4]
    mrc     p15, 0, r2, c1, c0, 0
    str     r2, [r1, #8]
    mrc     p15, 0, r2, c2, c0, 0
    str     r2, [r1, #12]
    mrc     p15, 0, r2, c2, c0, 2
    str     r2, [r1, #16]
    mrc     p15, 0, r2, c3, c0, 0
    str     r2, [r1, #20]
    mrc     p15, 0, r2, c12, c0, 0
    str     r2, [r1, #24]
    mrc     p15, 0, r2, c1, c0, 2
    str     r2, [r1, #28]
    mrc     p15, 0, r2, c1, c0, 1
    str     r2, [r1, #32]

    mrc     p15, 0, r12, c1, c0, 2
    orr     r12, r12, #(0xF << 20)
    mcr     p15, 0, r12, c1, c0, 2
    isb
    mov     r12, #0x40000000
    vmsr    fpexc, r12
    isb

    /* Preserve the firmware return context across the MMU takeover. This
       table is 32-byte aligned and spans exactly two Cortex-A9 cache lines. */
    mcr     p15, 0, r1, c7, c10, 1
    add     r2, r1, #32
    mcr     p15, 0, r2, c7, c10, 1
    dsb
    /* Firmware just flushed Core1 L1. Disable translation and caching before
       the first use of the private stack, including the C bootstrap prologue. */
    mrc     p15, 0, r2, c1, c0, 0
    bic     r2, r2, #0x1000
    bic     r2, r2, #5
    mcr     p15, 0, r2, c1, c0, 0
    isb
    ldr     sp, =0x04AFFFF0
    /* B2: our own exception vectors before anything can fault (core/vectors.S).
       The firmware value of VBAR was saved above. */
    bl      zz_install_vectors
    ldr     r3, =0x04B00000
    ldr     r2, =0x5133454E
    str     r2, [r3, #(65*4)]       /* ENTRY_SEEN */
    dsb
    b       core1_entry

    .global zzq_return_to_firmware
    .type   zzq_return_to_firmware, %function
zzq_return_to_firmware:
    ldr     r1, =zzq_saved
    dsb

    ldr     r2, [r1, #24]
    mcr     p15, 0, r2, c12, c0, 0
    isb

    ldr     r3, =0x04B00000
    ldr     r0, [r3, #(75*4)]       /* RESTORE */
    cmp     r0, #0
    beq     .Lskip_restore

    ldr     r2, [r1, #20]
    mcr     p15, 0, r2, c3, c0, 0
    ldr     r2, [r1, #16]
    mcr     p15, 0, r2, c2, c0, 2
    ldr     r2, [r1, #12]
    mcr     p15, 0, r2, c2, c0, 0
    ldr     r2, [r1, #28]
    mcr     p15, 0, r2, c1, c0, 2
    isb
    ldr     r2, [r1, #8]
    mcr     p15, 0, r2, c1, c0, 0
    dsb
    isb

.Lskip_restore:
    mov     r2, #0
    mcr     p15, 0, r2, c8, c7, 0
    mcr     p15, 0, r2, c7, c5, 0
    mcr     p15, 0, r2, c7, c5, 6
    dsb
    isb

    ldr     r3, =0x04B00000
    ldr     r2, =0xC0DEBAD1
    str     r2, [r3, #(71*4)]       /* RETURNED */
    dsb

    ldr     sp, [r1, #0]
    ldr     lr, [r1, #4]
    bx      lr

    .size zzq_return_to_firmware, . - zzq_return_to_firmware

    .global zzq_park
    .type zzq_park, %function
zzq_park:
    /* The game has drained its GPU work. Clean/invalidate Core1 L1 by
       set/way before publishing the park marker. Never touch shared L2.
       Cortex-A9 L1 D-cache: 32-byte lines, 256 sets, four ways. */
    dsb
    mov r0, #0
1:  mov r1, #0
2:  orr r2, r0, r1, lsl #5
    mcr p15, 0, r2, c7, c14, 2
    add r1, r1, #1
    cmp r1, #256
    bne 2b
    adds r0, r0, #0x40000000
    bne 1b
    dsb
    ldr r3, =0x04B00000
    ldr r2, =0x5133504B
    str r2, [r3, #(70*4)]           /* PARKED */
    dsb
3:  wfe
    b 3b
    .size zzq_park, . - zzq_park

    .section .data
    .align 5
    .global zzq_saved
zzq_saved:
    .space 40
    .end

