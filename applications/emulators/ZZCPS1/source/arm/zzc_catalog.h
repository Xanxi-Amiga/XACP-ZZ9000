/*
 * zzc_catalog.h - ZZCPS-1 game descriptors: the ONE source of truth for the Amiga launcher, the
 * GUI and the Core1 blob. The data itself is in zzc_catalog.c, compiled into all three.
 *
 * Pure data, never exchanged through shared memory: each side compiles its own copy, so the
 * layout of these structures is free. The two copies are checked against each other at run
 * time by ZZC_CATALOG_REV and the per-game fingerprint (zzc_game_fingerprint()).
 *
 * Every value is taken from the FB Alpha 2012 driver (src/burn/drv/capcom/d_cps1.cpp), checked
 * against MAME (src/mame/capcom/cps1.cpp, cps1_v.cpp) and FBNeo where they differ; the entry in
 * zzc_catalog.c names its sources.
 *
 * ASCII only. Valid C89, C99 and C++.
 */
#ifndef ZZC_CATALOG_H
#define ZZC_CATALOG_H

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned long  zzc_cat_u32;
typedef unsigned short zzc_cat_u16;
typedef unsigned char  zzc_cat_u8;

/* Bump when any entry changes: a launcher and a blob built from different catalogs refuse to
   work together. */
#define ZZC_CATALOG_REV          11UL  /* Catalog revision 11: 30 parent games and 112 revisions (142 sets). 

*/

/* Capacities fixed by the protocol (zzc_shared.h): ROM status bitmap of 4 words. */
#define ZZC_MAX_ROMS             128
#define ZZC_MAX_PLAYERS          4
#define ZZC_MAX_BUTTONS          6

/* --- ROM file roles (where a file goes and how it is decoded) ------------------------------
 * Derived from FB Alpha Cps1LoadRoms() / CpsLoadTiles() / CpsLoadStars() (d_cps1.cpp, cps.cpp)
 * and the MAME ROM_LOAD16_BYTE / ROM_LOAD16_WORD_SWAP / ROM_LOAD64_WORD regions. */
#define ZZC_RK_PRG_EVEN   1    /* 68000 program, bytes of the even addresses (ROM_LOAD16_BYTE, +0) */
#define ZZC_RK_PRG_ODD    2    /* 68000 program, bytes of the odd addresses  (ROM_LOAD16_BYTE, +1) */
#define ZZC_RK_PRG_WORDS  3    /* 68000 program, 16-bit words (ROM_LOAD16_WORD_SWAP): copied as is */
#define ZZC_RK_GFX_W      4    /* tiles, 16-bit interleave (CpsLoadTiles, ROM_LOAD64_WORD) */
#define ZZC_RK_GFX_B      5    /* tiles, 8-bit interleave (CpsLoadTilesByte, ROM_LOAD64_BYTE): shift 0..3 */
#define ZZC_RK_Z80        6    /* sound CPU program */
#define ZZC_RK_OKI        7    /* MSM6295 samples */
#define ZZC_RK_QSOUND     8    /* QSound samples, 8-bit signed, copied as is (FB Alpha CPS1_QSOUND_SAMPLES) */
#define ZZC_RK_PRG_WORDS_SWAP 9 /* 68000 program, 16-bit words byte-swapped (ROM_LOAD16_WORD;
                                  FB Alpha: NO_BYTESWAP load + BurnByteswap, e.g. GhoulsCallback) */
#define ZZC_RK_GFX_W_SPLIT 10   /* tiles, ROM_LOAD64_WORD + ROM_CONTINUE at +4 (Pang! 3): the first
                                  half as GFX_W at base, the second half as GFX_W at base + 4
                                  (FB Alpha CpsLoadTilesPang) */

/* --- board, sound system, input ports ------------------------------------------------------ */
#define ZZC_BOARD_CPS1          1
#define ZZC_BOARD_CPS1_QSOUND   2    /* CPS-1 with the QSound A-board (MAME machine "qsound") */
#define ZZC_BOARD_CPS_CHANGER   3    /* reserved */

#define ZZC_SND_Z80_YM2151_OKI  1    /* the classic CPS-1 sound board (mono) */
#define ZZC_SND_QSOUND          2    /* Kabuki Z80 8 MHz + QSound DSP (HLE, mixed to mono) */

#define ZZC_PORTS_CPS1_2P       1    /* 0x800000 system, 0x800001 P1, 0x800000 P2: up to 3 buttons */
#define ZZC_PORTS_CPS1_3P       2    /* + P3 at 0x800177 (FBA CpsInp177, MAME in2_addr 0x36) */
#define ZZC_PORTS_CPS1_4P       3    /* + P3/P4 at 0x800177 / 0x800179 (FBA CpsInp177/179) */
#define ZZC_PORTS_CPS1_6B       4    /* SF2 kicks at 0x800177 (FBA Sf2InputList CpsInp177: P1 0-2, P2 4-6) */
#define ZZC_PORTS_CPS1_6B_1FD   5    /* SF2 kicks at 0x8001FD, CPS-B-18 boards (FBNeo Sf2ueInputList CpsInp1fd) */
#define ZZC_PORTS_CPS1_4B       6    /* quiz games, button 4 on bit 7 of the player ports (FBA QadInputList) */
#define ZZC_PORTS_CHANGER       7    /* CPS Changer pad, no coin (MAME INPUT_PORTS sfzch, FBA SfzchInputList) */
#define ZZC_PORTS_QSOUND        8    /* P1/P2 as CPS1_2P (button 3 on bit 6), P3/P4 at 0xF1C001 / 0xF1C003
                                        (FBA CpsInpc001/c003, MAME IN2/IN3); Slam Masters: button 3 of P3/P4
                                        on bit 7 of the P1/P2 ports (FBA SlammastInputList) */

/* quirks */
#define ZZC_Q_STARS             0x0001UL  /* star field: 2 x 0x1000 bytes appended to the gfx */
#define ZZC_Q_DIAL              0x0002UL  /* rotary input (Forgotten Worlds) - reserved */
#define ZZC_Q_EEPROM            0x0004UL  /* 93C46 settings EEPROM: 128 x 8 at 0xF1C007 (QSound boards),
                                             A6: 64 x 16 at 0x80017B (Pang! 3, FB Alpha PangEEP) */
#define ZZC_Q_PRG_ENCRYPTED     0x0008UL  /* 68000 program above 0x80000 decrypted at ROM_COMMIT (MAME init_pang3) */
#define ZZC_Q_KABUKI            0x0010UL  /* Kabuki Z80, key index in bits 8-11 (ZZC_Q_KABUKI_KEY) */
#define ZZC_Q_4WAY              0x0020UL  /* 4-way joystick (MAME PORT_4WAY, FB Alpha "Ghouls") */
#define ZZC_Q_NO_BGHI           0x0040UL  /* FB Alpha Cps1DisableBgHi = 1 (MercsInit) */
/* Kabuki key (arm/zzc_kabuki.c): 1 Warriors of Fate, 2 Cadillacs & Dinosaurs, 3 Punisher,
   4 Slam Masters / Muscle Bomber (FB Alpha wof_decode ... slammast_decode) */
#define ZZC_Q_KABUKI_KEY(n)     ((zzc_cat_u32)(n) << 8)
#define ZZC_Q_KABUKI_KEY_OF(q)  (((q) >> 8) & 0x0FUL)
#define ZZC_Q_KABUKI_KEY_MASK   0x0F00UL

/* display orientation of the original monitor, as MAME ROT0 / ROT90 / ROT270 */
#define ZZC_ROT_0               0
#define ZZC_ROT_90              90
#define ZZC_ROT_270             270

typedef struct zzc_rom_s {
    const char  *name;      /* MAME file name: a hint only, files are recognised by size + CRC32 */
    zzc_cat_u32  size;
    zzc_cat_u32  crc;
    zzc_cat_u8   kind;      /* ZZC_RK_* */
    zzc_cat_u8   shift;     /* GFX: bit-plane shift (0 or 2), CpsLoadOne nShift */
    zzc_cat_u8   star;      /* GFX: 1 or 2 = also feeds star field 0 / 1 (CpsLoadStars) */
    zzc_cat_u8   pad;
    zzc_cat_u32  base;      /* destination offset inside its region (after decoding) */
} zzc_rom_t;

typedef struct zzc_dip_choice_s {
    zzc_cat_u8   value;     /* RAW port bits (active low), as MAME PORT_DIPSETTING */
    const char  *label;
} zzc_dip_choice_t;

typedef struct zzc_dip_s {
    const char  *name;
    zzc_cat_u8   bank;      /* 0 = DSW A, 1 = DSW B, 2 = DSW C */
    zzc_cat_u8   mask;
    zzc_cat_u8   nchoices;
    const zzc_dip_choice_t *choices;
} zzc_dip_t;

typedef struct zzc_game_s {
    /* identity */
    zzc_cat_u32  id;        /* stable numeric identifier, never reused */
    const char  *set;       /* MAME / FB Alpha set name */
    const char  *parent;    /* parent set, or 0 */
    const char  *title;
    const char  *year;
    const char  *maker;
    const char  *region;
    /* board */
    zzc_cat_u8   board;     /* ZZC_BOARD_* */
    zzc_cat_u8   sound;     /* ZZC_SND_* */
    zzc_cat_u8   ports;     /* ZZC_PORTS_* */
    zzc_cat_u8   eeprom;    /* 0, or the EEPROM size in 16-bit words (A5/A6: 64 = one 93C46) */
    int          cps_b_id;  /* CPS_B_xx of arm/cps1/cps.h */
    int          mapper;    /* mapper_xxx of arm/cps1/cps.h */
    zzc_cat_u32  quirks;    /* ZZC_Q_* */
    /* clocks: physical crystal, and the cycle budget the emulation really gives per frame */
    zzc_cat_u32  m68k_hz;
    zzc_cat_u32  m68k_cycles_frame;
    zzc_cat_u32  z80_hz;
    zzc_cat_u32  ym_hz;
    zzc_cat_u32  oki_hz;
    zzc_cat_u8   oki_pin7;  /* reset value of the MSM6295 pin 7 */
    /* video timing */
    zzc_cat_u32  pixel_hz;
    zzc_cat_u16  htotal, vtotal, vis_w, vis_h;
    zzc_cat_u16  rotation;  /* ZZC_ROT_* */
    /* controls */
    zzc_cat_u8   players;
    zzc_cat_u8   buttons;        /* buttons the game uses */
    zzc_cat_u8   buttons_wired;  /* buttons the board reads */
    const char  *button_label[ZZC_MAX_BUTTONS];
    /* decoded region sizes (bytes) */
    zzc_cat_u32  prg_size, gfx_size, z80_size, oki_size, qs_size;
    /* DIP switches */
    zzc_cat_u8   dip_default[3];   /* RAW port values (active low) */
    int          dip_difficulty;   /* index in dips[] of the difficulty switch, or -1 */
    zzc_cat_u8   ndips;
    const zzc_dip_t *dips;
    /* ROM files */
    zzc_cat_u8   nroms;
    const zzc_rom_t *roms;
} zzc_game_t;

extern const zzc_game_t  zzc_catalog[];
extern const int         zzc_catalog_count;

const zzc_game_t *zzc_game_by_id(zzc_cat_u32 id);
const zzc_game_t *zzc_game_by_set(const char *set);
/* CRC32 over every field that the blob uses (ROM table, clocks, board, DIPs): the launcher and
   the blob compute it from their own copy and must agree. */
zzc_cat_u32 zzc_game_fingerprint(const zzc_game_t *g);
zzc_cat_u32 zzc_game_rom_bytes(const zzc_game_t *g);

#ifdef __cplusplus
}
#endif
#endif /* ZZC_CATALOG_H */
