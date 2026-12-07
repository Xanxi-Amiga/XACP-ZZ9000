/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ZZQ3_PAKIO_H
#define ZZQ3_PAKIO_H
/* B3c: PK3 archives read through the launcher (core/pakio.c). */

/* Provided by the port: 'want' bytes (1..IO_BYTES) of archive 'slot' at 'pos'
   into dst.  0 when all the bytes arrived. */
int port_pak_fetch(unsigned slot,unsigned pos,unsigned want,void *dst);

/* Bytes copied (1..len, may be fewer than len), 0 at the end, -1 on a failed request. */
int pakio_read(unsigned slot,unsigned size,unsigned pos,void *buf,unsigned len);
/* The member that is about to be read: position of its local header, bytes it needs. */
void pakio_hint(unsigned slot,unsigned pos,unsigned bytes);
/* Requests and bytes since the last call, requests cut to the size of a member,
   bytes of directories kept in memory (total). */
void pakio_stats(unsigned *requests,unsigned *bytes,unsigned *sized,unsigned *dir_bytes);
#endif
