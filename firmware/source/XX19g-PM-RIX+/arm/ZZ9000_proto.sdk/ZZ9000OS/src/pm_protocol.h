/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef PM_PROTOCOL_H
#define PM_PROTOCOL_H
/* Experimental XX19g Core0-only register API. 16-bit Amiga accesses.
 * 0x0000..0x0fff is ARM-serviced; 0x1000..0x1fff is intercepted by PL.
 * Separate from the original XACP commands and Core1 launch registers. */
#define PM_ID       0x0f00u
#define PM_ABI      0x0f02u
#define PM_STATUS   0x0f04u
#define PM_DIV      0x0f06u
#define PM_RIXSTATE 0x0f08u
#define PM_RIXERR   0x0f0au
#define PM_POLICY   0x0f0cu
#define PM_ERROR    0x0f0eu
#define PM_COMMAND  0x0f10u /* read: last command; write: request */
#define PM_TOKEN    0x0f12u /* read: token; write: confirm clock */
#define PM_REJECT   0x0f14u /* write token: reject provisional clock */
#define PM_SLEEP    0x0f14u /* read: low 16 bits of sleep count */
#define PM_WAKE     0x0f16u
#define PM_GT_HI    0x0f18u /* bits 31:16 of global timer low word */
#define PM_TREE_OK  0x0f1au
#define PM_SIGNATURE 0x5a50u
#define PM_VERSION  0x0101u
#define PM_IDLE     0u
#define PM_BUSY     1u
#define PM_DONE     2u
#define PM_FAILED   3u
#define PM_CONFIRM  4u
#define PM_NORMAL   0xa101u
#define PM_SUMMER   0xa102u
#define PM_ECO      0xa103u
#define PM_LOW      0xa104u
#define PM_MIN      0xa105u
#define PM_ON       0xa110u
#define PM_AUTO     0xa111u
#define PM_OFF      0xa112u
#define PM_E_BADTREE 1u
#define PM_E_CLOCK   2u
#define PM_E_RESTORE 3u
#define PM_E_CONFIRM 4u
#define PM_E_RIX     5u
#define PM_E_ACTIVE  6u
#define PM_E_TIMEOUT 7u
#define PM_E_HW      8u
#define PM_POL_ON    1u
#define PM_POL_AUTO  2u
#define PM_POL_PARK  3u
/* Backward-compatible extension: legacy ABI and fixed commands unchanged. */
#define PM_GOV_ID 0x0f1cu
#define PM_GOV_STATE 0x0f20u
#define PM_GOV_BLOCK 0x0f22u
#define PM_GOV_DOWN 0x0f24u
#define PM_GOV_UP 0x0f26u
#define PM_GOV_FAULT 0x0f28u
#define PM_GOV_STICKY 0x0f2au
#define PM_GOV_MEASURED 0x0f2cu
#define PM_GOV_OBSERVED 0x0f2eu
#define PM_E_QUALIFY 9u
#define PM_GOV_SIGNATURE 0x474fu
#define PM_GOV_VERSION 0x0101u
#define PM_OBS333 0xa120u
#define PM_OBS222 0xa121u
#define PM_OBS166 0xa122u /* A3c ECO+ qualification */
#define PM_GOV333 0xa130u
#define PM_GOV222 0xa131u
#define PM_GOV166 0xa132u /* A3c ECO+ LIVE */
/* Additive capability in PM_GOV_STATE low byte, separate from mode,
 * would_idle and base. Legacy ABI and mode/base masks remain valid. */
#define PM_GOV_CAP_ECO_PLUS 0x0080u
#define GOV_CORE1 0x0001u
#define GOV_MP3 0x0002u
#define GOV_MIDI 0x0004u
#define GOV_IMAGE 0x0008u
#define GOV_GPUJOB 0x0010u
#define GOV_AUDIO 0x0020u
#define GOV_NETWORK 0x0040u /* reserved; no permanent network hold in A2b */
#define GOV_STORAGE 0x0080u
#define GOV_RIX 0x0100u
#define GOV_OTHER 0x0200u
#endif
