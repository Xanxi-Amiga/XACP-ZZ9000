/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef PM_DIAG_H
#define PM_DIAG_H
/* Private PM read-only pairs. Never part of the v1.8 XACP transport.
 * A 16-bit read at SNAP freezes one copy, then read the pairs in order.
 * Read seq twice around the entire set to catch concurrent readers.
 * Each pair is big-endian to the 68k, regardless of host C byte order. */
#define PD_SNAP      0x0f30u
#define PD_MAGIC     0xd201u
#define PD_DATA      (PD_SNAP+4u)
enum pm_diag_index {
    PD_SEQ, PD_STATE, PD_BLOCK, PD_HISTORY, PD_LOOPS, PD_ELIGIBLE, PD_SAMPLES,
    PD_GT_HI, PD_GT_LO, PD_MAX_GAP, PD_CLOCK_ERR,
    PD_AGE, PD_OLD_AGE, PD_MAX_AGE, PD_OLD_MAX, PD_WOULD,
    PD_RTG, PD_DMA, PD_DMA_LAST, PD_IRQ, PD_POLL, PD_IGNORED, PD_BG_LAST,
    PD_WAKE_REQ, PD_REQ_LAST, PD_CMD_LAST, PD_PM_BUSY,
    PD_RTG_LAST, PD_IRQ_LAST, PD_POLL_LAST, PD_DMA_MASK,
    PD_RIX_BUSY, PD_RIX_LAST, PD_RIX_ERR, PD_LAST_HOLD,
    PD_RUNS, PD_STOPS, PD_RESETS, PD_ENTRY, PD_PREV_ENTRY, PD_LAST_EDGE,
    PD_C1_POLLS, PD_C1_MARKS, PD_C1_RETURNS, PD_C1_AMBIG, PD_C1_ACTIVE,
    PD_PRE_RUN_DIV, PD_PRE_CMD_DIV, PD_WARM, PD_FAIL, PD_UPDOWN,
    PD_COUNT
};
#define PD_LIMIT (PD_DATA+4u*PD_COUNT)
typedef char pd_window_fits[(PD_LIMIT<=0x1000u)?1:-1];
/* All time intervals use (raw ticks >> 20) at normal rate, saturated.
 * The actual threshold and the two would bits use unscaled 64-bit ticks. */
#endif
