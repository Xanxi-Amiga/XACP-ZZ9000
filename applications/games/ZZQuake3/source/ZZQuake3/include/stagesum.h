/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ZZQ3_STAGESUM_H
#define ZZQ3_STAGESUM_H
/* B3d: check sum of a payload Core1 puts in the staging buffer for the 68k
   (console text, bench result, music names, bytes of a configuration file).

   The B3b and B3c logs hold lines where the launcher wrote the PREVIOUS
   content of the staging buffer under the length of the new request: it had
   read the buffer before the bytes of Core1 were visible to it.  The request
   now carries this sum in ARG2 (never 0; 0 = no sum, as before B3d).  The
   launcher reads again until the sum matches; if it never does it answers
   RESULT_STALE and Core1 sends the payload again.  The exchange and its
   order are otherwise unchanged. */
#define RESULT_STALE 0x80005354ul
static inline unsigned long zz_stage_sum(const unsigned char *p,unsigned long n) {
    unsigned long h=0x811c9dc5ul;
    while(n--) { h=((h^*p++)*16777619ul)&0xfffffffful; }
    return h?h:1ul;
}
#endif
