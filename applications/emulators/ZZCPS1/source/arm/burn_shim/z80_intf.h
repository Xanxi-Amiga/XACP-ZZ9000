#ifndef ZZC_Z80_INTF_H
#define ZZC_Z80_INTF_H
/* z80_intf.h - the only "Zet" entry the retained CPS-1 files use: the 68000 RESET instruction
 * resets the sound Z80 (cps_mem.cpp, CPSResetCallback). Implemented in zzc_burn.cpp, which
 * forwards to the CZ80-based sound board in zzc_sound.c. ASCII only. */
void ZetReset();
#endif
