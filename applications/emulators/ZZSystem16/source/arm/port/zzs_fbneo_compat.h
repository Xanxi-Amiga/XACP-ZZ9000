/*
 * zzs_fbneo_compat.h - the few FBNeo names the MCS-51 core of FBNeo (arm/fbneo/cpu/i8051) uses
 * that the FB Alpha 2012 headers of this tree do not have. Given to the compiler with -include
 * for those files only, so they stay byte-identical to FBNeo. Values from FBNeo burn/burn.h.
 * ASCII only.
 */
#ifndef ZZS_FBNEO_COMPAT_H
#define ZZS_FBNEO_COMPAT_H

#include <stddef.h>

#define CPU_IRQSTATUS_NONE  0
#define CPU_IRQSTATUS_ACK   1
#define CPU_IRQSTATUS_AUTO  2
#define CPU_IRQSTATUS_HOLD  4

#define STRUCT_SIZE_HELPER(type, member) offsetof(type, member) + sizeof(((type*)0)->member)

/* random numbers of the DS5002FP variant only (not used here): arm/zzs_stubs.cpp */
unsigned int BurnRandom();
void BurnRandomScan(int nAction);

#endif
