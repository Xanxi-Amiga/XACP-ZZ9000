/* SPDX-License-Identifier: GPL-2.0-or-later */
/* B3c: reading the PK3 archives through the launcher.
 *
 * Every byte of an archive comes from the 68k by one bounded request
 * (port_pak_fetch, at most IO_BYTES).  B3b measured that Core1 spends 95 %
 * of a map load waiting for these requests, so this file only decides WHICH
 * bytes are asked for:
 *
 * 1. The end of each archive (central directory + end record) is read once
 *    and kept.  Minizip returns to the central directory for every member it
 *    opens (unzSetOffset), and to the end record for every private handle
 *    (unzOpen): with a single window per archive each of these visits threw
 *    the data window away and cost a 64 KiB request.
 *
 * 2. A member is fetched at its real size.  unzOpenCurrentFile gives the
 *    position of the local header and the compressed size (pakio_hint);
 *    the request is then that long instead of 64 KiB.
 *
 * Whatever is kept here is a copy of bytes of the file: a wrong hint or a
 * directory that is not found only costs requests, never wrong data.
 */
#include <stdlib.h>
#include <string.h>
#include "wire.h"
#include "pakio.h"

#define DIR_MAX   (2u*1024u*1024u)   /* largest archive tail kept in memory */
#define DIR_ALIGN 4096u              /* the kept tail starts on such a boundary */
#define HINT_BACK 4096u              /* stdio may start a little before the member */
#define FETCH_ROUND 2048u            /* sized requests are rounded up to this */

typedef struct { unsigned start, used; unsigned char data[IO_BYTES]; } pak_window;
typedef struct { unsigned char *data; unsigned start, tried; } pak_dir;

static pak_window win[NUM_FILES];
static pak_dir dir[NUM_FILES];
static struct { unsigned slot, pos, bytes; } hint;
static unsigned n_requests, n_bytes, n_sized, n_dir_bytes;

static unsigned le32(const unsigned char *p) {
    return (unsigned)p[0] | ((unsigned)p[1]<<8) | ((unsigned)p[2]<<16) | ((unsigned)p[3]<<24);
}
static int fetch(unsigned slot,unsigned pos,unsigned want,void *dst) {
    if(port_pak_fetch(slot,pos,want,dst)) return -1;
    n_requests++; n_bytes+=want;
    return 0;
}
/* Read the last IO_BYTES of the archive into its window, find the end record
   and keep everything from the first byte of the central directory. */
static void dir_load(unsigned slot,unsigned size) {
    pak_dir *d=&dir[slot];
    pak_window *w=&win[slot];
    unsigned tail, tpos, i, eocd, cd_size, start, len, done;
    unsigned char *mem;
    d->tried=1;
    if(slot==FOUR_SLOT || size<22u) return;          /* the loose demo is not an archive */
    tail=size<IO_BYTES?size:IO_BYTES; tpos=size-tail;
    w->used=0;
    if(fetch(slot,tpos,tail,w->data)) return;
    w->start=tpos; w->used=tail;
    for(i=tail-22u;;i--) {
        const unsigned char *p=w->data+i;
        if(p[0]==0x50 && p[1]==0x4b && p[2]==0x05 && p[3]==0x06) break;
        if(!i) return;                               /* no end record in the last 64 KiB */
    }
    eocd=tpos+i;
    cd_size=le32(w->data+i+12u);
    if(cd_size>eocd) return;
    start=eocd-cd_size;                              /* also right when bytes precede the archive */
    start&=~(DIR_ALIGN-1u);                          /* a buffered stream refills from the block before */
    len=size-start;
    if(len>DIR_MAX) return;
    mem=malloc(len);
    if(!mem) return;
    for(done=0;start+done<tpos;) {                   /* the part in front of the tail window */
        unsigned want=tpos-(start+done);
        if(want>IO_BYTES) want=IO_BYTES;
        if(fetch(slot,start+done,want,mem+done)) { free(mem); return; }
        done+=want;
    }
    memcpy(mem+done,w->data+(start+done-tpos),len-done);
    d->data=mem; d->start=start; n_dir_bytes+=len;
}
void pakio_hint(unsigned slot,unsigned pos,unsigned bytes) {
    if(pos>0x7fffffffu || bytes>0x7fffffffu-pos) { hint.bytes=0; return; }
    hint.slot=slot; hint.pos=pos; hint.bytes=bytes;
}
int pakio_read(unsigned slot,unsigned size,unsigned pos,void *buf,unsigned len) {
    pak_dir *d;
    pak_window *w;
    unsigned left, off;
    if(slot>=NUM_FILES) return -1;
    if(pos>=size || !len) return 0;
    left=size-pos;
    if(len>left) len=left;
    d=&dir[slot]; w=&win[slot];
    if(!d->tried) dir_load(slot,size);
    if(d->data && pos>=d->start) {
        memcpy(buf,d->data+(pos-d->start),len);
        return (int)len;
    }
    if(pos<w->start || pos-w->start>=w->used) {
        unsigned want=left<IO_BYTES?left:IO_BYTES;
        if(d->data && want>d->start-pos) want=d->start-pos;   /* the directory is already here */
        if(hint.bytes && hint.slot==slot && pos+HINT_BACK>=hint.pos && pos<hint.pos+hint.bytes) {
            unsigned need=hint.pos+hint.bytes-pos;            /* up to the end of the member */
            need=(need+FETCH_ROUND-1u)&~(FETCH_ROUND-1u);
            if(need<want) { want=need; n_sized++; }
        }
        w->used=0;
        if(fetch(slot,pos,want,w->data)) return -1;
        w->start=pos; w->used=want;
    }
    off=pos-w->start;
    if(len>w->used-off) len=w->used-off;
    memcpy(buf,w->data+off,len);
    return (int)len;
}
void pakio_stats(unsigned *requests,unsigned *bytes,unsigned *sized,unsigned *dir_bytes) {
    *requests=n_requests; *bytes=n_bytes; *sized=n_sized; *dir_bytes=n_dir_bytes;
    n_requests=n_bytes=n_sized=0;
}
