/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef PM_C1PROTO_H
#define PM_C1PROTO_H
/* A3 private PM extension for the Core1 quiescence observer.
 * Kept out of pm_protocol.h so the A2c/A2d transport header stays
 * byte-identical. Nothing here belongs to the XACP v1.8 ABI. */

/* Host assertion: "no Core1 client is left on the Amiga side". Masks the
 * Core1 hold until the next ARM_RUN. It is an override for boards where the
 * observer is unusable and for resident services the user wants to let idle;
 * the firmware never issues it by itself. */
#define PM_C1_RELEASE 0xa140u

/* The dead A2c "sticky" word (PM_GOV_STICKY, low half of the FAULT pair) now
 * carries the observer status, so the unchanged ZZPMCore 0.4 STATUS shows it.
 * It reads 0000 whenever no Core1 session is open, as before. */
#define C1_NONE     0u /* no open session, or nothing sampled yet            */
#define C1_BUSY     1u /* samples move, or a stationary loop that can exit   */
#define C1_FWIDLE   2u /* every sample inside the firmware image             */
#define C1_PARK     3u /* stationary on an unconditional closed loop         */
#define C1_INVALID  4u /* DBGPCSR reads 0xFFFFFFFF: sampling not permitted   */
#define C1_DEAD     5u /* the guarded read aborted: observer off until boot  */
#define C1_CLASS    0x0007u
#define C1_F_QUIET  0x0008u /* evidence complete: Core1 hold masked          */
#define C1_F_HOST   0x0010u /* PM_C1_RELEASE in force for this launch        */
#define C1_F_OFF8   0x0020u /* sample was P+8 (architected format, not A9)   */
#define C1_F_FAULT  0x0040u /* a guarded read aborted                        */
#define C1_F_OPEN   0x0080u /* a launch without recognised closure           */
/* bits 15:8: saturating count of broken quiet periods ("wakes") */

/* Observer page of the existing diagnostic window. Writing PM_C1_PAGE to
 * PM_COMMAND makes the next read of the PD_SNAP pair freeze this page instead
 * of the governor page. A 68k reader fetches that pair as two 16-bit reads
 * and the firmware serves each of them, so the selector lasts for exactly two
 * reads of PD_SNAP; both answer PC1_MAGIC:PC1_COUNT and the pairs follow at
 * PD_DATA. The selector is not a PM request: no token, no status change, no
 * effect on the governor. One diagnostic reader at a time, as before. With
 * this, A3 needs no change to main.c beyond the A2d patch. */
#define PM_C1_PAGE 0xa141u
#define PC1_MAGIC  0xc1a3u
enum pm_c1_index {
    PC1_STATUS,  /* low 16: status word above; high 16: samples inside core1_loop */
    PC1_LAST,    /* last raw DBGPCSR sample                                      */
    PC1_PARK,    /* address of the current run (park address when class PARK)    */
    PC1_RUN,     /* samples in the current run since its dwell started           */
    PC1_AGE,     /* dwell of the current run, Global Timer ticks >> 20 at DIV=2  */
    PC1_SAMPLES, /* guarded reads since boot                                     */
    PC1_WAKES,   /* quiet periods broken by a contradicting sample               */
    PC1_FAULT,   /* 0x80000000 | DFSR of the abort that disabled the observer    */
    PC1_COUNT
};
#endif
