/*
 * zzc_kabuki.c - "Kabuki" Z80 decryption of the CPS-1 QSound boards, for ZZCPS-1 (A5).
 *
 * The Kabuki is a custom Z80 that runs encrypted code: every byte of 0x0000-0x7FFF decodes to
 * one value when fetched as an opcode and to another when read as data (operands included).
 * The banked music data at 0x8000-0xBFFF is not encrypted.
 *
 * Derived from FB Alpha 2012 kabuki.cpp ("based on the MAME source code"), itself from MAME
 * kabuki.cpp: bitswap1/bitswap2/bytedecode/kabuki_decode and the four CPS-1 keys are theirs.
 * The table of keys by catalog index and the separate output buffers are ZZCPS-1 code.
 *
 *                                 swap_key1   swap_key2   addr_key  xor_key
 *   1 Warriors of Fate            0x01234567  0x54163072  0x5151    0x51
 *   2 Cadillacs and Dinosaurs     0x76543210  0x24601357  0x4343    0x43
 *   3 The Punisher                0x67452103  0x75316024  0x2222    0x22
 *   4 Slam Masters / Muscle Bomber 0x54321076 0x65432107  0x3131    0x19
 *
 * ASCII only.
 */
#include "zzc.h"

static int bitswap1(int src, int key, int select)
{
    if (select & (1 << ((key >> 0) & 7)))
        src = (src & 0xfc) | ((src & 0x01) << 1) | ((src & 0x02) >> 1);
    if (select & (1 << ((key >> 4) & 7)))
        src = (src & 0xf3) | ((src & 0x04) << 1) | ((src & 0x08) >> 1);
    if (select & (1 << ((key >> 8) & 7)))
        src = (src & 0xcf) | ((src & 0x10) << 1) | ((src & 0x20) >> 1);
    if (select & (1 << ((key >> 12) & 7)))
        src = (src & 0x3f) | ((src & 0x40) << 1) | ((src & 0x80) >> 1);
    return src;
}

static int bitswap2(int src, int key, int select)
{
    if (select & (1 << ((key >> 12) & 7)))
        src = (src & 0xfc) | ((src & 0x01) << 1) | ((src & 0x02) >> 1);
    if (select & (1 << ((key >> 8) & 7)))
        src = (src & 0xf3) | ((src & 0x04) << 1) | ((src & 0x08) >> 1);
    if (select & (1 << ((key >> 4) & 7)))
        src = (src & 0xcf) | ((src & 0x10) << 1) | ((src & 0x20) >> 1);
    if (select & (1 << ((key >> 0) & 7)))
        src = (src & 0x3f) | ((src & 0x40) << 1) | ((src & 0x80) >> 1);
    return src;
}

static int bytedecode(int src, zzc_u32 swap_key1, zzc_u32 swap_key2, int xor_key, int select)
{
    src = bitswap1(src, (int)(swap_key1 & 0xffffu), select & 0xff);
    src = ((src & 0x7f) << 1) | ((src & 0x80) >> 7);
    src = bitswap2(src, (int)(swap_key1 >> 16), select & 0xff);
    src ^= xor_key;
    src = ((src & 0x7f) << 1) | ((src & 0x80) >> 7);
    src = bitswap2(src, (int)(swap_key2 & 0xffffu), select >> 8);
    src = ((src & 0x7f) << 1) | ((src & 0x80) >> 7);
    src = bitswap1(src, (int)(swap_key2 >> 16), select >> 8);
    return src;
}

typedef struct { zzc_u32 swap1, swap2; int addr, xr; } zzc_kabuki_key_t;

static const zzc_kabuki_key_t g_keys[5] = {
    { 0u, 0u, 0, 0 },
    { 0x01234567u, 0x54163072u, 0x5151, 0x51 },   /* wof_decode */
    { 0x76543210u, 0x24601357u, 0x4343, 0x43 },   /* dino_decode */
    { 0x67452103u, 0x75316024u, 0x2222, 0x22 },   /* punisher_decode */
    { 0x54321076u, 0x65432107u, 0x3131, 0x19 }    /* slammast_decode */
};

/* Decode 'length' bytes of 'src' (the ROM as dumped, left untouched) into the opcode view and
   the data view. FB Alpha decodes in place (cps1_decode: data over the ROM); ZZCPS-1 keeps the
   dump intact so that a second machine init decodes the same bytes again. */
int zzc_kabuki_decode(unsigned key_index, const zzc_u8 *src, zzc_u8 *dest_op, zzc_u8 *dest_data,
                      zzc_u32 length)
{
    const zzc_kabuki_key_t *k;
    zzc_u32 a;

    if (key_index < 1u || key_index > 4u)
        return 1;
    k = &g_keys[key_index];
    for (a = 0; a < length; a++) {
        int select = (int)a + k->addr;                                /* opcodes */
        dest_op[a] = (zzc_u8)bytedecode(src[a], k->swap1, k->swap2, k->xr, select);
        select = (int)((a ^ 0x1fc0u) + (zzc_u32)k->addr + 1u);        /* data */
        dest_data[a] = (zzc_u8)bytedecode(src[a], k->swap1, k->swap2, k->xr, select);
    }
    return 0;
}

/* One byte at Z80 address 'a' (0x0000-0x7FFF) as the CPU sees it: as an opcode or as data.
   Used by the host test to build an encrypted synthetic program. */
int zzc_kabuki_byte(unsigned key_index, zzc_u32 a, int value, int as_opcode)
{
    const zzc_kabuki_key_t *k;
    int select;
    if (key_index < 1u || key_index > 4u)
        return value;
    k = &g_keys[key_index];
    select = as_opcode ? (int)a + k->addr : (int)((a ^ 0x1fc0u) + (zzc_u32)k->addr + 1u);
    return bytedecode(value & 0xff, k->swap1, k->swap2, k->xr, select);
}
