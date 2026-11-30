/*
 * zzc_catalog.c - CPS-1 game catalog, shared by the ARM blob and Amiga programs.
 * Derived from MAME CPS-1 ROM definitions and FB Alpha 2012 driver data; see licenses/README.md.
 * Individual entries identify their references.
 



*/
#include "zzc_catalog.h"

/* arm/cps1/cps.h values, repeated here so that the Amiga programs need no engine header.
   The blob checks them against cps.h at compile time (zzc_cps_load.cpp). */
#define CAT_CPS_B_01        0
#define CAT_CPS_B_02        1
#define CAT_CPS_B_03        2
#define CAT_CPS_B_04        3
#define CAT_CPS_B_05        4
#define CAT_CPS_B_11        5
#define CAT_CPS_B_12        6
#define CAT_CPS_B_13        7
#define CAT_CPS_B_14        8
#define CAT_CPS_B_15        9
#define CAT_CPS_B_16        10
#define CAT_CPS_B_17        11
#define CAT_CPS_B_18        12
#define CAT_CPS_B_21_DEF    13
#define CAT_CPS_B_21_BT1    14
#define CAT_CPS_B_21_BT2    15
#define CAT_CPS_B_21_BT3    16
#define CAT_CPS_B_21_BT4    17
#define CAT_CPS_B_21_BT5    18
#define CAT_CPS_B_21_BT6    19
#define CAT_CPS_B_21_BT7    20
#define CAT_CPS_B_21_QS1    21   /* A5 */
#define CAT_CPS_B_21_QS2    22
#define CAT_CPS_B_21_QS3    23
#define CAT_CPS_B_21_QS4    24
#define CAT_CPS_B_21_QS5    25
#define CAT_mapper_DM620    2
#define CAT_mapper_ST24M1   3
#define CAT_mapper_DM22A    4
#define CAT_mapper_ST22B    6
#define CAT_mapper_TK22B    7
#define CAT_mapper_WL24B    8
#define CAT_mapper_S224B    9
#define CAT_mapper_YI24B    10
#define CAT_mapper_AR24B    11
#define CAT_mapper_AR22B    12
#define CAT_mapper_O224B    13
#define CAT_mapper_MS24B    14
#define CAT_mapper_CK24B    15
#define CAT_mapper_NM24B    16
#define CAT_mapper_CA24B    17
#define CAT_mapper_CA22B    18
#define CAT_mapper_RT24B    20
#define CAT_mapper_RT22B    21
#define CAT_mapper_KD29B    22
#define CAT_mapper_CC63B    23
#define CAT_mapper_KR63B    24
#define CAT_mapper_STF29    19
#define CAT_mapper_S9263B   25
#define CAT_mapper_VA63B    26
#define CAT_mapper_VA22B    27
#define CAT_mapper_Q522B    28
#define CAT_mapper_QD22B    33
#define CAT_mapper_TN2292   35
#define CAT_mapper_RCM63B   36
#define CAT_mapper_PKB10B   37
#define CAT_mapper_TK263B   29   /* A5 */
#define CAT_mapper_CD63B    30
#define CAT_mapper_PS63B    31
#define CAT_mapper_MB63B    32

/* ===========================================================================================
 * Strider (USA, B-Board 89624B-2) - MAME / FB Alpha set "strider" (parent).
 *   FB Alpha 2012 d_cps1.cpp : StriderRomDesc, StriderInit (DrvInit + CpsLoadStars(5)),
 *                              ConfigTable {"strider", CPS_B_01, mapper_ST24M1, stars 1}
 *   MAME cps1.cpp            : ROM_START( strider ), cps1_10MHz, INPUT_PORTS_START( strider )
 *   MAME cps1.h              : CPS_PIXEL_CLOCK 8 MHz, HTOTAL 512, VTOTAL 262
 *   FB Alpha and MAME agree on every value below; the DIP choices are MAME's (raw, active low).
 * =========================================================================================== */
static const zzc_rom_t strider_roms[] = {
    /* 68000: two ROM_LOAD16_BYTE pairs, then one ROM_LOAD16_WORD_SWAP */
    { "30.11f",    0x020000UL, 0xda997474UL, ZZC_RK_PRG_EVEN,  0, 0, 0, 0x000000UL },
    { "35.11h",    0x020000UL, 0x5463aaa3UL, ZZC_RK_PRG_ODD,   0, 0, 0, 0x000000UL },
    { "31.12f",    0x020000UL, 0xd20786dbUL, ZZC_RK_PRG_EVEN,  0, 0, 0, 0x040000UL },
    { "36.12h",    0x020000UL, 0x21aa2863UL, ZZC_RK_PRG_ODD,   0, 0, 0, 0x040000UL },
    { "st-14.8h",  0x080000UL, 0x9b3cfc08UL, ZZC_RK_PRG_WORDS, 0, 0, 0, 0x080000UL },
    /* tiles: CpsLoadTiles(CpsGfx + 0x000000, 5) and CpsLoadTiles(CpsGfx + 0x200000, 9) */
    { "st-2.8a",   0x080000UL, 0x4eee9aeaUL, ZZC_RK_GFX_W, 0, 1, 0, 0x000000UL },
    { "st-11.10a", 0x080000UL, 0x2d7f21e4UL, ZZC_RK_GFX_W, 2, 0, 0, 0x000000UL },
    { "st-5.4a",   0x080000UL, 0x7705aa46UL, ZZC_RK_GFX_W, 0, 2, 0, 0x000004UL },
    { "st-9.6a",   0x080000UL, 0x5b18b722UL, ZZC_RK_GFX_W, 2, 0, 0, 0x000004UL },
    { "st-1.7a",   0x080000UL, 0x005f000bUL, ZZC_RK_GFX_W, 0, 0, 0, 0x200000UL },
    { "st-10.9a",  0x080000UL, 0xb9441519UL, ZZC_RK_GFX_W, 2, 0, 0, 0x200000UL },
    { "st-4.3a",   0x080000UL, 0xb7d04e8bUL, ZZC_RK_GFX_W, 0, 0, 0, 0x200004UL },
    { "st-8.5a",   0x080000UL, 0x6b4713b4UL, ZZC_RK_GFX_W, 2, 0, 0, 0x200004UL },
    /* Z80 */
    { "09.12b",    0x010000UL, 0x2ed403bcUL, ZZC_RK_Z80, 0, 0, 0, 0x000000UL },
    /* MSM6295 */
    { "18.11c",    0x020000UL, 0x4386bc80UL, ZZC_RK_OKI, 0, 0, 0, 0x000000UL },
    { "19.12c",    0x020000UL, 0x444536d7UL, ZZC_RK_OKI, 0, 0, 0, 0x020000UL }
};

static const zzc_dip_choice_t cps1_coin_a[] = {
    { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" },
    { 0x07, "1 coin 1 credit" },  { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" },
    { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" }
};
static const zzc_dip_choice_t cps1_coin_b[] = {
    { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" },
    { 0x38, "1 coin 1 credit" },  { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" },
    { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" }
};
static const zzc_dip_choice_t cps1_difficulty_2[] = {      /* MAME CPS1_DIFFICULTY_2 */
    { 0x04, "1 (easiest)" }, { 0x05, "2" }, { 0x06, "3" }, { 0x07, "4 (normal)" },
    { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (hardest)" }
};
static const zzc_dip_choice_t strider_cabinet[] = {
    { 0xc0, "Upright 1 player" }, { 0x80, "Upright 2 players" }, { 0x00, "Cocktail" }
};
static const zzc_dip_choice_t strider_bonus[] = {
    { 0x30, "20K, 40K then every 60K" }, { 0x20, "30K, 50K then every 70K" },
    { 0x10, "20K & 60K only" },          { 0x00, "30K & 60K only" }
};
static const zzc_dip_choice_t strider_lifeloss[] = {
    { 0xc0, "-3" }, { 0x00, "-1" }, { 0x80, "Default" }
};
static const zzc_dip_choice_t strider_lives[] = {
    { 0x00, "2" }, { 0x03, "3" }, { 0x02, "4" }, { 0x01, "5" }
};
static const zzc_dip_choice_t off_on_08[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t off_on_04[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t off_on_10[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t on_off_20[] = { { 0x00, "Off" }, { 0x20, "On" } };
static const zzc_dip_choice_t no_yes_40[] = { { 0x00, "No" },  { 0x40, "Yes" } };
static const zzc_dip_choice_t game_test_80[] = { { 0x80, "Game" }, { 0x00, "Test" } };

static const zzc_dip_t strider_dips[] = {
    { "Coin A",                       0, 0x07, 8, cps1_coin_a },
    { "Coin B",                       0, 0x38, 8, cps1_coin_b },
    { "Cabinet",                      0, 0xc0, 3, strider_cabinet },
    { "Difficulty",                   1, 0x07, 8, cps1_difficulty_2 },
    { "Unused",                       1, 0x08, 2, off_on_08 },
    { "Bonus Life",                   1, 0x30, 4, strider_bonus },
    { "Internal Diff. on Life Loss",  1, 0xc0, 3, strider_lifeloss },
    { "Lives",                        2, 0x03, 4, strider_lives },
    { "Freeze",                       2, 0x04, 2, off_on_04 },
    { "Free Play",                    2, 0x08, 2, off_on_08 },
    { "Flip Screen",                  2, 0x10, 2, off_on_10 },
    { "Demo Sounds",                  2, 0x20, 2, on_off_20 },
    { "Allow Continue",               2, 0x40, 2, no_yes_40 },
    { "Game Mode",                    2, 0x80, 2, game_test_80 }
};


/* ===========================================================================================
 * Ghouls'n Ghosts (World) - MAME / FB Alpha set "ghouls" (parent).
 *   FB Alpha 2012 d_cps1.cpp : GhoulsRomDesc, GhoulsInit (Ghouls = 1: 4-way stick;
 *                              GhoulsCallback: BurnByteswap of the program at 0x80000),
 *                              Cps1LoadRoms (4 x 512 KiB -> CpsLoadTiles at 0, then 2 groups of
 *                              8 x 64 KiB -> CpsLoadTilesByte at 0x200000 and 0x280000),
 *                              ConfigTable {"ghouls", CPS_B_01, mapper_DM620, stars 0}
 *   MAME cps1.cpp            : ROM_START( ghouls ) (ROM_LOAD16_WORD for dm-17.7j, ROM_LOAD64_WORD
 *                              then ROM_LOAD64_BYTE, no MSM6295 samples: region ERASEFF),
 *                              cps1_10MHz, INPUT_PORTS_START( ghouls ) = cps1_2b_4way + DIPs
 *   FB Alpha and MAME agree on every value below; the DIP choices are MAME's (raw, active low).
 * =========================================================================================== */
static const zzc_rom_t ghouls_roms[] = {
    /* 68000: two ROM_LOAD16_BYTE pairs, then one ROM_LOAD16_WORD (byte-swapped words) */
    { "dme_29.10h", 0x020000UL, 0x166a58a2UL, ZZC_RK_PRG_EVEN,       0, 0, 0, 0x000000UL },
    { "dme_30.10j", 0x020000UL, 0x7ac8407aUL, ZZC_RK_PRG_ODD,        0, 0, 0, 0x000000UL },
    { "dme_27.9h",  0x020000UL, 0xf734b2beUL, ZZC_RK_PRG_EVEN,       0, 0, 0, 0x040000UL },
    { "dme_28.9j",  0x020000UL, 0x03d3e714UL, ZZC_RK_PRG_ODD,        0, 0, 0, 0x040000UL },
    { "dm-17.7j",   0x080000UL, 0x3ea1b0f2UL, ZZC_RK_PRG_WORDS_SWAP, 0, 0, 0, 0x080000UL },
    /* tiles, 16-bit: CpsLoadTiles(CpsGfx + 0, 5) = ROM_LOAD64_WORD at 0, 2, 4, 6 */
    { "dm-05.3a",   0x080000UL, 0x0ba9c0b0UL, ZZC_RK_GFX_W, 0, 0, 0, 0x000000UL },
    { "dm-07.3f",   0x080000UL, 0x5d760ab9UL, ZZC_RK_GFX_W, 2, 0, 0, 0x000000UL },
    { "dm-06.3c",   0x080000UL, 0x4ba90b59UL, ZZC_RK_GFX_W, 0, 0, 0, 0x000004UL },
    { "dm-08.3g",   0x080000UL, 0x4bdee9deUL, ZZC_RK_GFX_W, 2, 0, 0, 0x000004UL },
    /* tiles, 8-bit: CpsLoadTilesByte(CpsGfx + 0x200000, 9) = ROM_LOAD64_BYTE at 0x200000 + 0..7 */
    { "09.4a",      0x010000UL, 0xae24bb19UL, ZZC_RK_GFX_B, 0, 0, 0, 0x200000UL },
    { "18.7a",      0x010000UL, 0xd34e271aUL, ZZC_RK_GFX_B, 1, 0, 0, 0x200000UL },
    { "13.4e",      0x010000UL, 0x3f70dd37UL, ZZC_RK_GFX_B, 2, 0, 0, 0x200000UL },
    { "22.7e",      0x010000UL, 0x7e69e2e6UL, ZZC_RK_GFX_B, 3, 0, 0, 0x200000UL },
    { "11.4c",      0x010000UL, 0x37c9b6c6UL, ZZC_RK_GFX_B, 0, 0, 0, 0x200004UL },
    { "20.7c",      0x010000UL, 0x2f1345b4UL, ZZC_RK_GFX_B, 1, 0, 0, 0x200004UL },
    { "15.4g",      0x010000UL, 0x3c2a212aUL, ZZC_RK_GFX_B, 2, 0, 0, 0x200004UL },
    { "24.7g",      0x010000UL, 0x889aac05UL, ZZC_RK_GFX_B, 3, 0, 0, 0x200004UL },
    /* CpsLoadTilesByte(CpsGfx + 0x280000, 17) = ROM_LOAD64_BYTE at 0x280000 + 0..7 */
    { "10.4b",      0x010000UL, 0xbcc0f28cUL, ZZC_RK_GFX_B, 0, 0, 0, 0x280000UL },
    { "19.7b",      0x010000UL, 0x2a40166aUL, ZZC_RK_GFX_B, 1, 0, 0, 0x280000UL },
    { "14.4f",      0x010000UL, 0x20f85c03UL, ZZC_RK_GFX_B, 2, 0, 0, 0x280000UL },
    { "23.7f",      0x010000UL, 0x8426144bUL, ZZC_RK_GFX_B, 3, 0, 0, 0x280000UL },
    { "12.4d",      0x010000UL, 0xda088d61UL, ZZC_RK_GFX_B, 0, 0, 0, 0x280004UL },
    { "21.7d",      0x010000UL, 0x17e11df0UL, ZZC_RK_GFX_B, 1, 0, 0, 0x280004UL },
    { "16.4h",      0x010000UL, 0xf187ba1cUL, ZZC_RK_GFX_B, 2, 0, 0, 0x280004UL },
    { "25.7h",      0x010000UL, 0x29f79c78UL, ZZC_RK_GFX_B, 3, 0, 0, 0x280004UL },
    /* Z80 (no MSM6295 sample ROM on this board) */
    { "26.10a",     0x010000UL, 0x3692f6e5UL, ZZC_RK_Z80,   0, 0, 0, 0x000000UL }
};

static const zzc_dip_choice_t ghouls_bonus[] = {
    { 0x20, "10K, 30K and every 30K" }, { 0x10, "20K, 50K and every 70K" },
    { 0x30, "30K, 60K and every 70K" }, { 0x00, "40K, 70K and every 80K" }
};
static const zzc_dip_choice_t ghouls_lives[] = {
    { 0x03, "3" }, { 0x02, "4" }, { 0x01, "5" }, { 0x00, "6" }
};
static const zzc_dip_choice_t on_off_20b[] = { { 0x20, "On" }, { 0x00, "Off" } };

static const zzc_dip_t ghouls_dips[] = {
    { "Coin A",          0, 0x07, 8, cps1_coin_a },
    { "Coin B",          0, 0x38, 8, cps1_coin_b },
    { "Cabinet",         0, 0xc0, 3, strider_cabinet },     /* same three settings */
    { "Difficulty",      1, 0x07, 8, cps1_difficulty_2 },   /* manual: "B" (2), as MAME */
    { "Bonus Life",      1, 0x30, 4, ghouls_bonus },
    { "Lives",           2, 0x03, 4, ghouls_lives },
    { "Flip Screen",     2, 0x10, 2, off_on_10 },
    { "Demo Sounds",     2, 0x20, 2, on_off_20b },
    { "Allow Continue",  2, 0x40, 2, no_yes_40 },
    { "Game Mode",       2, 0x80, 2, game_test_80 }
};

/* ===========================================================================================
 * Final Fight (World, set 1) - MAME / FB Alpha set "ffight" (parent).
 *   MAME cps1.cpp   : ROM_START( ffight ), cps1_10MHz, INPUT_PORTS_START( ffight ), ROT0
 *   MAME cps1_v.cpp : {"ffight", CPS_B_04, mapper_S224B}
 *   FB Alpha 2012   : driver "ffight" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_04/mapper_S224B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t ffight_roms[] = {
    { "ff_36.11f",   0x020000UL, 0xf9a5ce83UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "ff_42.11h",   0x020000UL, 0x65f11215UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "ff_37.12f",   0x020000UL, 0xe1033784UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "ffe_43.12h",  0x020000UL, 0x995e968aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ff-32m.8h",   0x080000UL, 0xc747696eUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ff-5m.7a",    0x080000UL, 0x9c284108UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ff-7m.9a",    0x080000UL, 0xa7584dfbUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ff-1m.3a",    0x080000UL, 0x0b605e44UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ff-3m.5a",    0x080000UL, 0x52291cd2UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ff_09.12b",   0x010000UL, 0xb8367eb5UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ff_18.11c",   0x020000UL, 0x375c66e7UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ff_19.12c",   0x020000UL, 0x1ef137f9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t ffight_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffight_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffight_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffight_dip3[] = { { 0x07, "Easiest" }, { 0x06, "Easier" }, { 0x05, "Easy" }, { 0x04, "Normal" }, { 0x03, "Medium" }, { 0x02, "Hard" }, { 0x01, "Harder" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffight_dip4[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffight_dip5[] = { { 0x60, "100k" }, { 0x40, "200k" }, { 0x20, "100k and every 200k" }, { 0x00, "None" } };
static const zzc_dip_choice_t ffight_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t ffight_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffight_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffight_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffight_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffight_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t ffight_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t ffight_dips[] = {
    { "Coin A",                        0, 0x07, 8, ffight_dip0 },
    { "Coin B",                        0, 0x38, 8, ffight_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, ffight_dip2 },
    { "Difficulty Level 1",            1, 0x07, 8, ffight_dip3 },
    { "Difficulty Level 2",            1, 0x18, 4, ffight_dip4 },
    { "Bonus Life",                    1, 0x60, 4, ffight_dip5 },
    { "Lives",                         2, 0x03, 4, ffight_dip6 },
    { "Free Play",                     2, 0x04, 2, ffight_dip7 },
    { "Freeze",                        2, 0x08, 2, ffight_dip8 },
    { "Flip Screen",                   2, 0x10, 2, ffight_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, ffight_dip10 },
    { "Allow Continue",                2, 0x40, 2, ffight_dip11 },
    { "Game Mode",                     2, 0x80, 2, ffight_dip12 }
};

/* ===========================================================================================
 * Willow (World) - MAME / FB Alpha set "willow" (parent).
 *   MAME cps1.cpp   : ROM_START( willow ), cps1_10MHz, INPUT_PORTS_START( willow ), ROT0
 *   MAME cps1_v.cpp : {"willow", CPS_B_03, mapper_WL24B}
 *   FB Alpha 2012   : driver "willow" is the USA revision (wlu_30.11f, 35.11h): only the two
 *                     68000 ROMs differ, init DrvInit, ConfigTable CPS_B_03/mapper_WL24B, inputs
 *                     WillowInputList. The MAME World set is the one listed here.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t willow_roms[] = {
    { "wle_30.11f",  0x020000UL, 0x15372aa2UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "wle_35.11h",  0x020000UL, 0x2e64623bUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "wlu_31.12f",  0x020000UL, 0x0eb48a83UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "wlu_36.12h",  0x020000UL, 0x36100209UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "wlm-32.8h",   0x080000UL, 0xdfd9f643UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "wlm-7.7a",    0x080000UL, 0xafa74b73UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "wlm-5.9a",    0x080000UL, 0x12a0dc0bUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "wlm-3.3a",    0x080000UL, 0xc6f2abceUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "wlm-1.5a",    0x080000UL, 0x4aa4c6d3UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "wl_24.7d",    0x020000UL, 0x6f0adee5UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200000UL },
    { "wl_14.7c",    0x020000UL, 0x9cf3027dUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200000UL },
    { "wl_26.9d",    0x020000UL, 0xf09c8ecfUL, ZZC_RK_GFX_B,         2, 0, 0, 0x200000UL },
    { "wl_16.9c",    0x020000UL, 0xe35407aaUL, ZZC_RK_GFX_B,         3, 0, 0, 0x200000UL },
    { "wl_20.3d",    0x020000UL, 0x84992350UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200004UL },
    { "wl_10.3c",    0x020000UL, 0xb87b5a36UL, ZZC_RK_GFX_B,         1, 0, 0, 0x200004UL },
    { "wl_22.5d",    0x020000UL, 0xfd3f89f0UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200004UL },
    { "wl_12.5c",    0x020000UL, 0x7da49d69UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200004UL },
    { "wl_09.12b",   0x010000UL, 0xf6b3d060UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "wl_18.11c",   0x020000UL, 0xbde23d4dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "wl_19.12c",   0x020000UL, 0x683898f5UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t willow_dip0[] = { { 0x01, "4 coins 1 credit" }, { 0x02, "3 coins 1 credit" }, { 0x03, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" } };
static const zzc_dip_choice_t willow_dip1[] = { { 0x08, "4 coins 1 credit" }, { 0x10, "3 coins 1 credit" }, { 0x18, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" } };
static const zzc_dip_choice_t willow_dip2[] = { { 0xc0, "Upright 1 Player" }, { 0x80, "Upright 2 Players" }, { 0x00, "Cocktail" } };
static const zzc_dip_choice_t willow_dip3[] = { { 0x04, "1 (Easiest)" }, { 0x05, "2" }, { 0x06, "3" }, { 0x07, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t willow_dip4[] = { { 0x10, "Slow" }, { 0x18, "Normal" }, { 0x08, "Fast" }, { 0x00, "Very Fast" } };
static const zzc_dip_choice_t willow_dip5[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t willow_dip6[] = { { 0x02, "1" }, { 0x03, "2" }, { 0x01, "3" }, { 0x00, "4" } };
static const zzc_dip_choice_t willow_dip7[] = { { 0x00, "2" }, { 0x0c, "3" }, { 0x08, "4" }, { 0x04, "5" } };
static const zzc_dip_choice_t willow_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t willow_dip9[] = { { 0x00, "Off" }, { 0x20, "On" } };
static const zzc_dip_choice_t willow_dip10[] = { { 0x00, "No" }, { 0x40, "Yes" } };
static const zzc_dip_choice_t willow_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t willow_dips[] = {
    { "Coin A",                        0, 0x07, 8, willow_dip0 },
    { "Coin B",                        0, 0x38, 8, willow_dip1 },
    { "Cabinet",                       0, 0xc0, 3, willow_dip2 },
    { "Difficulty",                    1, 0x07, 8, willow_dip3 },
    { "Nando Speed",                   1, 0x18, 4, willow_dip4 },
    { "Stage Magic Continue",          1, 0x80, 2, willow_dip5 },
    { "Lives",                         2, 0x03, 4, willow_dip6 },
    { "Vitality",                      2, 0x0c, 4, willow_dip7 },
    { "Flip Screen",                   2, 0x10, 2, willow_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, willow_dip9 },
    { "Allow Continue",                2, 0x40, 2, willow_dip10 },
    { "Game Mode",                     2, 0x80, 2, willow_dip11 }
};

/* ===========================================================================================
 * U.N. Squadron (USA) - MAME / FB Alpha set "unsquad" (parent).
 *   MAME cps1.cpp   : ROM_START( unsquad ), cps1_10MHz, INPUT_PORTS_START( unsquad ), ROT0
 *   MAME cps1_v.cpp : {"unsquad", CPS_B_11, mapper_AR24B}
 *   FB Alpha 2012   : driver "unsquad" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_11/mapper_AR24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t unsquad_roms[] = {
    { "aru_30.11f",  0x020000UL, 0x24d8f88dUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "aru_35.11h",  0x020000UL, 0x8b954b59UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "aru_31.12f",  0x020000UL, 0x33e9694bUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "aru_36.12h",  0x020000UL, 0x7cc8fb9eUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ar-32m.8h",   0x080000UL, 0xae1d7fb0UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ar-5m.7a",    0x080000UL, 0xbf4575d8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ar-7m.9a",    0x080000UL, 0xa02945f4UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ar-1m.3a",    0x080000UL, 0x5965ca8dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ar-3m.5a",    0x080000UL, 0xac6db17dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ar_09.12b",   0x010000UL, 0xf3dd1367UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "aru_18.11c",  0x020000UL, 0x584b43a9UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL }
};
static const zzc_dip_choice_t unsquad_dip0[] = { { 0x01, "4 coins 1 credit" }, { 0x02, "3 coins 1 credit" }, { 0x03, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" } };
static const zzc_dip_choice_t unsquad_dip1[] = { { 0x08, "4 coins 1 credit" }, { 0x10, "3 coins 1 credit" }, { 0x18, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" } };
static const zzc_dip_choice_t unsquad_dip2[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t unsquad_dip3[] = { { 0x10, "Small" }, { 0x18, "Normal" }, { 0x08, "Big" }, { 0x00, "Biggest" } };
static const zzc_dip_choice_t unsquad_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t unsquad_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t unsquad_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t unsquad_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t unsquad_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t unsquad_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t unsquad_dips[] = {
    { "Coin A",                        0, 0x07, 8, unsquad_dip0 },
    { "Coin B",                        0, 0x38, 8, unsquad_dip1 },
    { "Difficulty",                    1, 0x07, 8, unsquad_dip2 },
    { "Damage",                        1, 0x18, 4, unsquad_dip3 },
    { "Free Play",                     2, 0x04, 2, unsquad_dip4 },
    { "Freeze",                        2, 0x08, 2, unsquad_dip5 },
    { "Flip Screen",                   2, 0x10, 2, unsquad_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, unsquad_dip7 },
    { "Allow Continue",                2, 0x40, 2, unsquad_dip8 },
    { "Game Mode",                     2, 0x80, 2, unsquad_dip9 }
};

/* ===========================================================================================
 * Magic Sword: Heroic Fantasy (World 900725) - MAME / FB Alpha set "msword" (parent).
 *   MAME cps1.cpp   : ROM_START( msword ), cps1_10MHz, INPUT_PORTS_START( msword ), ROT0
 *   MAME cps1_v.cpp : {"msword", CPS_B_13, mapper_MS24B}
 *   FB Alpha 2012   : driver "msword" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_13/mapper_MS24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t msword_roms[] = {
    { "mse_30.11f",  0x020000UL, 0x03fc8dbcUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "mse_35.11h",  0x020000UL, 0xd5bf66cdUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "mse_31.12f",  0x020000UL, 0x30332bcfUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "mse_36.12h",  0x020000UL, 0x8f7d6ce9UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ms-32m.8h",   0x080000UL, 0x2475ddfcUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ms-5m.7a",    0x080000UL, 0xc00fe7e2UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ms-7m.9a",    0x080000UL, 0x4ccacac5UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ms-1m.3a",    0x080000UL, 0x0d2bbe00UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ms-3m.5a",    0x080000UL, 0x3a1a5bf4UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ms_09.12b",   0x010000UL, 0x57b29519UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ms_18.11c",   0x020000UL, 0xfb64e90dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ms_19.12c",   0x020000UL, 0x74f892b9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t msword_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t msword_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t msword_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t msword_dip3[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t msword_dip4[] = { { 0x20, "1 (Easiest)" }, { 0x28, "2" }, { 0x30, "3" }, { 0x38, "4 (Normal)" }, { 0x18, "5" }, { 0x10, "6" }, { 0x08, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t msword_dip5[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t msword_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3 (2 when continue)" }, { 0x01, "4 (3 when continue)" } };
static const zzc_dip_choice_t msword_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t msword_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t msword_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t msword_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t msword_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t msword_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t msword_dips[] = {
    { "Coin A",                        0, 0x07, 8, msword_dip0 },
    { "Coin B",                        0, 0x38, 8, msword_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, msword_dip2 },
    { "Player's vitality consumption", 1, 0x07, 8, msword_dip3 },
    { "Enemy's vitality and attacking power", 1, 0x38, 8, msword_dip4 },
    { "Stage Select",                  1, 0x40, 2, msword_dip5 },
    { "Vitality Packs",                2, 0x03, 4, msword_dip6 },
    { "Free Play",                     2, 0x04, 2, msword_dip7 },
    { "Freeze",                        2, 0x08, 2, msword_dip8 },
    { "Flip Screen",                   2, 0x10, 2, msword_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, msword_dip10 },
    { "Allow Continue",                2, 0x40, 2, msword_dip11 },
    { "Game Mode",                     2, 0x80, 2, msword_dip12 }
};

/* ===========================================================================================
 * Nemo (World 901130) - MAME / FB Alpha set "nemo" (parent).
 *   MAME cps1.cpp   : ROM_START( nemo ), cps1_10MHz, INPUT_PORTS_START( nemo ), ROT0
 *   MAME cps1_v.cpp : {"nemo", CPS_B_15, mapper_NM24B}
 *   FB Alpha 2012   : driver "nemo" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_15/mapper_NM24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t nemo_roms[] = {
    { "nme_30a.11f", 0x020000UL, 0xd2c03e56UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "nme_35a.11h", 0x020000UL, 0x5fd31661UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "nme_31a.12f", 0x020000UL, 0xb2bd4f6fUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "nme_36a.12h", 0x020000UL, 0xee9450e3UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "nm-32m.8h",   0x080000UL, 0xd6d1add3UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "nm-5m.7a",    0x080000UL, 0x487b8747UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "nm-7m.9a",    0x080000UL, 0x203dc8c6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "nm-1m.3a",    0x080000UL, 0x9e878024UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "nm-3m.5a",    0x080000UL, 0xbb01e6b6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "nme_09.12b",  0x010000UL, 0x0f4b0581UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "nme_18.11c",  0x020000UL, 0xbab333d4UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "nme_19.12c",  0x020000UL, 0x2650a0a8UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t nemo_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t nemo_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t nemo_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemo_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t nemo_dip4[] = { { 0x00, "Minimum" }, { 0x18, "Medium" }, { 0x08, "Maximum" } };
static const zzc_dip_choice_t nemo_dip5[] = { { 0x02, "1" }, { 0x03, "2" }, { 0x01, "3" }, { 0x00, "4" } };
static const zzc_dip_choice_t nemo_dip6[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemo_dip7[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemo_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemo_dip9[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemo_dip10[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t nemo_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t nemo_dips[] = {
    { "Coin A",                        0, 0x07, 8, nemo_dip0 },
    { "Coin B",                        0, 0x38, 8, nemo_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, nemo_dip2 },
    { "Difficulty",                    1, 0x07, 8, nemo_dip3 },
    { "Life Bar",                      1, 0x18, 3, nemo_dip4 },
    { "Lives",                         2, 0x03, 4, nemo_dip5 },
    { "Free Play",                     2, 0x04, 2, nemo_dip6 },
    { "Freeze",                        2, 0x08, 2, nemo_dip7 },
    { "Flip Screen",                   2, 0x10, 2, nemo_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, nemo_dip9 },
    { "Allow Continue",                2, 0x40, 2, nemo_dip10 },
    { "Game Mode",                     2, 0x80, 2, nemo_dip11 }
};

/* ===========================================================================================
 * Carrier Air Wing (World 901012) - MAME / FB Alpha set "cawing" (parent).
 *   MAME cps1.cpp   : ROM_START( cawing ), cps1_10MHz, INPUT_PORTS_START( cawing ), ROT0
 *   MAME cps1_v.cpp : {"cawing", CPS_B_16, mapper_CA24B}
 *   FB Alpha 2012   : driver "cawing" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_16/mapper_CA24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t cawing_roms[] = {
    { "cae_30a.11f", 0x020000UL, 0x91fceacdUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "cae_35a.11h", 0x020000UL, 0x3ef03083UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "cae_31a.12f", 0x020000UL, 0xe5b75cafUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "cae_36a.12h", 0x020000UL, 0xc73fd713UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ca-32m.8h",   0x080000UL, 0x0c4837d4UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ca-5m.7a",    0x080000UL, 0x66d4cc37UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ca-7m.9a",    0x080000UL, 0xb6f896f2UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ca-1m.3a",    0x080000UL, 0x4d0620fdUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ca-3m.5a",    0x080000UL, 0x0b0341c3UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ca_9.12b",    0x010000UL, 0x96fe7485UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ca_18.11c",   0x020000UL, 0x4a613a2cUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ca_19.12c",   0x020000UL, 0x74584493UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t cawing_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t cawing_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t cawing_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawing_dip3[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t cawing_dip4[] = { { 0x10, "Easy" }, { 0x18, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t cawing_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawing_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawing_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawing_dip8[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawing_dip9[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t cawing_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t cawing_dips[] = {
    { "Coin A",                        0, 0x07, 8, cawing_dip0 },
    { "Coin B",                        0, 0x38, 8, cawing_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, cawing_dip2 },
    { "Difficulty Level (Enemy's Strength)", 1, 0x07, 8, cawing_dip3 },
    { "Difficulty Level (Player's Strength)", 1, 0x18, 4, cawing_dip4 },
    { "Free Play",                     2, 0x04, 2, cawing_dip5 },
    { "Freeze",                        2, 0x08, 2, cawing_dip6 },
    { "Flip Screen",                   2, 0x10, 2, cawing_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, cawing_dip8 },
    { "Allow Continue",                2, 0x40, 2, cawing_dip9 },
    { "Game Mode",                     2, 0x80, 2, cawing_dip10 }
};

/* ===========================================================================================
 * Mega Twins (World 900619) - MAME / FB Alpha set "mtwins" (parent).
 *   MAME cps1.cpp   : ROM_START( mtwins ), cps1_10MHz, INPUT_PORTS_START( mtwins ), ROT0
 *   MAME cps1_v.cpp : {"mtwins", CPS_B_14, mapper_CK24B}
 *   FB Alpha 2012   : driver "mtwins" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_14/mapper_CK24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t mtwins_roms[] = {
    { "che_30.11f",  0x020000UL, 0x9a2a2db1UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "che_35.11h",  0x020000UL, 0xa7f96b02UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "che_31.12f",  0x020000UL, 0xbbff8a99UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "che_36.12h",  0x020000UL, 0x0fa00c39UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ck-32m.8h",   0x080000UL, 0x9b70bd41UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ck-5m.7a",    0x080000UL, 0x4ec75f15UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ck-7m.9a",    0x080000UL, 0xd85d00d6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ck-1m.3a",    0x080000UL, 0xf33ca9d4UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ck-3m.5a",    0x080000UL, 0x0ba2047fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ch_09.12b",   0x010000UL, 0x4d4255b7UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ch_18.11c",   0x020000UL, 0xf909e8deUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ch_19.12c",   0x020000UL, 0xfc158cf7UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t mtwins_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t mtwins_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t mtwins_dip2[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t mtwins_dip3[] = { { 0x10, "1" }, { 0x18, "2" }, { 0x08, "3" }, { 0x00, "4" } };
static const zzc_dip_choice_t mtwins_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mtwins_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mtwins_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mtwins_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mtwins_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t mtwins_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t mtwins_dips[] = {
    { "Coin A",                        0, 0x07, 8, mtwins_dip0 },
    { "Coin B",                        0, 0x38, 8, mtwins_dip1 },
    { "Difficulty",                    1, 0x07, 8, mtwins_dip2 },
    { "Lives",                         1, 0x38, 4, mtwins_dip3 },
    { "Free Play",                     2, 0x04, 2, mtwins_dip4 },
    { "Freeze",                        2, 0x08, 2, mtwins_dip5 },
    { "Flip Screen",                   2, 0x10, 2, mtwins_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, mtwins_dip7 },
    { "Allow Continue",                2, 0x40, 2, mtwins_dip8 },
    { "Game Mode",                     2, 0x80, 2, mtwins_dip9 }
};

/* ===========================================================================================
 * Dynasty Wars (USA, B-Board 89624B-?) - MAME / FB Alpha set "dynwar" (parent).
 *   MAME cps1.cpp   : ROM_START( dynwar ), cps1_10MHz, INPUT_PORTS_START( dynwar ), ROT0
 *   MAME cps1_v.cpp : {"dynwar", CPS_B_02, mapper_TK24B1}
 *   FB Alpha 2012   : driver "dynwar" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_02/mapper_TK22B
 *   Mapper: MAME names the PAL of this 16-bit-ROM board TK24B1, FB Alpha uses TK22B (the 8-bit-ROM
 *   board). Both tables give the same tile addresses: sprites 0000-5fff and scroll1 6000-7fff at
 *   +0, scroll3 0000-3fff and scroll2 4000-7fff at +0x8000 (TK22B: 4 banks of 0x4000, TK24B1:
 *   2 banks of 0x8000). The engine only has TK22B, so TK22B is used.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t dynwar_roms[] = {
    { "30.11f",      0x020000UL, 0xf9ec6d68UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "35.11h",      0x020000UL, 0xe41fff2fUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "31.12f",      0x020000UL, 0xe3de76ffUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "36.12h",      0x020000UL, 0x7a13cfbfUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "tkm-9.8h",    0x080000UL, 0x93654bcfUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "tkm-5.7a",    0x080000UL, 0xf64bb6a0UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "tkm-8.9a",    0x080000UL, 0x21fe6274UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "tkm-6.3a",    0x080000UL, 0x0bf228cbUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "tkm-7.5a",    0x080000UL, 0x1255dfb1UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "tkm-1.8a",    0x080000UL, 0x44f7661eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "tkm-4.10a",   0x080000UL, 0xa54c515dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "tkm-2.4a",    0x080000UL, 0xca5c687cUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "tkm-3.6a",    0x080000UL, 0xf9fe6591UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "tke_17.12b",  0x010000UL, 0xb3b79d4fUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "tke_18.11c",  0x020000UL, 0xac6e307dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "tke_19.12c",  0x020000UL, 0x068741dbUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t dynwar_dip0[] = { { 0x01, "4 coins 1 credit" }, { 0x02, "3 coins 1 credit" }, { 0x03, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" } };
static const zzc_dip_choice_t dynwar_dip1[] = { { 0x08, "4 coins 1 credit" }, { 0x10, "3 coins 1 credit" }, { 0x18, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" } };
static const zzc_dip_choice_t dynwar_dip2[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t dynwar_dip3[] = { { 0x04, "1 (Easiest)" }, { 0x05, "2" }, { 0x06, "3" }, { 0x07, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t dynwar_dip4[] = { { 0x01, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t dynwar_dip5[] = { { 0x02, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t dynwar_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t dynwar_dip7[] = { { 0x00, "Off" }, { 0x20, "On" } };
static const zzc_dip_choice_t dynwar_dip8[] = { { 0x00, "No" }, { 0x40, "Yes" } };
static const zzc_dip_choice_t dynwar_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t dynwar_dips[] = {
    { "Coin A",                        0, 0x07, 8, dynwar_dip0 },
    { "Coin B",                        0, 0x38, 8, dynwar_dip1 },
    { "Free Play",                     0, 0x80, 2, dynwar_dip2 },
    { "Difficulty",                    1, 0x07, 8, dynwar_dip3 },
    { "Freeze",                        2, 0x01, 2, dynwar_dip4 },
    { "Turbo Mode",                    2, 0x02, 2, dynwar_dip5 },
    { "Flip Screen",                   2, 0x10, 2, dynwar_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, dynwar_dip7 },
    { "Allow Continue",                2, 0x40, 2, dynwar_dip8 },
    { "Game Mode",                     2, 0x80, 2, dynwar_dip9 }
};

/* ===========================================================================================
 * Three Wonders (World 910520) - MAME / FB Alpha set "3wonders" (parent).
 *   MAME cps1.cpp   : ROM_START( 3wonders ), cps1_10MHz, INPUT_PORTS_START( 3wonders ), ROT0
 *   MAME cps1_v.cpp : {"3wonders", CPS_B_21_BT1, mapper_RT24B}
 *   FB Alpha 2012   : driver "3wonders" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT1/mapper_RT24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t threewonders_roms[] = {
    { "rte_30a.11f", 0x020000UL, 0xef5b8b33UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "rte_35a.11h", 0x020000UL, 0x7d705529UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "rte_31a.12f", 0x020000UL, 0x32835e5eUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "rte_36a.12h", 0x020000UL, 0x7637975fUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "rt_28a.9f",   0x020000UL, 0x054137c8UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "rt_33a.9h",   0x020000UL, 0x7264cb1bUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "rte_29a.10f", 0x020000UL, 0xcddaa919UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "rte_34a.10h", 0x020000UL, 0xed52e7e5UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "rt-5m.7a",    0x080000UL, 0x86aef804UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "rt-7m.9a",    0x080000UL, 0x4f057110UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "rt-1m.3a",    0x080000UL, 0x902489d0UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "rt-3m.5a",    0x080000UL, 0xe35ce720UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "rt-6m.8a",    0x080000UL, 0x13cb0e7cUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "rt-8m.10a",   0x080000UL, 0x1f055014UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "rt-2m.4a",    0x080000UL, 0xe9a034f4UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "rt-4m.6a",    0x080000UL, 0xdf0eea8bUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "rt_9.12b",    0x010000UL, 0xabfca165UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "rt_18.11c",   0x020000UL, 0x26b211abUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "rt_19.12c",   0x020000UL, 0xdbe64ad0UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t threewonders_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t threewonders_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t threewonders_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t threewonders_dip3[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t threewonders_dip4[] = { { 0x03, "1" }, { 0x02, "2" }, { 0x01, "3" }, { 0x00, "5" } };
static const zzc_dip_choice_t threewonders_dip5[] = { { 0x0c, "Easy" }, { 0x08, "Normal" }, { 0x04, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t threewonders_dip6[] = { { 0x30, "1" }, { 0x20, "2" }, { 0x10, "3" }, { 0x00, "5" } };
static const zzc_dip_choice_t threewonders_dip7[] = { { 0xc0, "Easy" }, { 0x80, "Normal" }, { 0x40, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t threewonders_dip8[] = { { 0x03, "1" }, { 0x02, "2" }, { 0x01, "3" }, { 0x00, "5" } };
static const zzc_dip_choice_t threewonders_dip9[] = { { 0x0c, "Easy" }, { 0x08, "Normal" }, { 0x04, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t threewonders_dip10[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t threewonders_dip11[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t threewonders_dip12[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t threewonders_dip13[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t threewonders_dips[] = {
    { "Coin A",                        0, 0x07, 8, threewonders_dip0 },
    { "Coin B",                        0, 0x38, 8, threewonders_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, threewonders_dip2 },
    { "Freeze",                        0, 0x80, 2, threewonders_dip3 },
    { "Lives (Midnight Wanderers)",    1, 0x03, 4, threewonders_dip4 },
    { "Difficulty (Midnight Wanderers)", 1, 0x0c, 4, threewonders_dip5 },
    { "Lives (Chariot)",               1, 0x30, 4, threewonders_dip6 },
    { "Difficulty (Chariot)",          1, 0xc0, 4, threewonders_dip7 },
    { "Lives (Don't Pull)",            2, 0x03, 4, threewonders_dip8 },
    { "Difficulty (Don't Pull)",       2, 0x0c, 4, threewonders_dip9 },
    { "Flip Screen",                   2, 0x10, 2, threewonders_dip10 },
    { "Demo Sounds",                   2, 0x20, 2, threewonders_dip11 },
    { "Allow Continue",                2, 0x40, 2, threewonders_dip12 },
    { "Game Mode",                     2, 0x80, 2, threewonders_dip13 }
};

/* ---- A2b: vertical games ---- */
/* ===========================================================================================
 * 1941: Counter Attack (World 900227) - MAME / FB Alpha set "1941" (parent).
 *   MAME cps1.cpp   : ROM_START( 1941 ), cps1_10MHz, INPUT_PORTS_START( 1941 ), ROT270
 *   MAME cps1_v.cpp : {"1941", CPS_B_05, mapper_YI24B}
 *   FB Alpha 2012   : driver "1941" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_05/mapper_YI24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t c1941_roms[] = {
    { "41em_30.11f", 0x020000UL, 0x4249ec61UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "41em_35.11h", 0x020000UL, 0xddbee5ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "41em_31.12f", 0x020000UL, 0x584e88e5UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "41em_36.12h", 0x020000UL, 0x3cfc31d0UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "41-32m.8h",   0x080000UL, 0x4e9648caUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "41-5m.7a",    0x080000UL, 0x01d1cb11UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "41-7m.9a",    0x080000UL, 0xaeaa3509UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "41-1m.3a",    0x080000UL, 0xff77985aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "41-3m.5a",    0x080000UL, 0x983be58fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "41_9.12b",    0x010000UL, 0x0f9d8527UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "41_18.11c",   0x020000UL, 0xd1f15aebUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "41_19.12c",   0x020000UL, 0x15aec3a6UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t c1941_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t c1941_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t c1941_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t c1941_dip4[] = { { 0x18, "More Slowly" }, { 0x10, "Slowly" }, { 0x08, "Quickly" }, { 0x00, "More Quickly" } };
static const zzc_dip_choice_t c1941_dip5[] = { { 0x60, "Very Slow" }, { 0x40, "Slow" }, { 0x20, "Fast" }, { 0x00, "Very Fast" } };
static const zzc_dip_choice_t c1941_dip6[] = { { 0x80, "3 Bars" }, { 0x00, "4 Bars" } };
static const zzc_dip_choice_t c1941_dip7[] = { { 0x00, "Off" }, { 0x01, "On" } };
static const zzc_dip_choice_t c1941_dip8[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941_dip9[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941_dip10[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941_dip11[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941_dip12[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t c1941_dip13[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t c1941_dips[] = {
    { "Coin A",                        0, 0x07, 8, c1941_dip0 },
    { "Coin B",                        0, 0x38, 8, c1941_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, c1941_dip2 },
    { "Difficulty",                    1, 0x07, 8, c1941_dip3 },
    { "Level Up Timer",                1, 0x18, 4, c1941_dip4 },
    { "Bullet's Speed",                1, 0x60, 4, c1941_dip5 },
    { "Initial Vitality",              1, 0x80, 2, c1941_dip6 },
    { "Throttle Game Speed",           2, 0x01, 2, c1941_dip7 },
    { "Free Play",                     2, 0x04, 2, c1941_dip8 },
    { "Freeze",                        2, 0x08, 2, c1941_dip9 },
    { "Flip Screen",                   2, 0x10, 2, c1941_dip10 },
    { "Demo Sounds",                   2, 0x20, 2, c1941_dip11 },
    { "Allow Continue",                2, 0x40, 2, c1941_dip12 },
    { "Game Mode",                     2, 0x80, 2, c1941_dip13 }
};

/* ===========================================================================================
 * Mercs (World 900302) - MAME / FB Alpha set "mercs" (parent).
 *   MAME cps1.cpp   : ROM_START( mercs ), cps1_10MHz, INPUT_PORTS_START( mercs ), ROT270
 *   MAME cps1_v.cpp : {"mercs", CPS_B_12, mapper_O224B}
 *   FB Alpha 2012   : driver "mercs" (same ROM set by CRC32), init MercsInit, ConfigTable CPS_B_12/mapper_O224B
 *   Init: FB Alpha MercsInit = Cps1DisableBgHi = 1 + DrvInit -> quirk ZZC_Q_NO_BGHI.
 *   Player 3 at 0x800177 (MAME in2_addr 0x36 of the CPS-B at 0x800140): ZZC_PORTS_CPS1_3P.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t mercs_roms[] = {
    { "so2_30e.11f", 0x020000UL, 0xe17f9bf7UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "so2_35e.11h", 0x020000UL, 0x78e63575UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "so2_31e.12f", 0x020000UL, 0x51204d36UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "so2_36e.12h", 0x020000UL, 0x9cfba8b4UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "so2-32m.8h",  0x080000UL, 0x2eb5cf0cUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "so2-6m.8a",   0x080000UL, 0xaa6102afUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "so2-8m.10a",  0x080000UL, 0x839e6869UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "so2-2m.4a",   0x080000UL, 0x597c2875UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "so2-4m.6a",   0x080000UL, 0x912a9ca0UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "so2_24.7d",   0x020000UL, 0x3f254efeUL, ZZC_RK_GFX_B,         0, 0, 0, 0x200000UL },
    { "so2_14.7c",   0x020000UL, 0xf5a8905eUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200000UL },
    { "so2_26.9d",   0x020000UL, 0xf3aa5a4aUL, ZZC_RK_GFX_B,         2, 0, 0, 0x200000UL },
    { "so2_16.9c",   0x020000UL, 0xb43cd1a8UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200000UL },
    { "so2_20.3d",   0x020000UL, 0x8ca751a3UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200004UL },
    { "so2_10.3c",   0x020000UL, 0xe9f569fdUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200004UL },
    { "so2_22.5d",   0x020000UL, 0xfce9a377UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200004UL },
    { "so2_12.5c",   0x020000UL, 0xb7df8a06UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200004UL },
    { "so2_09.12b",  0x010000UL, 0xd09d7c7aUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "so2_18.11c",  0x020000UL, 0xbbea1643UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "so2_19.12c",  0x020000UL, 0xac58aa71UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t mercs_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t mercs_dip1[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mercs_dip2[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t mercs_dip3[] = { { 0x00, "1" }, { 0x08, "3" } };
static const zzc_dip_choice_t mercs_dip4[] = { { 0x00, "2 Players" }, { 0x10, "3 Players" } };
static const zzc_dip_choice_t mercs_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mercs_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mercs_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mercs_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t mercs_dip9[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_t mercs_dips[] = {
    { "Coinage",                       0, 0x07, 8, mercs_dip0 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, mercs_dip1 },
    { "Difficulty",                    1, 0x07, 8, mercs_dip2 },
    { "Coin Slots",                    1, 0x08, 2, mercs_dip3 },
    { "Play Mode",                     1, 0x10, 2, mercs_dip4 },
    { "Freeze",                        2, 0x08, 2, mercs_dip5 },
    { "Flip Screen",                   2, 0x10, 2, mercs_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, mercs_dip7 },
    { "Allow Continue",                2, 0x40, 2, mercs_dip8 },
    { "Service Mode",                  2, 0x80, 2, mercs_dip9 }
};

/* ==========================================================================================
 * A2a.1 - REVISIONS. Every official Capcom revision of the games above that MAME runs on the same
 * 10 MHz board (cps1_10MHz, empty_init); bootlegs, hacks and the 12 MHz "Resale" boards are not
 * listed. An entry's "parent" names the game it is a revision of: the GUI shows the parents only,
 * and the launcher switches to the revision whose files it finds (ZZCPS1.c, find_revision).
 * Each revision is a complete entry: ROM list, CPS-B, mapper and DIPs come from its own MAME
 * driver, so a revision on another B-board (ffightj: S222B; cawingu: CPS_B_05) is exact.
 * ========================================================================================== */
/* ===========================================================================================
 * Ghouls'n Ghosts (USA) - MAME / FB Alpha set "ghoulsu".
 *   MAME cps1.cpp   : ROM_START( ghoulsu ), cps1_10MHz, INPUT_PORTS_START( ghoulsu ), ROT0
 *   MAME cps1_v.cpp : {"ghoulsu", CPS_B_01, mapper_DM620}
 *   FB Alpha 2012   : driver "ghoulsu" (same ROM set by CRC32), init GhoulsInit, ConfigTable CPS_B_01/mapper_DM620
 *   Init: FB Alpha GhoulsInit = Ghouls (4-way, ZZC_Q_4WAY) + GhoulsCallback (byte swap of the word ROM, role PRG_WORDS_SWAP), as the parent.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t ghoulsu_roms[] = {
    { "dmu_29.10h",  0x020000UL, 0x334d85b2UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "dmu_30.10j",  0x020000UL, 0xcee8ceb5UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "dmu_27.9h",   0x020000UL, 0x4a524140UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "dmu_28.9j",   0x020000UL, 0x94aae205UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "dm-17.7j",    0x080000UL, 0x3ea1b0f2UL, ZZC_RK_PRG_WORDS_SWAP, 0, 0, 0, 0x080000UL },
    { "dm-05.3a",    0x080000UL, 0x0ba9c0b0UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "dm-07.3f",    0x080000UL, 0x5d760ab9UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "dm-06.3c",    0x080000UL, 0x4ba90b59UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "dm-08.3g",    0x080000UL, 0x4bdee9deUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "09.4a",       0x010000UL, 0xae24bb19UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200000UL },
    { "18.7a",       0x010000UL, 0xd34e271aUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200000UL },
    { "13.4e",       0x010000UL, 0x3f70dd37UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200000UL },
    { "22.7e",       0x010000UL, 0x7e69e2e6UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200000UL },
    { "11.4c",       0x010000UL, 0x37c9b6c6UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200004UL },
    { "20.7c",       0x010000UL, 0x2f1345b4UL, ZZC_RK_GFX_B,         1, 0, 0, 0x200004UL },
    { "15.4g",       0x010000UL, 0x3c2a212aUL, ZZC_RK_GFX_B,         2, 0, 0, 0x200004UL },
    { "24.7g",       0x010000UL, 0x889aac05UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200004UL },
    { "10.4b",       0x010000UL, 0xbcc0f28cUL, ZZC_RK_GFX_B,         0, 0, 0, 0x280000UL },
    { "19.7b",       0x010000UL, 0x2a40166aUL, ZZC_RK_GFX_B,         1, 0, 0, 0x280000UL },
    { "14.4f",       0x010000UL, 0x20f85c03UL, ZZC_RK_GFX_B,         2, 0, 0, 0x280000UL },
    { "23.7f",       0x010000UL, 0x8426144bUL, ZZC_RK_GFX_B,         3, 0, 0, 0x280000UL },
    { "12.4d",       0x010000UL, 0xda088d61UL, ZZC_RK_GFX_B,         0, 0, 0, 0x280004UL },
    { "21.7d",       0x010000UL, 0x17e11df0UL, ZZC_RK_GFX_B,         1, 0, 0, 0x280004UL },
    { "16.4h",       0x010000UL, 0xf187ba1cUL, ZZC_RK_GFX_B,         2, 0, 0, 0x280004UL },
    { "25.7h",       0x010000UL, 0x29f79c78UL, ZZC_RK_GFX_B,         3, 0, 0, 0x280004UL },
    { "26.10a",      0x010000UL, 0x3692f6e5UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL }
};
static const zzc_dip_choice_t ghoulsu_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t ghoulsu_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t ghoulsu_dip2[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t ghoulsu_dip3[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t ghoulsu_dip4[] = { { 0xc0, "Upright 1 Player" }, { 0x80, "Upright 2 Players" }, { 0x00, "Cocktail" } };
static const zzc_dip_choice_t ghoulsu_dip5[] = { { 0x04, "1 (Easiest)" }, { 0x05, "2" }, { 0x06, "3" }, { 0x07, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t ghoulsu_dip6[] = { { 0x20, "10K, 30K and every 30K" }, { 0x10, "20K, 50K and every 70K" }, { 0x30, "30K, 60K and every 70K" }, { 0x00, "40K, 70K and every 80K" } };
static const zzc_dip_choice_t ghoulsu_dip7[] = { { 0x20, "10K, 30K and every 30K" }, { 0x10, "20K, 50K and every 70K" }, { 0x30, "30K, 60K and every 70K" }, { 0x00, "40K, 70K and every 80K" } };
static const zzc_dip_choice_t ghoulsu_dip8[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ghoulsu_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ghoulsu_dip10[] = { { 0x20, "On" }, { 0x00, "Off" } };
static const zzc_dip_choice_t ghoulsu_dip11[] = { { 0x00, "No" }, { 0x40, "Yes" } };
static const zzc_dip_choice_t ghoulsu_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_choice_t ghoulsu_dip13[] = { { 0x00, "2" }, { 0x03, "3" }, { 0x02, "4" }, { 0x01, "5" } };
static const zzc_dip_t ghoulsu_dips[] = {
    { "Coin A",                        0, 0x07, 8, ghoulsu_dip0 },
    { "Coin B",                        0, 0x38, 8, ghoulsu_dip1 },
    { "Coin A",                        0, 0x07, 8, ghoulsu_dip2 },
    { "Coin B",                        0, 0x38, 8, ghoulsu_dip3 },
    { "Cabinet",                       0, 0xc0, 3, ghoulsu_dip4 },
    { "Difficulty",                    1, 0x07, 8, ghoulsu_dip5 },
    { "Bonus Life",                    1, 0x30, 4, ghoulsu_dip6 },
    { "Bonus Life",                    1, 0x30, 4, ghoulsu_dip7 },
    { "Freeze",                        1, 0x80, 2, ghoulsu_dip8 },
    { "Flip Screen",                   2, 0x10, 2, ghoulsu_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, ghoulsu_dip10 },
    { "Allow Continue",                2, 0x40, 2, ghoulsu_dip11 },
    { "Game Mode",                     2, 0x80, 2, ghoulsu_dip12 },
    { "Lives",                         2, 0x03, 4, ghoulsu_dip13 }
};

/* ===========================================================================================
 * Daimakaimura (Japan) - MAME / FB Alpha set "daimakai".
 *   MAME cps1.cpp   : ROM_START( daimakai ), cps1_10MHz, INPUT_PORTS_START( daimakai ), ROT0
 *   MAME cps1_v.cpp : {"daimakai", CPS_B_01, mapper_DM22A}
 *   FB Alpha 2012   : driver "daimakai" (same ROM set by CRC32), init DaimakaiInit, ConfigTable CPS_B_01/mapper_DM22A
 *   Init: FB Alpha DaimakaiInit = Ghouls (4-way, ZZC_Q_4WAY) only: its program is in byte ROMs, no swap.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t daimakai_roms[] = {
    { "dmj_38.12f",  0x020000UL, 0x82fd1798UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "dmj_39.12h",  0x020000UL, 0x35366cccUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "dmj_40.13f",  0x020000UL, 0xa17c170aUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "dmj_41.13h",  0x020000UL, 0x6af0b391UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "dm_33.10f",   0x020000UL, 0x384d60c4UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "dm_34.10h",   0x020000UL, 0x19abe30fUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "dm_35.11f",   0x020000UL, 0xc04b85c8UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "dm_36.11h",   0x020000UL, 0x89be83deUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "dm_02.4b",    0x020000UL, 0x8b98dc48UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "dm_01.4a",    0x020000UL, 0x80896c33UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "dm_10.9b",    0x020000UL, 0xc2e7d9efUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "dm_09.9a",    0x020000UL, 0xc9c4afa5UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "dm_18.5e",    0x020000UL, 0x1aa0db99UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "dm_17.5c",    0x020000UL, 0xdc6ed8adUL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "dm_30.8h",    0x020000UL, 0xd9d3f8bdUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "dm_29.8f",    0x020000UL, 0x49a48796UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "dm_04.5b",    0x020000UL, 0xa4f4f8f0UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "dm_03.5a",    0x020000UL, 0xb1033e62UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "dm_12.10b",   0x020000UL, 0x10fdd76aUL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "dm_11.10a",   0x020000UL, 0x9040cb04UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "dm_20.7e",    0x020000UL, 0x281d0b3eUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "dm_19.7c",    0x020000UL, 0x2623b52fUL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "dm_32.9h",    0x020000UL, 0x99692344UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "dm_31.9f",    0x020000UL, 0x54acb729UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "dm_06.7b",    0x010000UL, 0xae24bb19UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200000UL },
    { "dm_05.7a",    0x010000UL, 0xd34e271aUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200000UL },
    { "dm_14.11b",   0x010000UL, 0x3f70dd37UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200000UL },
    { "dm_13.11a",   0x010000UL, 0x7e69e2e6UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200000UL },
    { "dm_22.8e",    0x010000UL, 0x37c9b6c6UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200004UL },
    { "dm_21.8c",    0x010000UL, 0x2f1345b4UL, ZZC_RK_GFX_B,         1, 0, 0, 0x200004UL },
    { "dm_26.10e",   0x010000UL, 0x3c2a212aUL, ZZC_RK_GFX_B,         2, 0, 0, 0x200004UL },
    { "dm_25.10c",   0x010000UL, 0x889aac05UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200004UL },
    { "dm_08.8b",    0x010000UL, 0xbcc0f28cUL, ZZC_RK_GFX_B,         0, 0, 0, 0x280000UL },
    { "dm_07.8a",    0x010000UL, 0x2a40166aUL, ZZC_RK_GFX_B,         1, 0, 0, 0x280000UL },
    { "dm_16.12b",   0x010000UL, 0x20f85c03UL, ZZC_RK_GFX_B,         2, 0, 0, 0x280000UL },
    { "dm_15.12a",   0x010000UL, 0x8426144bUL, ZZC_RK_GFX_B,         3, 0, 0, 0x280000UL },
    { "dm_24.9e",    0x010000UL, 0xda088d61UL, ZZC_RK_GFX_B,         0, 0, 0, 0x280004UL },
    { "dm_23.9c",    0x010000UL, 0x17e11df0UL, ZZC_RK_GFX_B,         1, 0, 0, 0x280004UL },
    { "dm_28.11e",   0x010000UL, 0xf187ba1cUL, ZZC_RK_GFX_B,         2, 0, 0, 0x280004UL },
    { "dm_27.11c",   0x010000UL, 0x29f79c78UL, ZZC_RK_GFX_B,         3, 0, 0, 0x280004UL },
    { "37.13c",      0x010000UL, 0x3692f6e5UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL }
};
static const zzc_dip_choice_t daimakai_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t daimakai_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t daimakai_dip2[] = { { 0xc0, "Upright 1 Player" }, { 0x80, "Upright 2 Players" }, { 0x00, "Cocktail" } };
static const zzc_dip_choice_t daimakai_dip3[] = { { 0x04, "1 (Easiest)" }, { 0x05, "2" }, { 0x06, "3" }, { 0x07, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t daimakai_dip4[] = { { 0x20, "10K, 30K and every 30K" }, { 0x10, "20K, 50K and every 70K" }, { 0x30, "30K, 60K and every 70K" }, { 0x00, "40K, 70K and every 80K" } };
static const zzc_dip_choice_t daimakai_dip5[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t daimakai_dip6[] = { { 0x03, "3" }, { 0x02, "4" }, { 0x01, "5" }, { 0x00, "6" } };
static const zzc_dip_choice_t daimakai_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t daimakai_dip8[] = { { 0x20, "On" }, { 0x00, "Off" } };
static const zzc_dip_choice_t daimakai_dip9[] = { { 0x00, "No" }, { 0x40, "Yes" } };
static const zzc_dip_choice_t daimakai_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t daimakai_dips[] = {
    { "Coin A",                        0, 0x07, 8, daimakai_dip0 },
    { "Coin B",                        0, 0x38, 8, daimakai_dip1 },
    { "Cabinet",                       0, 0xc0, 3, daimakai_dip2 },
    { "Difficulty",                    1, 0x07, 8, daimakai_dip3 },
    { "Bonus Life",                    1, 0x30, 4, daimakai_dip4 },
    { "Freeze",                        1, 0x80, 2, daimakai_dip5 },
    { "Lives",                         2, 0x03, 4, daimakai_dip6 },
    { "Flip Screen",                   2, 0x10, 2, daimakai_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, daimakai_dip8 },
    { "Allow Continue",                2, 0x40, 2, daimakai_dip9 },
    { "Game Mode",                     2, 0x80, 2, daimakai_dip10 }
};

/* ===========================================================================================
 * Strider (USA, B-Board 89624B-3) - MAME / FB Alpha set "striderua".
 *   MAME cps1.cpp   : ROM_START( striderua ), cps1_10MHz, INPUT_PORTS_START( stridrua ), ROT0
 *   MAME cps1_v.cpp : {"striderua", CPS_B_01, mapper_ST24M1}
 *   FB Alpha 2012   : driver "striderua" (same ROM set by CRC32), init StriderInit, ConfigTable CPS_B_01/mapper_ST24M1
 *   Init: FB Alpha StriderInit = DrvInit + CpsLoadStars(5): same tile ROMs and star ROMs as the parent.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t striderua_roms[] = {
    { "30.11f",      0x020000UL, 0x66aec273UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "35.11h",      0x020000UL, 0x50e0e865UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "31.12f",      0x020000UL, 0xeae93bd1UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "36.12h",      0x020000UL, 0xb904a31dUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "st-14.8h",    0x080000UL, 0x9b3cfc08UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "st-2.8a",     0x080000UL, 0x4eee9aeaUL, ZZC_RK_GFX_W,         0, 1, 0, 0x000000UL },
    { "st-11.10a",   0x080000UL, 0x2d7f21e4UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "st-5.4a",     0x080000UL, 0x7705aa46UL, ZZC_RK_GFX_W,         0, 2, 0, 0x000004UL },
    { "st-9.6a",     0x080000UL, 0x5b18b722UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "st-1.7a",     0x080000UL, 0x005f000bUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "st-10.9a",    0x080000UL, 0xb9441519UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "st-4.3a",     0x080000UL, 0xb7d04e8bUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "st-8.5a",     0x080000UL, 0x6b4713b4UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "09.12b",      0x010000UL, 0x08d63519UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "18.11c",      0x020000UL, 0x4386bc80UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "19.12c",      0x020000UL, 0x444536d7UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t striderua_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t striderua_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t striderua_dip2[] = { { 0xc0, "Upright 1 Player" }, { 0x80, "Upright 2 Players" }, { 0x00, "Cocktail" } };
static const zzc_dip_choice_t striderua_dip3[] = { { 0x04, "1 (Easiest)" }, { 0x05, "2" }, { 0x06, "3" }, { 0x07, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t striderua_dip4[] = { { 0x30, "20K, 40K then every 60K" }, { 0x20, "30K, 50K then every 70K" }, { 0x10, "20K & 60K only" }, { 0x00, "30K & 60K only" } };
static const zzc_dip_choice_t striderua_dip5[] = { { 0xc0, "-3" }, { 0x00, "-1" }, { 0x80, "Default" } };
static const zzc_dip_choice_t striderua_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t striderua_dip7[] = { { 0x00, "2" }, { 0x03, "3" }, { 0x02, "4" }, { 0x01, "5" } };
static const zzc_dip_choice_t striderua_dip8[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t striderua_dip9[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t striderua_dip10[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t striderua_dip11[] = { { 0x00, "Off" }, { 0x20, "On" } };
static const zzc_dip_choice_t striderua_dip12[] = { { 0x00, "No" }, { 0x40, "Yes" } };
static const zzc_dip_choice_t striderua_dip13[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t striderua_dips[] = {
    { "Coin A",                        0, 0x07, 8, striderua_dip0 },
    { "Coin B",                        0, 0x38, 8, striderua_dip1 },
    { "Cabinet",                       0, 0xc0, 3, striderua_dip2 },
    { "Difficulty",                    1, 0x07, 8, striderua_dip3 },
    { "Bonus Life",                    1, 0x30, 4, striderua_dip4 },
    { "Internal Diff. on Life Loss",   1, 0xc0, 3, striderua_dip5 },
    { "2 Coins to Start, 1 to Continue", 1, 0x08, 2, striderua_dip6 },
    { "Lives",                         2, 0x03, 4, striderua_dip7 },
    { "Freeze",                        2, 0x04, 2, striderua_dip8 },
    { "Free Play",                     2, 0x08, 2, striderua_dip9 },
    { "Flip Screen",                   2, 0x10, 2, striderua_dip10 },
    { "Demo Sounds",                   2, 0x20, 2, striderua_dip11 },
    { "Allow Continue",                2, 0x40, 2, striderua_dip12 },
    { "Game Mode",                     2, 0x80, 2, striderua_dip13 }
};

/* ===========================================================================================
 * Strider Hiryu (Japan) - MAME / FB Alpha set "striderj".
 *   MAME cps1.cpp   : ROM_START( striderj ), cps1_10MHz, INPUT_PORTS_START( strider ), ROT0
 *   MAME cps1_v.cpp : {"striderj", CPS_B_01, mapper_ST22B}
 *   FB Alpha 2012   : driver "striderj" (same ROM set by CRC32), init StriderjInit, ConfigTable CPS_B_01/mapper_ST22B
 *   Stars: FB Alpha StriderjInit = CpsLoadStarsByte(CpsStar, 8): ROMs 8 and 12 of its list,
 *   sth_09.4b and sth_24.5e (first 0x1000 bytes each), assigned star = 1 / 2.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t striderj_roms[] = {
    { "sth_36.12f",  0x020000UL, 0x53c7b006UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sth_42.12h",  0x020000UL, 0x4037f65fUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sth_37.13f",  0x020000UL, 0x80e8877dUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sth_43.13h",  0x020000UL, 0x6b3fa466UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sth_34.10f",  0x020000UL, 0xbea770b5UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sth_40.10h",  0x020000UL, 0x43b922dcUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sth_35.11f",  0x020000UL, 0x5cc429daUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sth_41.11h",  0x020000UL, 0x50af457fUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sth_09.4b",   0x020000UL, 0x1ef6bfbdUL, ZZC_RK_GFX_B,         0, 1, 0, 0x000000UL },
    { "sth_01.4a",   0x020000UL, 0x1e21b0c1UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "sth_13.9b",   0x020000UL, 0x063263aeUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "sth_05.9a",   0x020000UL, 0xec9f8714UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "sth_24.5e",   0x020000UL, 0x6356f4d2UL, ZZC_RK_GFX_B,         0, 2, 0, 0x000004UL },
    { "sth_17.5c",   0x020000UL, 0xb4f73d86UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "sth_38.8h",   0x020000UL, 0xee5abfc2UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "sth_32.8f",   0x020000UL, 0x44a206a3UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "sth_10.5b",   0x020000UL, 0xdf3dd3bcUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "sth_02.5a",   0x020000UL, 0xc75f9ea0UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "sth_14.10b",  0x020000UL, 0x6c03e19dUL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "sth_06.10a",  0x020000UL, 0xd84f5478UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "sth_25.7e",   0x020000UL, 0x921e506aUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "sth_18.7c",   0x020000UL, 0x5b318956UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "sth_39.9h",   0x020000UL, 0x9321d6aaUL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "sth_33.9f",   0x020000UL, 0xb47ddfc7UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "sth_11.7b",   0x020000UL, 0x2484f241UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200000UL },
    { "sth_03.7a",   0x020000UL, 0xaaa07245UL, ZZC_RK_GFX_B,         1, 0, 0, 0x200000UL },
    { "sth_15.11b",  0x020000UL, 0xe415d943UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200000UL },
    { "sth_07.11a",  0x020000UL, 0x97d072d2UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200000UL },
    { "sth_26.8e",   0x020000UL, 0x0ebfcb02UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200004UL },
    { "sth_19.8c",   0x020000UL, 0x257ce683UL, ZZC_RK_GFX_B,         1, 0, 0, 0x200004UL },
    { "sth_28.10e",  0x020000UL, 0x98ac8cd1UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200004UL },
    { "sth_21.10c",  0x020000UL, 0x538d9423UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200004UL },
    { "sth_12.8b",   0x020000UL, 0xf670a477UL, ZZC_RK_GFX_B,         0, 0, 0, 0x300000UL },
    { "sth_04.8a",   0x020000UL, 0x853d3e01UL, ZZC_RK_GFX_B,         1, 0, 0, 0x300000UL },
    { "sth_16.12b",  0x020000UL, 0x4092019fUL, ZZC_RK_GFX_B,         2, 0, 0, 0x300000UL },
    { "sth_08.12a",  0x020000UL, 0x2ce9b4c7UL, ZZC_RK_GFX_B,         3, 0, 0, 0x300000UL },
    { "sth_27.9e",   0x020000UL, 0xf82c88d9UL, ZZC_RK_GFX_B,         0, 0, 0, 0x300004UL },
    { "sth_20.9c",   0x020000UL, 0xeb584dd4UL, ZZC_RK_GFX_B,         1, 0, 0, 0x300004UL },
    { "sth_29.11e",  0x020000UL, 0x34ae2997UL, ZZC_RK_GFX_B,         2, 0, 0, 0x300004UL },
    { "sth_22.11c",  0x020000UL, 0x78dd9c48UL, ZZC_RK_GFX_B,         3, 0, 0, 0x300004UL },
    { "sth_23.13c",  0x010000UL, 0x2ed403bcUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sth_30.12e",  0x020000UL, 0x4386bc80UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sth_31.13e",  0x020000UL, 0x444536d7UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t striderj_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t striderj_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t striderj_dip2[] = { { 0xc0, "Upright 1 Player" }, { 0x80, "Upright 2 Players" }, { 0x00, "Cocktail" } };
static const zzc_dip_choice_t striderj_dip3[] = { { 0x04, "1 (Easiest)" }, { 0x05, "2" }, { 0x06, "3" }, { 0x07, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t striderj_dip4[] = { { 0x30, "20K, 40K then every 60K" }, { 0x20, "30K, 50K then every 70K" }, { 0x10, "20K & 60K only" }, { 0x00, "30K & 60K only" } };
static const zzc_dip_choice_t striderj_dip5[] = { { 0xc0, "-3" }, { 0x00, "-1" }, { 0x80, "Default" } };
static const zzc_dip_choice_t striderj_dip6[] = { { 0x00, "2" }, { 0x03, "3" }, { 0x02, "4" }, { 0x01, "5" } };
static const zzc_dip_choice_t striderj_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t striderj_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t striderj_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t striderj_dip10[] = { { 0x00, "Off" }, { 0x20, "On" } };
static const zzc_dip_choice_t striderj_dip11[] = { { 0x00, "No" }, { 0x40, "Yes" } };
static const zzc_dip_choice_t striderj_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t striderj_dips[] = {
    { "Coin A",                        0, 0x07, 8, striderj_dip0 },
    { "Coin B",                        0, 0x38, 8, striderj_dip1 },
    { "Cabinet",                       0, 0xc0, 3, striderj_dip2 },
    { "Difficulty",                    1, 0x07, 8, striderj_dip3 },
    { "Bonus Life",                    1, 0x30, 4, striderj_dip4 },
    { "Internal Diff. on Life Loss",   1, 0xc0, 3, striderj_dip5 },
    { "Lives",                         2, 0x03, 4, striderj_dip6 },
    { "Freeze",                        2, 0x04, 2, striderj_dip7 },
    { "Free Play",                     2, 0x08, 2, striderj_dip8 },
    { "Flip Screen",                   2, 0x10, 2, striderj_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, striderj_dip10 },
    { "Allow Continue",                2, 0x40, 2, striderj_dip11 },
    { "Game Mode",                     2, 0x80, 2, striderj_dip12 }
};

/* ===========================================================================================
 * Dynasty Wars (USA, B-Board 88622B-3) - MAME / FB Alpha set "dynwara".
 *   MAME cps1.cpp   : ROM_START( dynwara ), cps1_10MHz, INPUT_PORTS_START( dynwar ), ROT0
 *   MAME cps1_v.cpp : {"dynwara", CPS_B_02, mapper_TK22B}
 *   FB Alpha 2012   : driver "dynwara" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_02/mapper_TK22B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t dynwara_roms[] = {
    { "tke_36.12f",  0x020000UL, 0x895991d1UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "tke_42.12h",  0x020000UL, 0xc898d2e8UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "tke_37.13f",  0x020000UL, 0xb228d58cUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "tke_43.13h",  0x020000UL, 0x1a14375aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "34.10f",      0x020000UL, 0x8f663d00UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "40.10h",      0x020000UL, 0x1586dbf3UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "35.11f",      0x020000UL, 0x9db93d7aUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "41.11h",      0x020000UL, 0x1aae69a4UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "09.4b",       0x020000UL, 0xc3e83c69UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "01.4a",       0x020000UL, 0x187b2886UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "13.9b",       0x020000UL, 0x0273d87dUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "05.9a",       0x020000UL, 0x339378b8UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "24.5e",       0x020000UL, 0xc6909b6fUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "17.5c",       0x020000UL, 0x2e2f8320UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "38.8h",       0x020000UL, 0xcd7923edUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "32.8f",       0x020000UL, 0x21a0a453UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "10.5b",       0x020000UL, 0xff28f8d0UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "02.5a",       0x020000UL, 0xcc83c02fUL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "14.10b",      0x020000UL, 0x58d9b32fUL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "06.10a",      0x020000UL, 0x6f9edd75UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "25.7e",       0x020000UL, 0x152ea74aUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "18.7c",       0x020000UL, 0x1833f932UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "39.9h",       0x020000UL, 0xbc09b360UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "33.9f",       0x020000UL, 0x89de1533UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "11.7b",       0x020000UL, 0x29eaf490UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200000UL },
    { "03.7a",       0x020000UL, 0x7bf51337UL, ZZC_RK_GFX_B,         1, 0, 0, 0x200000UL },
    { "15.11b",      0x020000UL, 0xd36cdb91UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200000UL },
    { "07.11a",      0x020000UL, 0xe04af054UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200000UL },
    { "26.8e",       0x020000UL, 0x07fc714bUL, ZZC_RK_GFX_B,         0, 0, 0, 0x200004UL },
    { "19.8c",       0x020000UL, 0x7114e5c6UL, ZZC_RK_GFX_B,         1, 0, 0, 0x200004UL },
    { "28.10e",      0x020000UL, 0xaf62bf07UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200004UL },
    { "21.10c",      0x020000UL, 0x523f462aUL, ZZC_RK_GFX_B,         3, 0, 0, 0x200004UL },
    { "12.8b",       0x020000UL, 0x38652339UL, ZZC_RK_GFX_B,         0, 0, 0, 0x300000UL },
    { "04.8a",       0x020000UL, 0x4951bc0fUL, ZZC_RK_GFX_B,         1, 0, 0, 0x300000UL },
    { "16.12b",      0x020000UL, 0x381608aeUL, ZZC_RK_GFX_B,         2, 0, 0, 0x300000UL },
    { "08.12a",      0x020000UL, 0xb475d4e9UL, ZZC_RK_GFX_B,         3, 0, 0, 0x300000UL },
    { "27.9e",       0x020000UL, 0xa27e81faUL, ZZC_RK_GFX_B,         0, 0, 0, 0x300004UL },
    { "20.9c",       0x020000UL, 0x002796dcUL, ZZC_RK_GFX_B,         1, 0, 0, 0x300004UL },
    { "29.11e",      0x020000UL, 0x6b41f82dUL, ZZC_RK_GFX_B,         2, 0, 0, 0x300004UL },
    { "22.11c",      0x020000UL, 0x52145369UL, ZZC_RK_GFX_B,         3, 0, 0, 0x300004UL },
    { "23.13c",      0x010000UL, 0xb3b79d4fUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "tke_30.12e",  0x020000UL, 0xac6e307dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "tke_31.13e",  0x020000UL, 0x068741dbUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t dynwara_dip0[] = { { 0x01, "4 coins 1 credit" }, { 0x02, "3 coins 1 credit" }, { 0x03, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" } };
static const zzc_dip_choice_t dynwara_dip1[] = { { 0x08, "4 coins 1 credit" }, { 0x10, "3 coins 1 credit" }, { 0x18, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" } };
static const zzc_dip_choice_t dynwara_dip2[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t dynwara_dip3[] = { { 0x04, "1 (Easiest)" }, { 0x05, "2" }, { 0x06, "3" }, { 0x07, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t dynwara_dip4[] = { { 0x01, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t dynwara_dip5[] = { { 0x02, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t dynwara_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t dynwara_dip7[] = { { 0x00, "Off" }, { 0x20, "On" } };
static const zzc_dip_choice_t dynwara_dip8[] = { { 0x00, "No" }, { 0x40, "Yes" } };
static const zzc_dip_choice_t dynwara_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t dynwara_dips[] = {
    { "Coin A",                        0, 0x07, 8, dynwara_dip0 },
    { "Coin B",                        0, 0x38, 8, dynwara_dip1 },
    { "Free Play",                     0, 0x80, 2, dynwara_dip2 },
    { "Difficulty",                    1, 0x07, 8, dynwara_dip3 },
    { "Freeze",                        2, 0x01, 2, dynwara_dip4 },
    { "Turbo Mode",                    2, 0x02, 2, dynwara_dip5 },
    { "Flip Screen",                   2, 0x10, 2, dynwara_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, dynwara_dip7 },
    { "Allow Continue",                2, 0x40, 2, dynwara_dip8 },
    { "Game Mode",                     2, 0x80, 2, dynwara_dip9 }
};

/* ===========================================================================================
 * Tenchi wo Kurau (Japan) - MAME / FB Alpha set "dynwarj".
 *   MAME cps1.cpp   : ROM_START( dynwarj ), cps1_10MHz, INPUT_PORTS_START( dynwar ), ROT0
 *   MAME cps1_v.cpp : {"dynwarj", CPS_B_02, mapper_TK22B}
 *   FB Alpha 2012   : driver "dynwarj" is another revision (other ROMs): driver "dynwarj", init DrvInit, ConfigTable CPS_B_02/mapper_TK22B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t dynwarj_roms[] = {
    { "36.12f",      0x020000UL, 0x1a516657UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "42.12h",      0x020000UL, 0x12a290a0UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "37.13f",      0x020000UL, 0x932fc943UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "43.13h",      0x020000UL, 0x872ad76dUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "34.10f",      0x020000UL, 0x8f663d00UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "40.10h",      0x020000UL, 0x1586dbf3UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "35.11f",      0x020000UL, 0x9db93d7aUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "41.11h",      0x020000UL, 0x1aae69a4UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "09.4b",       0x020000UL, 0xc3e83c69UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "01.4a",       0x020000UL, 0x187b2886UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "13.9b",       0x020000UL, 0x0273d87dUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "05.9a",       0x020000UL, 0x339378b8UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "24.5e",       0x020000UL, 0xc6909b6fUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "17.5c",       0x020000UL, 0x2e2f8320UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "38.8h",       0x020000UL, 0xcd7923edUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "32.8f",       0x020000UL, 0x21a0a453UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "10.5b",       0x020000UL, 0xff28f8d0UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "02.5a",       0x020000UL, 0xcc83c02fUL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "14.10b",      0x020000UL, 0x18fb232cUL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "06.10a",      0x020000UL, 0x6f9edd75UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "25.7e",       0x020000UL, 0x152ea74aUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "18.7c",       0x020000UL, 0x1833f932UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "39.9h",       0x020000UL, 0xbc09b360UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "33.9f",       0x020000UL, 0x89de1533UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "11.7b",       0x020000UL, 0x29eaf490UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200000UL },
    { "03.7a",       0x020000UL, 0x7bf51337UL, ZZC_RK_GFX_B,         1, 0, 0, 0x200000UL },
    { "15.11b",      0x020000UL, 0xd36cdb91UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200000UL },
    { "07.11a",      0x020000UL, 0xe04af054UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200000UL },
    { "26.8e",       0x020000UL, 0x07fc714bUL, ZZC_RK_GFX_B,         0, 0, 0, 0x200004UL },
    { "19.8c",       0x020000UL, 0x7114e5c6UL, ZZC_RK_GFX_B,         1, 0, 0, 0x200004UL },
    { "28.10e",      0x020000UL, 0xaf62bf07UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200004UL },
    { "21.10c",      0x020000UL, 0x523f462aUL, ZZC_RK_GFX_B,         3, 0, 0, 0x200004UL },
    { "12.8b",       0x020000UL, 0x38652339UL, ZZC_RK_GFX_B,         0, 0, 0, 0x300000UL },
    { "04.8a",       0x020000UL, 0x4951bc0fUL, ZZC_RK_GFX_B,         1, 0, 0, 0x300000UL },
    { "16.12b",      0x020000UL, 0x381608aeUL, ZZC_RK_GFX_B,         2, 0, 0, 0x300000UL },
    { "08.12a",      0x020000UL, 0xb475d4e9UL, ZZC_RK_GFX_B,         3, 0, 0, 0x300000UL },
    { "27.9e",       0x020000UL, 0xa27e81faUL, ZZC_RK_GFX_B,         0, 0, 0, 0x300004UL },
    { "20.9c",       0x020000UL, 0x002796dcUL, ZZC_RK_GFX_B,         1, 0, 0, 0x300004UL },
    { "29.11e",      0x020000UL, 0x6b41f82dUL, ZZC_RK_GFX_B,         2, 0, 0, 0x300004UL },
    { "22.11c",      0x020000UL, 0x52145369UL, ZZC_RK_GFX_B,         3, 0, 0, 0x300004UL },
    { "23.13c",      0x010000UL, 0xb3b79d4fUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "30.12e",      0x020000UL, 0x7e5f6cb4UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "31.13e",      0x020000UL, 0x4a30c737UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t dynwarj_dip0[] = { { 0x01, "4 coins 1 credit" }, { 0x02, "3 coins 1 credit" }, { 0x03, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" } };
static const zzc_dip_choice_t dynwarj_dip1[] = { { 0x08, "4 coins 1 credit" }, { 0x10, "3 coins 1 credit" }, { 0x18, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" } };
static const zzc_dip_choice_t dynwarj_dip2[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t dynwarj_dip3[] = { { 0x04, "1 (Easiest)" }, { 0x05, "2" }, { 0x06, "3" }, { 0x07, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t dynwarj_dip4[] = { { 0x01, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t dynwarj_dip5[] = { { 0x02, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t dynwarj_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t dynwarj_dip7[] = { { 0x00, "Off" }, { 0x20, "On" } };
static const zzc_dip_choice_t dynwarj_dip8[] = { { 0x00, "No" }, { 0x40, "Yes" } };
static const zzc_dip_choice_t dynwarj_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t dynwarj_dips[] = {
    { "Coin A",                        0, 0x07, 8, dynwarj_dip0 },
    { "Coin B",                        0, 0x38, 8, dynwarj_dip1 },
    { "Free Play",                     0, 0x80, 2, dynwarj_dip2 },
    { "Difficulty",                    1, 0x07, 8, dynwarj_dip3 },
    { "Freeze",                        2, 0x01, 2, dynwarj_dip4 },
    { "Turbo Mode",                    2, 0x02, 2, dynwarj_dip5 },
    { "Flip Screen",                   2, 0x10, 2, dynwarj_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, dynwarj_dip7 },
    { "Allow Continue",                2, 0x40, 2, dynwarj_dip8 },
    { "Game Mode",                     2, 0x80, 2, dynwarj_dip9 }
};

/* ===========================================================================================
 * Willow (USA) - MAME / FB Alpha set "willowu".
 *   MAME cps1.cpp   : ROM_START( willowu ), cps1_10MHz, INPUT_PORTS_START( willow ), ROT0
 *   MAME cps1_v.cpp : {"willowu", CPS_B_03, mapper_WL24B}
 *   FB Alpha 2012   : driver "willow" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_03/mapper_WL24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t willowu_roms[] = {
    { "wlu_30.11f",  0x020000UL, 0xd604dbb1UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "35.11h",      0x020000UL, 0x7a791e77UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "wlu_31.12f",  0x020000UL, 0x0eb48a83UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "wlu_36.12h",  0x020000UL, 0x36100209UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "wlm-32.8h",   0x080000UL, 0xdfd9f643UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "wlm-7.7a",    0x080000UL, 0xafa74b73UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "wlm-5.9a",    0x080000UL, 0x12a0dc0bUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "wlm-3.3a",    0x080000UL, 0xc6f2abceUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "wlm-1.5a",    0x080000UL, 0x4aa4c6d3UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "wl_24.7d",    0x020000UL, 0x6f0adee5UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200000UL },
    { "wl_14.7c",    0x020000UL, 0x9cf3027dUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200000UL },
    { "wl_26.9d",    0x020000UL, 0xf09c8ecfUL, ZZC_RK_GFX_B,         2, 0, 0, 0x200000UL },
    { "wl_16.9c",    0x020000UL, 0xe35407aaUL, ZZC_RK_GFX_B,         3, 0, 0, 0x200000UL },
    { "wl_20.3d",    0x020000UL, 0x84992350UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200004UL },
    { "wl_10.3c",    0x020000UL, 0xb87b5a36UL, ZZC_RK_GFX_B,         1, 0, 0, 0x200004UL },
    { "wl_22.5d",    0x020000UL, 0xfd3f89f0UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200004UL },
    { "wl_12.5c",    0x020000UL, 0x7da49d69UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200004UL },
    { "wl_09.12b",   0x010000UL, 0xf6b3d060UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "wl_18.11c",   0x020000UL, 0xbde23d4dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "wl_19.12c",   0x020000UL, 0x683898f5UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t willowu_dip0[] = { { 0x01, "4 coins 1 credit" }, { 0x02, "3 coins 1 credit" }, { 0x03, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" } };
static const zzc_dip_choice_t willowu_dip1[] = { { 0x08, "4 coins 1 credit" }, { 0x10, "3 coins 1 credit" }, { 0x18, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" } };
static const zzc_dip_choice_t willowu_dip2[] = { { 0xc0, "Upright 1 Player" }, { 0x80, "Upright 2 Players" }, { 0x00, "Cocktail" } };
static const zzc_dip_choice_t willowu_dip3[] = { { 0x04, "1 (Easiest)" }, { 0x05, "2" }, { 0x06, "3" }, { 0x07, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t willowu_dip4[] = { { 0x10, "Slow" }, { 0x18, "Normal" }, { 0x08, "Fast" }, { 0x00, "Very Fast" } };
static const zzc_dip_choice_t willowu_dip5[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t willowu_dip6[] = { { 0x02, "1" }, { 0x03, "2" }, { 0x01, "3" }, { 0x00, "4" } };
static const zzc_dip_choice_t willowu_dip7[] = { { 0x00, "2" }, { 0x0c, "3" }, { 0x08, "4" }, { 0x04, "5" } };
static const zzc_dip_choice_t willowu_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t willowu_dip9[] = { { 0x00, "Off" }, { 0x20, "On" } };
static const zzc_dip_choice_t willowu_dip10[] = { { 0x00, "No" }, { 0x40, "Yes" } };
static const zzc_dip_choice_t willowu_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t willowu_dips[] = {
    { "Coin A",                        0, 0x07, 8, willowu_dip0 },
    { "Coin B",                        0, 0x38, 8, willowu_dip1 },
    { "Cabinet",                       0, 0xc0, 3, willowu_dip2 },
    { "Difficulty",                    1, 0x07, 8, willowu_dip3 },
    { "Nando Speed",                   1, 0x18, 4, willowu_dip4 },
    { "Stage Magic Continue",          1, 0x80, 2, willowu_dip5 },
    { "Lives",                         2, 0x03, 4, willowu_dip6 },
    { "Vitality",                      2, 0x0c, 4, willowu_dip7 },
    { "Flip Screen",                   2, 0x10, 2, willowu_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, willowu_dip9 },
    { "Allow Continue",                2, 0x40, 2, willowu_dip10 },
    { "Game Mode",                     2, 0x80, 2, willowu_dip11 }
};

/* ===========================================================================================
 * Willow (USA Old Ver.) - MAME / FB Alpha set "willowuo".
 *   MAME cps1.cpp   : ROM_START( willowuo ), cps1_10MHz, INPUT_PORTS_START( willow ), ROT0
 *   MAME cps1_v.cpp : {"willowuo", CPS_B_03, mapper_WL24B}
 *   FB Alpha 2012   : driver "willowo" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_03/mapper_WL24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t willowuo_roms[] = {
    { "wlu_30.11f",  0x020000UL, 0xd604dbb1UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "wlu_35.11h",  0x020000UL, 0xdaee72feUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "wlu_31.12f",  0x020000UL, 0x0eb48a83UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "wlu_36.12h",  0x020000UL, 0x36100209UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "wlm-32.8h",   0x080000UL, 0xdfd9f643UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "wlm-7.7a",    0x080000UL, 0xafa74b73UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "wlm-5.9a",    0x080000UL, 0x12a0dc0bUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "wlm-3.3a",    0x080000UL, 0xc6f2abceUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "wlm-1.5a",    0x080000UL, 0x4aa4c6d3UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "wl_24.7d",    0x020000UL, 0x6f0adee5UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200000UL },
    { "wl_14.7c",    0x020000UL, 0x9cf3027dUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200000UL },
    { "wl_26.9d",    0x020000UL, 0xf09c8ecfUL, ZZC_RK_GFX_B,         2, 0, 0, 0x200000UL },
    { "wl_16.9c",    0x020000UL, 0xe35407aaUL, ZZC_RK_GFX_B,         3, 0, 0, 0x200000UL },
    { "wl_20.3d",    0x020000UL, 0x84992350UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200004UL },
    { "wl_10.3c",    0x020000UL, 0xb87b5a36UL, ZZC_RK_GFX_B,         1, 0, 0, 0x200004UL },
    { "wl_22.5d",    0x020000UL, 0xfd3f89f0UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200004UL },
    { "wl_12.5c",    0x020000UL, 0x7da49d69UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200004UL },
    { "wl_09.12b",   0x010000UL, 0xf6b3d060UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "wl_18.11c",   0x020000UL, 0xbde23d4dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "wl_19.12c",   0x020000UL, 0x683898f5UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t willowuo_dip0[] = { { 0x01, "4 coins 1 credit" }, { 0x02, "3 coins 1 credit" }, { 0x03, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" } };
static const zzc_dip_choice_t willowuo_dip1[] = { { 0x08, "4 coins 1 credit" }, { 0x10, "3 coins 1 credit" }, { 0x18, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" } };
static const zzc_dip_choice_t willowuo_dip2[] = { { 0xc0, "Upright 1 Player" }, { 0x80, "Upright 2 Players" }, { 0x00, "Cocktail" } };
static const zzc_dip_choice_t willowuo_dip3[] = { { 0x04, "1 (Easiest)" }, { 0x05, "2" }, { 0x06, "3" }, { 0x07, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t willowuo_dip4[] = { { 0x10, "Slow" }, { 0x18, "Normal" }, { 0x08, "Fast" }, { 0x00, "Very Fast" } };
static const zzc_dip_choice_t willowuo_dip5[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t willowuo_dip6[] = { { 0x02, "1" }, { 0x03, "2" }, { 0x01, "3" }, { 0x00, "4" } };
static const zzc_dip_choice_t willowuo_dip7[] = { { 0x00, "2" }, { 0x0c, "3" }, { 0x08, "4" }, { 0x04, "5" } };
static const zzc_dip_choice_t willowuo_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t willowuo_dip9[] = { { 0x00, "Off" }, { 0x20, "On" } };
static const zzc_dip_choice_t willowuo_dip10[] = { { 0x00, "No" }, { 0x40, "Yes" } };
static const zzc_dip_choice_t willowuo_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t willowuo_dips[] = {
    { "Coin A",                        0, 0x07, 8, willowuo_dip0 },
    { "Coin B",                        0, 0x38, 8, willowuo_dip1 },
    { "Cabinet",                       0, 0xc0, 3, willowuo_dip2 },
    { "Difficulty",                    1, 0x07, 8, willowuo_dip3 },
    { "Nando Speed",                   1, 0x18, 4, willowuo_dip4 },
    { "Stage Magic Continue",          1, 0x80, 2, willowuo_dip5 },
    { "Lives",                         2, 0x03, 4, willowuo_dip6 },
    { "Vitality",                      2, 0x0c, 4, willowuo_dip7 },
    { "Flip Screen",                   2, 0x10, 2, willowuo_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, willowuo_dip9 },
    { "Allow Continue",                2, 0x40, 2, willowuo_dip10 },
    { "Game Mode",                     2, 0x80, 2, willowuo_dip11 }
};

/* ===========================================================================================
 * Willow (Japan) - MAME / FB Alpha set "willowj".
 *   MAME cps1.cpp   : ROM_START( willowj ), cps1_10MHz, INPUT_PORTS_START( willow ), ROT0
 *   MAME cps1_v.cpp : {"willowj", CPS_B_03, mapper_WL24B}
 *   FB Alpha 2012   : driver "willowj" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_03/mapper_WL24B
 *   Mapper: mapper_WL22B (MAME) = mapper_WL24B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t willowj_roms[] = {
    { "wl_36.12f",   0x020000UL, 0x2b0d7cbcUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "wl_42.12h",   0x020000UL, 0x1ac39615UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "wl_37.13f",   0x020000UL, 0x30a717faUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "wl_43.13h",   0x020000UL, 0xd0dddc9eUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "wl_34.10f",   0x020000UL, 0x23a84f7aUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "wl_40.10h",   0x020000UL, 0xc7a0ed21UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "wl_35.11f",   0x020000UL, 0x5eff7951UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "wl_41.11h",   0x020000UL, 0x8d6477a3UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "wl_09.4b",    0x020000UL, 0x05aa71b4UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "wl_01.4a",    0x020000UL, 0x08c2df12UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "wl_13.9b",    0x020000UL, 0x1f7c87cdUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "wl_05.9a",    0x020000UL, 0xf5254bf2UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "wl_24.5e",    0x020000UL, 0xd9d73ba1UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "wl_17.5c",    0x020000UL, 0xa652f30cUL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "wl_38.8h",    0x020000UL, 0xf6f9111bUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "wl_32.8f",    0x020000UL, 0x10f64027UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "wl_10.5b",    0x020000UL, 0xdbba0a3fUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "wl_02.5a",    0x020000UL, 0x86fba7a5UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "wl_14.10b",   0x020000UL, 0x7d5798b2UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "wl_06.10a",   0x020000UL, 0x1f052948UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "wl_25.7e",    0x020000UL, 0x857d17d2UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "wl_18.7c",    0x020000UL, 0x316c7fbcUL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "wl_39.9h",    0x020000UL, 0xe6fce9b0UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "wl_33.9f",    0x020000UL, 0xa15d5517UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "wl_11.7b",    0x020000UL, 0x6f0adee5UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200000UL },
    { "wl_03.7a",    0x020000UL, 0x9cf3027dUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200000UL },
    { "wl_15.11b",   0x020000UL, 0xf09c8ecfUL, ZZC_RK_GFX_B,         2, 0, 0, 0x200000UL },
    { "wl_07.11a",   0x020000UL, 0xe35407aaUL, ZZC_RK_GFX_B,         3, 0, 0, 0x200000UL },
    { "wl_26.8e",    0x020000UL, 0x84992350UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200004UL },
    { "wl_19.8c",    0x020000UL, 0xb87b5a36UL, ZZC_RK_GFX_B,         1, 0, 0, 0x200004UL },
    { "wl_28.10e",   0x020000UL, 0xfd3f89f0UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200004UL },
    { "wl_21.10c",   0x020000UL, 0x7da49d69UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200004UL },
    { "wl_23.13c",   0x010000UL, 0xf6b3d060UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "wl_30.12e",   0x020000UL, 0xbde23d4dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "wl_31.13e",   0x020000UL, 0x683898f5UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t willowj_dip0[] = { { 0x01, "4 coins 1 credit" }, { 0x02, "3 coins 1 credit" }, { 0x03, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" } };
static const zzc_dip_choice_t willowj_dip1[] = { { 0x08, "4 coins 1 credit" }, { 0x10, "3 coins 1 credit" }, { 0x18, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" } };
static const zzc_dip_choice_t willowj_dip2[] = { { 0xc0, "Upright 1 Player" }, { 0x80, "Upright 2 Players" }, { 0x00, "Cocktail" } };
static const zzc_dip_choice_t willowj_dip3[] = { { 0x04, "1 (Easiest)" }, { 0x05, "2" }, { 0x06, "3" }, { 0x07, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t willowj_dip4[] = { { 0x10, "Slow" }, { 0x18, "Normal" }, { 0x08, "Fast" }, { 0x00, "Very Fast" } };
static const zzc_dip_choice_t willowj_dip5[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t willowj_dip6[] = { { 0x02, "1" }, { 0x03, "2" }, { 0x01, "3" }, { 0x00, "4" } };
static const zzc_dip_choice_t willowj_dip7[] = { { 0x00, "2" }, { 0x0c, "3" }, { 0x08, "4" }, { 0x04, "5" } };
static const zzc_dip_choice_t willowj_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t willowj_dip9[] = { { 0x00, "Off" }, { 0x20, "On" } };
static const zzc_dip_choice_t willowj_dip10[] = { { 0x00, "No" }, { 0x40, "Yes" } };
static const zzc_dip_choice_t willowj_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t willowj_dips[] = {
    { "Coin A",                        0, 0x07, 8, willowj_dip0 },
    { "Coin B",                        0, 0x38, 8, willowj_dip1 },
    { "Cabinet",                       0, 0xc0, 3, willowj_dip2 },
    { "Difficulty",                    1, 0x07, 8, willowj_dip3 },
    { "Nando Speed",                   1, 0x18, 4, willowj_dip4 },
    { "Stage Magic Continue",          1, 0x80, 2, willowj_dip5 },
    { "Lives",                         2, 0x03, 4, willowj_dip6 },
    { "Vitality",                      2, 0x0c, 4, willowj_dip7 },
    { "Flip Screen",                   2, 0x10, 2, willowj_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, willowj_dip9 },
    { "Allow Continue",                2, 0x40, 2, willowj_dip10 },
    { "Game Mode",                     2, 0x80, 2, willowj_dip11 }
};

/* ===========================================================================================
 * Area 88 (Japan) - MAME / FB Alpha set "area88".
 *   MAME cps1.cpp   : ROM_START( area88 ), cps1_10MHz, INPUT_PORTS_START( unsquad ), ROT0
 *   MAME cps1_v.cpp : {"area88", CPS_B_11, mapper_AR22B}
 *   FB Alpha 2012   : driver "area88" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_11/mapper_AR22B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t area88_roms[] = {
    { "ar_36.12f",   0x020000UL, 0x65030392UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "ar_42.12h",   0x020000UL, 0xc48170deUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "ar_37.13f",   0x020000UL, 0x33e9694bUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "ar_43.13h",   0x020000UL, 0x7cc8fb9eUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ar_34.10f",   0x020000UL, 0xf6e80386UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "ar_40.10h",   0x020000UL, 0xbe36c145UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "ar_35.11f",   0x020000UL, 0x86d98ff3UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "ar_41.11h",   0x020000UL, 0x758893d3UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "ar_09.4b",    0x020000UL, 0xdb9376f8UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "ar_01.4a",    0x020000UL, 0x392151b4UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "ar_13.9b",    0x020000UL, 0x81436481UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "ar_05.9a",    0x020000UL, 0xe246ed9fUL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "ar_24.5e",    0x020000UL, 0x9cd6e2a3UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "ar_17.5c",    0x020000UL, 0x0b8e0df4UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "ar_38.8h",    0x020000UL, 0x8b9e75b9UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "ar_32.8f",    0x020000UL, 0xdb6acdcfUL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "ar_10.5b",    0x020000UL, 0x4219b622UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "ar_02.5a",    0x020000UL, 0xbac5dec5UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "ar_14.10b",   0x020000UL, 0xe6bae179UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "ar_06.10a",   0x020000UL, 0xc8f04223UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "ar_25.7e",    0x020000UL, 0x15ccf981UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "ar_18.7c",    0x020000UL, 0x9336db6aUL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "ar_39.9h",    0x020000UL, 0x9b8e1363UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "ar_33.9f",    0x020000UL, 0x3968f4b5UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "ar_23.13c",   0x010000UL, 0xf3dd1367UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ar_30.12e",   0x020000UL, 0x584b43a9UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL }
};
static const zzc_dip_choice_t area88_dip0[] = { { 0x01, "4 coins 1 credit" }, { 0x02, "3 coins 1 credit" }, { 0x03, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" } };
static const zzc_dip_choice_t area88_dip1[] = { { 0x08, "4 coins 1 credit" }, { 0x10, "3 coins 1 credit" }, { 0x18, "2 coins 1 credit" }, { 0x00, "2 Coins/1 Credit (1 to continue)" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" } };
static const zzc_dip_choice_t area88_dip2[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t area88_dip3[] = { { 0x10, "Small" }, { 0x18, "Normal" }, { 0x08, "Big" }, { 0x00, "Biggest" } };
static const zzc_dip_choice_t area88_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t area88_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t area88_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t area88_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t area88_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t area88_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t area88_dips[] = {
    { "Coin A",                        0, 0x07, 8, area88_dip0 },
    { "Coin B",                        0, 0x38, 8, area88_dip1 },
    { "Difficulty",                    1, 0x07, 8, area88_dip2 },
    { "Damage",                        1, 0x18, 4, area88_dip3 },
    { "Free Play",                     2, 0x04, 2, area88_dip4 },
    { "Freeze",                        2, 0x08, 2, area88_dip5 },
    { "Flip Screen",                   2, 0x10, 2, area88_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, area88_dip7 },
    { "Allow Continue",                2, 0x40, 2, area88_dip8 },
    { "Game Mode",                     2, 0x80, 2, area88_dip9 }
};

/* ===========================================================================================
 * Final Fight (World, set 2) - MAME / FB Alpha set "ffighta".
 *   MAME cps1.cpp   : ROM_START( ffighta ), cps1_10MHz, INPUT_PORTS_START( ffight ), ROT0
 *   MAME cps1_v.cpp : {"ffighta", CPS_B_04, mapper_S224B}
 *   FB Alpha 2012   : driver "ffighta" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_04/mapper_S224B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t ffighta_roms[] = {
    { "ffe_30.11f",  0x020000UL, 0x2347bf51UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "ffe_35.11h",  0x020000UL, 0x5f694eccUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "ffe_31.12f",  0x020000UL, 0x6dc6b792UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "ffe_36.12h",  0x020000UL, 0xb36a0b99UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ff-32m.8h",   0x080000UL, 0xc747696eUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ff-5m.7a",    0x080000UL, 0x9c284108UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ff-7m.9a",    0x080000UL, 0xa7584dfbUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ff-1m.3a",    0x080000UL, 0x0b605e44UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ff-3m.5a",    0x080000UL, 0x52291cd2UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ffe_23.12b",  0x010000UL, 0xb8367eb5UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ff_18.11c",   0x020000UL, 0x375c66e7UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ff_19.12c",   0x020000UL, 0x1ef137f9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t ffighta_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffighta_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffighta_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffighta_dip3[] = { { 0x07, "Easiest" }, { 0x06, "Easier" }, { 0x05, "Easy" }, { 0x04, "Normal" }, { 0x03, "Medium" }, { 0x02, "Hard" }, { 0x01, "Harder" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffighta_dip4[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffighta_dip5[] = { { 0x60, "100k" }, { 0x40, "200k" }, { 0x20, "100k and every 200k" }, { 0x00, "None" } };
static const zzc_dip_choice_t ffighta_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t ffighta_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffighta_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffighta_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffighta_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffighta_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t ffighta_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t ffighta_dips[] = {
    { "Coin A",                        0, 0x07, 8, ffighta_dip0 },
    { "Coin B",                        0, 0x38, 8, ffighta_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, ffighta_dip2 },
    { "Difficulty Level 1",            1, 0x07, 8, ffighta_dip3 },
    { "Difficulty Level 2",            1, 0x18, 4, ffighta_dip4 },
    { "Bonus Life",                    1, 0x60, 4, ffighta_dip5 },
    { "Lives",                         2, 0x03, 4, ffighta_dip6 },
    { "Free Play",                     2, 0x04, 2, ffighta_dip7 },
    { "Freeze",                        2, 0x08, 2, ffighta_dip8 },
    { "Flip Screen",                   2, 0x10, 2, ffighta_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, ffighta_dip10 },
    { "Allow Continue",                2, 0x40, 2, ffighta_dip11 },
    { "Game Mode",                     2, 0x80, 2, ffighta_dip12 }
};

/* ===========================================================================================
 * Final Fight (USA, set 1) - MAME / FB Alpha set "ffightu".
 *   MAME cps1.cpp   : ROM_START( ffightu ), cps1_10MHz, INPUT_PORTS_START( ffight ), ROT0
 *   MAME cps1_v.cpp : {"ffightu", CPS_B_04, mapper_S224B}
 *   FB Alpha 2012   : driver "ffightu" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_04/mapper_S224B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t ffightu_roms[] = {
    { "ff_36.11f",   0x020000UL, 0xf9a5ce83UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "ff_42.11h",   0x020000UL, 0x65f11215UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "ff_37.12f",   0x020000UL, 0xe1033784UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "ffu_43.12h",  0x020000UL, 0x4ca65947UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ff-32m.8h",   0x080000UL, 0xc747696eUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ff-5m.7a",    0x080000UL, 0x9c284108UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ff-7m.9a",    0x080000UL, 0xa7584dfbUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ff-1m.3a",    0x080000UL, 0x0b605e44UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ff-3m.5a",    0x080000UL, 0x52291cd2UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ff_09.12b",   0x010000UL, 0xb8367eb5UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ff_18.11c",   0x020000UL, 0x375c66e7UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ff_19.12c",   0x020000UL, 0x1ef137f9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t ffightu_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightu_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightu_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightu_dip3[] = { { 0x07, "Easiest" }, { 0x06, "Easier" }, { 0x05, "Easy" }, { 0x04, "Normal" }, { 0x03, "Medium" }, { 0x02, "Hard" }, { 0x01, "Harder" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightu_dip4[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightu_dip5[] = { { 0x60, "100k" }, { 0x40, "200k" }, { 0x20, "100k and every 200k" }, { 0x00, "None" } };
static const zzc_dip_choice_t ffightu_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t ffightu_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightu_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightu_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightu_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightu_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t ffightu_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t ffightu_dips[] = {
    { "Coin A",                        0, 0x07, 8, ffightu_dip0 },
    { "Coin B",                        0, 0x38, 8, ffightu_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, ffightu_dip2 },
    { "Difficulty Level 1",            1, 0x07, 8, ffightu_dip3 },
    { "Difficulty Level 2",            1, 0x18, 4, ffightu_dip4 },
    { "Bonus Life",                    1, 0x60, 4, ffightu_dip5 },
    { "Lives",                         2, 0x03, 4, ffightu_dip6 },
    { "Free Play",                     2, 0x04, 2, ffightu_dip7 },
    { "Freeze",                        2, 0x08, 2, ffightu_dip8 },
    { "Flip Screen",                   2, 0x10, 2, ffightu_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, ffightu_dip10 },
    { "Allow Continue",                2, 0x40, 2, ffightu_dip11 },
    { "Game Mode",                     2, 0x80, 2, ffightu_dip12 }
};

/* ===========================================================================================
 * Final Fight (USA, set 2) - MAME / FB Alpha set "ffightu1".
 *   MAME cps1.cpp   : ROM_START( ffightu1 ), cps1_10MHz, INPUT_PORTS_START( ffight ), ROT0
 *   MAME cps1_v.cpp : {"ffightu1", CPS_B_04, mapper_S224B}
 *   FB Alpha 2012   : driver "ffightu1" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_04/mapper_S224B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t ffightu1_roms[] = {
    { "ff_36.11f",   0x020000UL, 0xf9a5ce83UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "ff_42.11h",   0x020000UL, 0x65f11215UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "ff_37.12f",   0x020000UL, 0xe1033784UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "ffu_43.12h",  0x020000UL, 0x4ca65947UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ff_34.9f",    0x020000UL, 0x0c8dc3fcUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "ff_40.9h",    0x020000UL, 0x8075bab9UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "ff_35.10f",   0x020000UL, 0x4a934121UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "ff_41.10h",   0x020000UL, 0x2af68154UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "ff-5m.7a",    0x080000UL, 0x9c284108UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ff-7m.9a",    0x080000UL, 0xa7584dfbUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ff-1m.3a",    0x080000UL, 0x0b605e44UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ff-3m.5a",    0x080000UL, 0x52291cd2UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ff_09.12b",   0x010000UL, 0xb8367eb5UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ff_18.11c",   0x020000UL, 0x375c66e7UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ff_19.12c",   0x020000UL, 0x1ef137f9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t ffightu1_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightu1_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightu1_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightu1_dip3[] = { { 0x07, "Easiest" }, { 0x06, "Easier" }, { 0x05, "Easy" }, { 0x04, "Normal" }, { 0x03, "Medium" }, { 0x02, "Hard" }, { 0x01, "Harder" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightu1_dip4[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightu1_dip5[] = { { 0x60, "100k" }, { 0x40, "200k" }, { 0x20, "100k and every 200k" }, { 0x00, "None" } };
static const zzc_dip_choice_t ffightu1_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t ffightu1_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightu1_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightu1_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightu1_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightu1_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t ffightu1_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t ffightu1_dips[] = {
    { "Coin A",                        0, 0x07, 8, ffightu1_dip0 },
    { "Coin B",                        0, 0x38, 8, ffightu1_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, ffightu1_dip2 },
    { "Difficulty Level 1",            1, 0x07, 8, ffightu1_dip3 },
    { "Difficulty Level 2",            1, 0x18, 4, ffightu1_dip4 },
    { "Bonus Life",                    1, 0x60, 4, ffightu1_dip5 },
    { "Lives",                         2, 0x03, 4, ffightu1_dip6 },
    { "Free Play",                     2, 0x04, 2, ffightu1_dip7 },
    { "Freeze",                        2, 0x08, 2, ffightu1_dip8 },
    { "Flip Screen",                   2, 0x10, 2, ffightu1_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, ffightu1_dip10 },
    { "Allow Continue",                2, 0x40, 2, ffightu1_dip11 },
    { "Game Mode",                     2, 0x80, 2, ffightu1_dip12 }
};

/* ===========================================================================================
 * Final Fight (USA 900112) - MAME / FB Alpha set "ffightua".
 *   MAME cps1.cpp   : ROM_START( ffightua ), cps1_10MHz, INPUT_PORTS_START( ffight ), ROT0
 *   MAME cps1_v.cpp : {"ffightua", CPS_B_01, mapper_S224B}
 *   FB Alpha 2012   : driver "ffightua" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_01/mapper_S224B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t ffightua_roms[] = {
    { "ffu_36.11f",  0x020000UL, 0xe2a48af9UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "ffu_42.11h",  0x020000UL, 0xf4bb480eUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "ffu_37.12f",  0x020000UL, 0xc371c667UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "ffu_43.12h",  0x020000UL, 0x2f5771f9UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ff-32m.8h",   0x080000UL, 0xc747696eUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ff-5m.7a",    0x080000UL, 0x9c284108UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ff-7m.9a",    0x080000UL, 0xa7584dfbUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ff-1m.3a",    0x080000UL, 0x0b605e44UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ff-3m.5a",    0x080000UL, 0x52291cd2UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ff_09.12b",   0x010000UL, 0xb8367eb5UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ff_18.11c",   0x020000UL, 0x375c66e7UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ff_19.12c",   0x020000UL, 0x1ef137f9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t ffightua_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightua_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightua_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightua_dip3[] = { { 0x07, "Easiest" }, { 0x06, "Easier" }, { 0x05, "Easy" }, { 0x04, "Normal" }, { 0x03, "Medium" }, { 0x02, "Hard" }, { 0x01, "Harder" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightua_dip4[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightua_dip5[] = { { 0x60, "100k" }, { 0x40, "200k" }, { 0x20, "100k and every 200k" }, { 0x00, "None" } };
static const zzc_dip_choice_t ffightua_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t ffightua_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightua_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightua_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightua_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightua_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t ffightua_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t ffightua_dips[] = {
    { "Coin A",                        0, 0x07, 8, ffightua_dip0 },
    { "Coin B",                        0, 0x38, 8, ffightua_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, ffightua_dip2 },
    { "Difficulty Level 1",            1, 0x07, 8, ffightua_dip3 },
    { "Difficulty Level 2",            1, 0x18, 4, ffightua_dip4 },
    { "Bonus Life",                    1, 0x60, 4, ffightua_dip5 },
    { "Lives",                         2, 0x03, 4, ffightua_dip6 },
    { "Free Play",                     2, 0x04, 2, ffightua_dip7 },
    { "Freeze",                        2, 0x08, 2, ffightua_dip8 },
    { "Flip Screen",                   2, 0x10, 2, ffightua_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, ffightua_dip10 },
    { "Allow Continue",                2, 0x40, 2, ffightua_dip11 },
    { "Game Mode",                     2, 0x80, 2, ffightua_dip12 }
};

/* ===========================================================================================
 * Final Fight (USA 900424) - MAME / FB Alpha set "ffightub".
 *   MAME cps1.cpp   : ROM_START( ffightub ), cps1_10MHz, INPUT_PORTS_START( ffight ), ROT0
 *   MAME cps1_v.cpp : {"ffightub", CPS_B_03, mapper_S224B}
 *   FB Alpha 2012   : driver "ffightub" is another revision (other ROMs): driver "ffightub", init DrvInit, ConfigTable CPS_B_05/mapper_S224B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t ffightub_roms[] = {
    { "ffu_30_3.11f", 0x020000UL, 0xe619eb30UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "ffu_35_3.11h", 0x020000UL, 0xbca85263UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "ffu_31_3.12f", 0x020000UL, 0x59abd207UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "ffu_36_3.12h", 0x020000UL, 0xdf46ece8UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ff-32m.8h",   0x080000UL, 0xc747696eUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ff-5m.7a",    0x080000UL, 0x9c284108UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ff-7m.9a",    0x080000UL, 0xa7584dfbUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ff-1m.3a",    0x080000UL, 0x0b605e44UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ff-3m.5a",    0x080000UL, 0x52291cd2UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ff_09.12b",   0x010000UL, 0xb8367eb5UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ff_18.11c",   0x020000UL, 0x375c66e7UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ff_19.12c",   0x020000UL, 0x1ef137f9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t ffightub_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightub_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightub_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightub_dip3[] = { { 0x07, "Easiest" }, { 0x06, "Easier" }, { 0x05, "Easy" }, { 0x04, "Normal" }, { 0x03, "Medium" }, { 0x02, "Hard" }, { 0x01, "Harder" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightub_dip4[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightub_dip5[] = { { 0x60, "100k" }, { 0x40, "200k" }, { 0x20, "100k and every 200k" }, { 0x00, "None" } };
static const zzc_dip_choice_t ffightub_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t ffightub_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightub_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightub_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightub_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightub_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t ffightub_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t ffightub_dips[] = {
    { "Coin A",                        0, 0x07, 8, ffightub_dip0 },
    { "Coin B",                        0, 0x38, 8, ffightub_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, ffightub_dip2 },
    { "Difficulty Level 1",            1, 0x07, 8, ffightub_dip3 },
    { "Difficulty Level 2",            1, 0x18, 4, ffightub_dip4 },
    { "Bonus Life",                    1, 0x60, 4, ffightub_dip5 },
    { "Lives",                         2, 0x03, 4, ffightub_dip6 },
    { "Free Play",                     2, 0x04, 2, ffightub_dip7 },
    { "Freeze",                        2, 0x08, 2, ffightub_dip8 },
    { "Flip Screen",                   2, 0x10, 2, ffightub_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, ffightub_dip10 },
    { "Allow Continue",                2, 0x40, 2, ffightub_dip11 },
    { "Game Mode",                     2, 0x80, 2, ffightub_dip12 }
};

/* ===========================================================================================
 * Final Fight (USA 900613) - MAME / FB Alpha set "ffightuc".
 *   MAME cps1.cpp   : ROM_START( ffightuc ), cps1_10MHz, INPUT_PORTS_START( ffight ), ROT0
 *   MAME cps1_v.cpp : {"ffightuc", CPS_B_05, mapper_S224B}
 *   FB Alpha 2012   : driver "ffightub" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_05/mapper_S224B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t ffightuc_roms[] = {
    { "ffu_30.11f",  0x020000UL, 0xed988977UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "ffu_35.11h",  0x020000UL, 0x07bf1c21UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "ffu_31.12f",  0x020000UL, 0xdba5a476UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "ffu_36.12h",  0x020000UL, 0x4d89f542UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ff-32m.8h",   0x080000UL, 0xc747696eUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ff-5m.7a",    0x080000UL, 0x9c284108UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ff-7m.9a",    0x080000UL, 0xa7584dfbUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ff-1m.3a",    0x080000UL, 0x0b605e44UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ff-3m.5a",    0x080000UL, 0x52291cd2UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ff_23.12b",   0x010000UL, 0xb8367eb5UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ff_18.11c",   0x020000UL, 0x375c66e7UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ff_19.12c",   0x020000UL, 0x1ef137f9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t ffightuc_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightuc_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightuc_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightuc_dip3[] = { { 0x07, "Easiest" }, { 0x06, "Easier" }, { 0x05, "Easy" }, { 0x04, "Normal" }, { 0x03, "Medium" }, { 0x02, "Hard" }, { 0x01, "Harder" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightuc_dip4[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightuc_dip5[] = { { 0x60, "100k" }, { 0x40, "200k" }, { 0x20, "100k and every 200k" }, { 0x00, "None" } };
static const zzc_dip_choice_t ffightuc_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t ffightuc_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightuc_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightuc_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightuc_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightuc_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t ffightuc_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t ffightuc_dips[] = {
    { "Coin A",                        0, 0x07, 8, ffightuc_dip0 },
    { "Coin B",                        0, 0x38, 8, ffightuc_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, ffightuc_dip2 },
    { "Difficulty Level 1",            1, 0x07, 8, ffightuc_dip3 },
    { "Difficulty Level 2",            1, 0x18, 4, ffightuc_dip4 },
    { "Bonus Life",                    1, 0x60, 4, ffightuc_dip5 },
    { "Lives",                         2, 0x03, 4, ffightuc_dip6 },
    { "Free Play",                     2, 0x04, 2, ffightuc_dip7 },
    { "Freeze",                        2, 0x08, 2, ffightuc_dip8 },
    { "Flip Screen",                   2, 0x10, 2, ffightuc_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, ffightuc_dip10 },
    { "Allow Continue",                2, 0x40, 2, ffightuc_dip11 },
    { "Game Mode",                     2, 0x80, 2, ffightuc_dip12 }
};

/* ===========================================================================================
 * Final Fight (Japan) - MAME / FB Alpha set "ffightj".
 *   MAME cps1.cpp   : ROM_START( ffightj ), cps1_10MHz, INPUT_PORTS_START( ffight ), ROT0
 *   MAME cps1_v.cpp : {"ffightj", CPS_B_04, mapper_S224B}
 *   FB Alpha 2012   : driver "ffightj" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_04/mapper_S224B
 *   Mapper: mapper_S222B (MAME) = mapper_S224B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t ffightj_roms[] = {
    { "ff36.bin",    0x020000UL, 0xf9a5ce83UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "ff42.bin",    0x020000UL, 0x65f11215UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "ff37.bin",    0x020000UL, 0xe1033784UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "ff43.bin",    0x020000UL, 0xb6dee1c3UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ffj_34.10f",  0x020000UL, 0x0c8dc3fcUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "ffj_40.10h",  0x020000UL, 0x8075bab9UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "ffj_35.11f",  0x020000UL, 0x4a934121UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "ffj_41.11h",  0x020000UL, 0x2af68154UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "ffj_09.4b",   0x020000UL, 0x5b116d0dUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "ffj_01.4a",   0x020000UL, 0x815b1797UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "ffj_13.9b",   0x020000UL, 0x8721a7daUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "ffj_05.9a",   0x020000UL, 0xd0fcd4b5UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "ffj_24.5e",   0x020000UL, 0xa1ab607aUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "ffj_17.5c",   0x020000UL, 0x2dc18cf4UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "ffj_38.8h",   0x020000UL, 0x6535a57fUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "ffj_32.8f",   0x020000UL, 0xc8bc4a57UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "ffj_10.5b",   0x020000UL, 0x624a924aUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "ffj_02.5a",   0x020000UL, 0x5d91f694UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "ffj_14.10b",  0x020000UL, 0x0a2e9101UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "ffj_06.10a",  0x020000UL, 0x1c18f042UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "ffj_25.7e",   0x020000UL, 0x6e8181eaUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "ffj_18.7c",   0x020000UL, 0xb19ede59UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "ffj_39.9h",   0x020000UL, 0x9416b477UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "ffj_33.9f",   0x020000UL, 0x7369fa07UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "ff_23.bin",   0x010000UL, 0xb8367eb5UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ffj_30.bin",  0x020000UL, 0x375c66e7UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ffj_31.bin",  0x020000UL, 0x1ef137f9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t ffightj_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightj_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightj_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj_dip3[] = { { 0x07, "Easiest" }, { 0x06, "Easier" }, { 0x05, "Easy" }, { 0x04, "Normal" }, { 0x03, "Medium" }, { 0x02, "Hard" }, { 0x01, "Harder" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightj_dip4[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightj_dip5[] = { { 0x60, "100k" }, { 0x40, "200k" }, { 0x20, "100k and every 200k" }, { 0x00, "None" } };
static const zzc_dip_choice_t ffightj_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t ffightj_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t ffightj_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t ffightj_dips[] = {
    { "Coin A",                        0, 0x07, 8, ffightj_dip0 },
    { "Coin B",                        0, 0x38, 8, ffightj_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, ffightj_dip2 },
    { "Difficulty Level 1",            1, 0x07, 8, ffightj_dip3 },
    { "Difficulty Level 2",            1, 0x18, 4, ffightj_dip4 },
    { "Bonus Life",                    1, 0x60, 4, ffightj_dip5 },
    { "Lives",                         2, 0x03, 4, ffightj_dip6 },
    { "Free Play",                     2, 0x04, 2, ffightj_dip7 },
    { "Freeze",                        2, 0x08, 2, ffightj_dip8 },
    { "Flip Screen",                   2, 0x10, 2, ffightj_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, ffightj_dip10 },
    { "Allow Continue",                2, 0x40, 2, ffightj_dip11 },
    { "Game Mode",                     2, 0x80, 2, ffightj_dip12 }
};

/* ===========================================================================================
 * Final Fight (Japan 900112) - MAME / FB Alpha set "ffightj1".
 *   MAME cps1.cpp   : ROM_START( ffightj1 ), cps1_10MHz, INPUT_PORTS_START( ffight ), ROT0
 *   MAME cps1_v.cpp : {"ffightj1", CPS_B_01, mapper_S224B}
 *   FB Alpha 2012   : driver "ffightj1" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_01/mapper_S224B
 *   Mapper: mapper_S222B (MAME) = mapper_S224B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t ffightj1_roms[] = {
    { "ffj_36.12f",  0x020000UL, 0xe2a48af9UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "ffj_42.12h",  0x020000UL, 0xf4bb480eUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "ffj_37.13f",  0x020000UL, 0xc371c667UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "ffj_43.13h",  0x020000UL, 0x6f81f194UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ffj_34.10f",  0x020000UL, 0x0c8dc3fcUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "ffj_40.10h",  0x020000UL, 0x8075bab9UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "ffj_35.11f",  0x020000UL, 0x4a934121UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "ffj_41.11h",  0x020000UL, 0x2af68154UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "ffj_09.4b",   0x020000UL, 0x5b116d0dUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "ffj_01.4a",   0x020000UL, 0x815b1797UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "ffj_13.9b",   0x020000UL, 0x8721a7daUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "ffj_05.9a",   0x020000UL, 0xd0fcd4b5UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "ffj_24.5e",   0x020000UL, 0xa1ab607aUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "ffj_17.5c",   0x020000UL, 0x2dc18cf4UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "ffj_38.8h",   0x020000UL, 0x6535a57fUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "ffj_32.8f",   0x020000UL, 0xc8bc4a57UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "ffj_10.5b",   0x020000UL, 0x624a924aUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "ffj_02.5a",   0x020000UL, 0x5d91f694UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "ffj_14.10b",  0x020000UL, 0x0a2e9101UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "ffj_06.10a",  0x020000UL, 0x1c18f042UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "ffj_25.7e",   0x020000UL, 0x6e8181eaUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "ffj_18.7c",   0x020000UL, 0xb19ede59UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "ffj_39.9h",   0x020000UL, 0x9416b477UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "ffj_33.9f",   0x020000UL, 0x7369fa07UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "ff_23.13b",   0x010000UL, 0xb8367eb5UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ffj_30.12c",  0x020000UL, 0x375c66e7UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ffj_31.13c",  0x020000UL, 0x1ef137f9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t ffightj1_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightj1_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightj1_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj1_dip3[] = { { 0x07, "Easiest" }, { 0x06, "Easier" }, { 0x05, "Easy" }, { 0x04, "Normal" }, { 0x03, "Medium" }, { 0x02, "Hard" }, { 0x01, "Harder" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightj1_dip4[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightj1_dip5[] = { { 0x60, "100k" }, { 0x40, "200k" }, { 0x20, "100k and every 200k" }, { 0x00, "None" } };
static const zzc_dip_choice_t ffightj1_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t ffightj1_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj1_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj1_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj1_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj1_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t ffightj1_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t ffightj1_dips[] = {
    { "Coin A",                        0, 0x07, 8, ffightj1_dip0 },
    { "Coin B",                        0, 0x38, 8, ffightj1_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, ffightj1_dip2 },
    { "Difficulty Level 1",            1, 0x07, 8, ffightj1_dip3 },
    { "Difficulty Level 2",            1, 0x18, 4, ffightj1_dip4 },
    { "Bonus Life",                    1, 0x60, 4, ffightj1_dip5 },
    { "Lives",                         2, 0x03, 4, ffightj1_dip6 },
    { "Free Play",                     2, 0x04, 2, ffightj1_dip7 },
    { "Freeze",                        2, 0x08, 2, ffightj1_dip8 },
    { "Flip Screen",                   2, 0x10, 2, ffightj1_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, ffightj1_dip10 },
    { "Allow Continue",                2, 0x40, 2, ffightj1_dip11 },
    { "Game Mode",                     2, 0x80, 2, ffightj1_dip12 }
};

/* ===========================================================================================
 * Final Fight (Japan 900305) - MAME / FB Alpha set "ffightj2".
 *   MAME cps1.cpp   : ROM_START( ffightj2 ), cps1_10MHz, INPUT_PORTS_START( ffight ), ROT0
 *   MAME cps1_v.cpp : {"ffightj2", CPS_B_02, mapper_S224B}
 *   FB Alpha 2012   : driver "ffightj2" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_02/mapper_S224B
 *   Mapper: mapper_S222B (MAME) = mapper_S224B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t ffightj2_roms[] = {
    { "ffj_36a.12f", 0x020000UL, 0x088ed1c9UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "ffj_42a.12h", 0x020000UL, 0xc4c491e6UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "ffj_37a.13f", 0x020000UL, 0x708557ffUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "ffj_43a.13h", 0x020000UL, 0xc004004aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ff_34.10f",   0x020000UL, 0x0c8dc3fcUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "ff_40.10h",   0x020000UL, 0x8075bab9UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "ff_35.11f",   0x020000UL, 0x4a934121UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "ff_41.11h",   0x020000UL, 0x2af68154UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "ff_09.4b",    0x020000UL, 0x5b116d0dUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "ff_01.4a",    0x020000UL, 0x815b1797UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "ff_13.9b",    0x020000UL, 0x8721a7daUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "ff_05.9a",    0x020000UL, 0xd0fcd4b5UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "ff_24.5e",    0x020000UL, 0xa1ab607aUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "ff_17.5c",    0x020000UL, 0x2dc18cf4UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "ff_38.8h",    0x020000UL, 0x6535a57fUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "ff_32.8f",    0x020000UL, 0xc8bc4a57UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "ff_10.5b",    0x020000UL, 0x624a924aUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "ff_02.5a",    0x020000UL, 0x5d91f694UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "ff_14.10b",   0x020000UL, 0x0a2e9101UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "ff_06.10a",   0x020000UL, 0x1c18f042UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "ff_25.7e",    0x020000UL, 0x6e8181eaUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "ff_18.7c",    0x020000UL, 0xb19ede59UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "ff_39.9h",    0x020000UL, 0x9416b477UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "ff_33.9f",    0x020000UL, 0x7369fa07UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "ff_23.13c",   0x010000UL, 0xb8367eb5UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ff_30.12e",   0x020000UL, 0x375c66e7UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ff_31.13e",   0x020000UL, 0x1ef137f9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t ffightj2_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightj2_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightj2_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj2_dip3[] = { { 0x07, "Easiest" }, { 0x06, "Easier" }, { 0x05, "Easy" }, { 0x04, "Normal" }, { 0x03, "Medium" }, { 0x02, "Hard" }, { 0x01, "Harder" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightj2_dip4[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightj2_dip5[] = { { 0x60, "100k" }, { 0x40, "200k" }, { 0x20, "100k and every 200k" }, { 0x00, "None" } };
static const zzc_dip_choice_t ffightj2_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t ffightj2_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj2_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj2_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj2_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj2_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t ffightj2_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t ffightj2_dips[] = {
    { "Coin A",                        0, 0x07, 8, ffightj2_dip0 },
    { "Coin B",                        0, 0x38, 8, ffightj2_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, ffightj2_dip2 },
    { "Difficulty Level 1",            1, 0x07, 8, ffightj2_dip3 },
    { "Difficulty Level 2",            1, 0x18, 4, ffightj2_dip4 },
    { "Bonus Life",                    1, 0x60, 4, ffightj2_dip5 },
    { "Lives",                         2, 0x03, 4, ffightj2_dip6 },
    { "Free Play",                     2, 0x04, 2, ffightj2_dip7 },
    { "Freeze",                        2, 0x08, 2, ffightj2_dip8 },
    { "Flip Screen",                   2, 0x10, 2, ffightj2_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, ffightj2_dip10 },
    { "Allow Continue",                2, 0x40, 2, ffightj2_dip11 },
    { "Game Mode",                     2, 0x80, 2, ffightj2_dip12 }
};

/* ===========================================================================================
 * Final Fight (Japan 900405) - MAME / FB Alpha set "ffightj3".
 *   MAME cps1.cpp   : ROM_START( ffightj3 ), cps1_10MHz, INPUT_PORTS_START( ffight ), ROT0
 *   MAME cps1_v.cpp : {"ffightj3", CPS_B_03, mapper_S224B}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "ffight" (init DrvInit), CPS-B and mapper from MAME
 *   Mapper: mapper_S222B (MAME) = mapper_S224B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t ffightj3_roms[] = {
    { "ffj_36.12f",  0x020000UL, 0xe619eb30UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "ffj_42.12h",  0x020000UL, 0xbca85263UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "ffj_37.13f",  0x020000UL, 0xa8127e4eUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "ffj_43.13h",  0x020000UL, 0x56ccd34aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ffj_34.10f",  0x020000UL, 0x0c8dc3fcUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "ffj_40.10h",  0x020000UL, 0x8075bab9UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "ffj_35.11f",  0x020000UL, 0x4a934121UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "ffj_41.11h",  0x020000UL, 0x2af68154UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "ff_09.4b",    0x020000UL, 0x5b116d0dUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "ff_01.4a",    0x020000UL, 0x815b1797UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "ff_13.9b",    0x020000UL, 0x8721a7daUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "ff_05.9a",    0x020000UL, 0xd0fcd4b5UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "ff_24.5e",    0x020000UL, 0xa1ab607aUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "ff_17.5c",    0x020000UL, 0x2dc18cf4UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "ff_38.8h",    0x020000UL, 0x6535a57fUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "ff_32.8f",    0x020000UL, 0xc8bc4a57UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "ff_10.5b",    0x020000UL, 0x624a924aUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "ff_02.5a",    0x020000UL, 0x5d91f694UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "ff_14.10b",   0x020000UL, 0x0a2e9101UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "ff_06.10a",   0x020000UL, 0x1c18f042UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "ff_25.7e",    0x020000UL, 0x6e8181eaUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "ff_18.7c",    0x020000UL, 0xb19ede59UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "ff_39.9h",    0x020000UL, 0x9416b477UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "ff_33.9f",    0x020000UL, 0x7369fa07UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "ff_23.13b",   0x010000UL, 0xb8367eb5UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ffj_30.12e",  0x020000UL, 0x375c66e7UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ffj_31.13e",  0x020000UL, 0x1ef137f9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t ffightj3_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightj3_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightj3_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj3_dip3[] = { { 0x07, "Easiest" }, { 0x06, "Easier" }, { 0x05, "Easy" }, { 0x04, "Normal" }, { 0x03, "Medium" }, { 0x02, "Hard" }, { 0x01, "Harder" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightj3_dip4[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightj3_dip5[] = { { 0x60, "100k" }, { 0x40, "200k" }, { 0x20, "100k and every 200k" }, { 0x00, "None" } };
static const zzc_dip_choice_t ffightj3_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t ffightj3_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj3_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj3_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj3_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj3_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t ffightj3_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t ffightj3_dips[] = {
    { "Coin A",                        0, 0x07, 8, ffightj3_dip0 },
    { "Coin B",                        0, 0x38, 8, ffightj3_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, ffightj3_dip2 },
    { "Difficulty Level 1",            1, 0x07, 8, ffightj3_dip3 },
    { "Difficulty Level 2",            1, 0x18, 4, ffightj3_dip4 },
    { "Bonus Life",                    1, 0x60, 4, ffightj3_dip5 },
    { "Lives",                         2, 0x03, 4, ffightj3_dip6 },
    { "Free Play",                     2, 0x04, 2, ffightj3_dip7 },
    { "Freeze",                        2, 0x08, 2, ffightj3_dip8 },
    { "Flip Screen",                   2, 0x10, 2, ffightj3_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, ffightj3_dip10 },
    { "Allow Continue",                2, 0x40, 2, ffightj3_dip11 },
    { "Game Mode",                     2, 0x80, 2, ffightj3_dip12 }
};

/* ===========================================================================================
 * Final Fight (Japan 900613) - MAME / FB Alpha set "ffightj4".
 *   MAME cps1.cpp   : ROM_START( ffightj4 ), cps1_10MHz, INPUT_PORTS_START( ffight ), ROT0
 *   MAME cps1_v.cpp : {"ffightj4", CPS_B_05, mapper_S224B}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "ffight" (init DrvInit), CPS-B and mapper from MAME
 *   Mapper: mapper_S222B (MAME) = mapper_S224B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t ffightj4_roms[] = {
    { "ff_36.12f",   0x020000UL, 0xed988977UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "ffj_42.12h",  0x020000UL, 0x07bf1c21UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "ff_37.13f",   0x020000UL, 0xdba5a476UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "ffj_43.13h",  0x020000UL, 0xfbeca028UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ff_34.10f",   0x020000UL, 0x0c8dc3fcUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "ffj_40.10h",  0x020000UL, 0x8075bab9UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "ff_35.11f",   0x020000UL, 0x4a934121UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "ffj_41.11h",  0x020000UL, 0x2af68154UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "ff_09.4b",    0x020000UL, 0x5b116d0dUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "ff_01.4a",    0x020000UL, 0x815b1797UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "ff_13.9b",    0x020000UL, 0x8721a7daUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "ff_05.9a",    0x020000UL, 0xd0fcd4b5UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "ff_24.5e",    0x020000UL, 0xa1ab607aUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "ff_17.5c",    0x020000UL, 0x2dc18cf4UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "ffj_38.8h",   0x020000UL, 0x6535a57fUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "ff_32.8f",    0x020000UL, 0xc8bc4a57UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "ff_10.5b",    0x020000UL, 0x624a924aUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "ff_02.5a",    0x020000UL, 0x5d91f694UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "ff_14.10b",   0x020000UL, 0x0a2e9101UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "ff_06.10a",   0x020000UL, 0x1c18f042UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "ff_25.7e",    0x020000UL, 0x6e8181eaUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "ff_18.7c",    0x020000UL, 0xb19ede59UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "ffj_39.9h",   0x020000UL, 0x9416b477UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "ff_33.9f",    0x020000UL, 0x7369fa07UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "ff_23.13b",   0x010000UL, 0xb8367eb5UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ff_30.12c",   0x020000UL, 0x375c66e7UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ff_31.13c",   0x020000UL, 0x1ef137f9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t ffightj4_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightj4_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t ffightj4_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj4_dip3[] = { { 0x07, "Easiest" }, { 0x06, "Easier" }, { 0x05, "Easy" }, { 0x04, "Normal" }, { 0x03, "Medium" }, { 0x02, "Hard" }, { 0x01, "Harder" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightj4_dip4[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t ffightj4_dip5[] = { { 0x60, "100k" }, { 0x40, "200k" }, { 0x20, "100k and every 200k" }, { 0x00, "None" } };
static const zzc_dip_choice_t ffightj4_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t ffightj4_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj4_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj4_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj4_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t ffightj4_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t ffightj4_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t ffightj4_dips[] = {
    { "Coin A",                        0, 0x07, 8, ffightj4_dip0 },
    { "Coin B",                        0, 0x38, 8, ffightj4_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, ffightj4_dip2 },
    { "Difficulty Level 1",            1, 0x07, 8, ffightj4_dip3 },
    { "Difficulty Level 2",            1, 0x18, 4, ffightj4_dip4 },
    { "Bonus Life",                    1, 0x60, 4, ffightj4_dip5 },
    { "Lives",                         2, 0x03, 4, ffightj4_dip6 },
    { "Free Play",                     2, 0x04, 2, ffightj4_dip7 },
    { "Freeze",                        2, 0x08, 2, ffightj4_dip8 },
    { "Flip Screen",                   2, 0x10, 2, ffightj4_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, ffightj4_dip10 },
    { "Allow Continue",                2, 0x40, 2, ffightj4_dip11 },
    { "Game Mode",                     2, 0x80, 2, ffightj4_dip12 }
};

/* ===========================================================================================
 * Chiki Chiki Boys (Japan 900619) - MAME / FB Alpha set "chikij".
 *   MAME cps1.cpp   : ROM_START( chikij ), cps1_10MHz, INPUT_PORTS_START( mtwins ), ROT0
 *   MAME cps1_v.cpp : {"chikij", CPS_B_14, mapper_CK24B}
 *   FB Alpha 2012   : driver "chikij" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_14/mapper_CK24B
 *   Mapper: mapper_CK22B (MAME) = mapper_CK24B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t chikij_roms[] = {
    { "chj_36a.12f", 0x020000UL, 0xec1328d8UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "chj_42a.12h", 0x020000UL, 0x4ae13503UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "chj_37a.13f", 0x020000UL, 0x46d2cf7bUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "chj_43a.13h", 0x020000UL, 0x8d387fe8UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ch_34.10f",   0x020000UL, 0x609ed2f9UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "ch_40.10h",   0x020000UL, 0xbe0d8301UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "ch_35.11f",   0x020000UL, 0xb810867fUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "ch_41.11h",   0x020000UL, 0x8ad96155UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "ch_09.4b",    0x020000UL, 0x567ab3caUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "ch_01.4a",    0x020000UL, 0x7f3b7b56UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "ch_13.9b",    0x020000UL, 0x12a7a8baUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "ch_05.9a",    0x020000UL, 0x6c1afb9aUL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "ch_24.5e",    0x020000UL, 0x9cb6e6bcUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "ch_17.5c",    0x020000UL, 0xfe490846UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "ch_38.8h",    0x020000UL, 0x6e5c8cb6UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "ch_32.8f",    0x020000UL, 0x317d27b0UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "ch_10.5b",    0x020000UL, 0xe8251a9bUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "ch_02.5a",    0x020000UL, 0x7c8c88fbUL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "ch_14.10b",   0x020000UL, 0x4012ec4bUL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "ch_06.10a",   0x020000UL, 0x81884b2bUL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "ch_25.7e",    0x020000UL, 0x1dfcbac5UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "ch_18.7c",    0x020000UL, 0x516a34d1UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "ch_39.9h",    0x020000UL, 0x872fb2a4UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "ch_33.9f",    0x020000UL, 0x30dc5dedUL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "ch_23.13b",   0x010000UL, 0x4d4255b7UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ch_30.12c",   0x020000UL, 0xf909e8deUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ch_31.13c",   0x020000UL, 0xfc158cf7UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t chikij_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t chikij_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t chikij_dip2[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t chikij_dip3[] = { { 0x10, "1" }, { 0x18, "2" }, { 0x08, "3" }, { 0x00, "4" } };
static const zzc_dip_choice_t chikij_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t chikij_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t chikij_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t chikij_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t chikij_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t chikij_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t chikij_dips[] = {
    { "Coin A",                        0, 0x07, 8, chikij_dip0 },
    { "Coin B",                        0, 0x38, 8, chikij_dip1 },
    { "Difficulty",                    1, 0x07, 8, chikij_dip2 },
    { "Lives",                         1, 0x38, 4, chikij_dip3 },
    { "Free Play",                     2, 0x04, 2, chikij_dip4 },
    { "Freeze",                        2, 0x08, 2, chikij_dip5 },
    { "Flip Screen",                   2, 0x10, 2, chikij_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, chikij_dip7 },
    { "Allow Continue",                2, 0x40, 2, chikij_dip8 },
    { "Game Mode",                     2, 0x80, 2, chikij_dip9 }
};

/* ===========================================================================================
 * Magic Sword: Heroic Fantasy (World 900623) - MAME / FB Alpha set "mswordr1".
 *   MAME cps1.cpp   : ROM_START( mswordr1 ), cps1_10MHz, INPUT_PORTS_START( msword ), ROT0
 *   MAME cps1_v.cpp : {"mswordr1", CPS_B_13, mapper_MS24B}
 *   FB Alpha 2012   : driver "mswordr1" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_13/mapper_MS24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t mswordr1_roms[] = {
    { "ms_30.11f",   0x020000UL, 0x21c1f078UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "ms_35.11h",   0x020000UL, 0xa540a73aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "ms_31.12f",   0x020000UL, 0xd7e762b5UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "ms_36.12h",   0x020000UL, 0x66f2dcdbUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ms-32m.8h",   0x080000UL, 0x2475ddfcUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ms-5m.7a",    0x080000UL, 0xc00fe7e2UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ms-7m.9a",    0x080000UL, 0x4ccacac5UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ms-1m.3a",    0x080000UL, 0x0d2bbe00UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ms-3m.5a",    0x080000UL, 0x3a1a5bf4UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ms_09.12b",   0x010000UL, 0x57b29519UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ms_18.11c",   0x020000UL, 0xfb64e90dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ms_19.12c",   0x020000UL, 0x74f892b9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t mswordr1_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t mswordr1_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t mswordr1_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordr1_dip3[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t mswordr1_dip4[] = { { 0x20, "1 (Easiest)" }, { 0x28, "2" }, { 0x30, "3" }, { 0x38, "4 (Normal)" }, { 0x18, "5" }, { 0x10, "6" }, { 0x08, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t mswordr1_dip5[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordr1_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3 (2 when continue)" }, { 0x01, "4 (3 when continue)" } };
static const zzc_dip_choice_t mswordr1_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordr1_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordr1_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordr1_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordr1_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t mswordr1_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t mswordr1_dips[] = {
    { "Coin A",                        0, 0x07, 8, mswordr1_dip0 },
    { "Coin B",                        0, 0x38, 8, mswordr1_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, mswordr1_dip2 },
    { "Player's vitality consumption", 1, 0x07, 8, mswordr1_dip3 },
    { "Enemy's vitality and attacking power", 1, 0x38, 8, mswordr1_dip4 },
    { "Stage Select",                  1, 0x40, 2, mswordr1_dip5 },
    { "Vitality Packs",                2, 0x03, 4, mswordr1_dip6 },
    { "Free Play",                     2, 0x04, 2, mswordr1_dip7 },
    { "Freeze",                        2, 0x08, 2, mswordr1_dip8 },
    { "Flip Screen",                   2, 0x10, 2, mswordr1_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, mswordr1_dip10 },
    { "Allow Continue",                2, 0x40, 2, mswordr1_dip11 },
    { "Game Mode",                     2, 0x80, 2, mswordr1_dip12 }
};

/* ===========================================================================================
 * Magic Sword: Heroic Fantasy (USA 900725) - MAME / FB Alpha set "mswordu".
 *   MAME cps1.cpp   : ROM_START( mswordu ), cps1_10MHz, INPUT_PORTS_START( msword ), ROT0
 *   MAME cps1_v.cpp : {"mswordu", CPS_B_13, mapper_MS24B}
 *   FB Alpha 2012   : driver "mswordu" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_13/mapper_MS24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t mswordu_roms[] = {
    { "msu_30.11f",  0x020000UL, 0xd963c816UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "msu_35.11h",  0x020000UL, 0x72f179b3UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "msu_31.12f",  0x020000UL, 0x20cd7904UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "msu_36.12h",  0x020000UL, 0xbf88c080UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ms-32m.8h",   0x080000UL, 0x2475ddfcUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ms-5m.7a",    0x080000UL, 0xc00fe7e2UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ms-7m.9a",    0x080000UL, 0x4ccacac5UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ms-1m.3a",    0x080000UL, 0x0d2bbe00UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ms-3m.5a",    0x080000UL, 0x3a1a5bf4UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ms_09.12b",   0x010000UL, 0x57b29519UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ms_18.11c",   0x020000UL, 0xfb64e90dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ms_19.12c",   0x020000UL, 0x74f892b9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t mswordu_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t mswordu_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t mswordu_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordu_dip3[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t mswordu_dip4[] = { { 0x20, "1 (Easiest)" }, { 0x28, "2" }, { 0x30, "3" }, { 0x38, "4 (Normal)" }, { 0x18, "5" }, { 0x10, "6" }, { 0x08, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t mswordu_dip5[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordu_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3 (2 when continue)" }, { 0x01, "4 (3 when continue)" } };
static const zzc_dip_choice_t mswordu_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordu_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordu_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordu_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordu_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t mswordu_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t mswordu_dips[] = {
    { "Coin A",                        0, 0x07, 8, mswordu_dip0 },
    { "Coin B",                        0, 0x38, 8, mswordu_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, mswordu_dip2 },
    { "Player's vitality consumption", 1, 0x07, 8, mswordu_dip3 },
    { "Enemy's vitality and attacking power", 1, 0x38, 8, mswordu_dip4 },
    { "Stage Select",                  1, 0x40, 2, mswordu_dip5 },
    { "Vitality Packs",                2, 0x03, 4, mswordu_dip6 },
    { "Free Play",                     2, 0x04, 2, mswordu_dip7 },
    { "Freeze",                        2, 0x08, 2, mswordu_dip8 },
    { "Flip Screen",                   2, 0x10, 2, mswordu_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, mswordu_dip10 },
    { "Allow Continue",                2, 0x40, 2, mswordu_dip11 },
    { "Game Mode",                     2, 0x80, 2, mswordu_dip12 }
};

/* ===========================================================================================
 * Magic Sword: Heroic Fantasy (Japan 900623) - MAME / FB Alpha set "mswordj".
 *   MAME cps1.cpp   : ROM_START( mswordj ), cps1_10MHz, INPUT_PORTS_START( msword ), ROT0
 *   MAME cps1_v.cpp : {"mswordj", CPS_B_13, mapper_MS24B}
 *   FB Alpha 2012   : driver "mswordj" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_13/mapper_MS24B
 *   Mapper: mapper_MS22B (MAME) = mapper_MS24B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t mswordj_roms[] = {
    { "msj_36.12f",  0x020000UL, 0x04f0ef50UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "msj_42.12h",  0x020000UL, 0x9fcbb9cdUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "msj_37.13f",  0x020000UL, 0x6c060d70UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "msj_43.13h",  0x020000UL, 0xaec77787UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ms_34.10f",   0x020000UL, 0x0e59a62dUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "ms_40.10h",   0x020000UL, 0xbabade3aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "ms_35.11f",   0x020000UL, 0x03da99d1UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "ms_41.11h",   0x020000UL, 0xfadf99eaUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "ms_09.4b",    0x020000UL, 0x4adee6f6UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "ms_01.4a",    0x020000UL, 0xf7ab1b88UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "ms_13.9b",    0x020000UL, 0xe01adc4bUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "ms_05.9a",    0x020000UL, 0xf62c2369UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "ms_24.5e",    0x020000UL, 0xbe64a3a1UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "ms_17.5c",    0x020000UL, 0x0bc1665fUL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "ms_38.8h",    0x020000UL, 0x904a2ed5UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "ms_32.8f",    0x020000UL, 0x3d89c530UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "ms_10.5b",    0x020000UL, 0xf02c0718UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "ms_02.5a",    0x020000UL, 0xd071a405UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "ms_14.10b",   0x020000UL, 0xdfb2e4dfUL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "ms_06.10a",   0x020000UL, 0xd3ce2a91UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "ms_25.7e",    0x020000UL, 0x0f199d56UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "ms_18.7c",    0x020000UL, 0x1ba76df2UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "ms_39.9h",    0x020000UL, 0x01efce86UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "ms_33.9f",    0x020000UL, 0xce25defcUL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "ms_23.13b",   0x010000UL, 0x57b29519UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ms_30.12c",   0x020000UL, 0xfb64e90dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ms_31.13c",   0x020000UL, 0x74f892b9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t mswordj_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t mswordj_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t mswordj_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordj_dip3[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t mswordj_dip4[] = { { 0x20, "1 (Easiest)" }, { 0x28, "2" }, { 0x30, "3" }, { 0x38, "4 (Normal)" }, { 0x18, "5" }, { 0x10, "6" }, { 0x08, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t mswordj_dip5[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordj_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3 (2 when continue)" }, { 0x01, "4 (3 when continue)" } };
static const zzc_dip_choice_t mswordj_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordj_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordj_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordj_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mswordj_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t mswordj_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t mswordj_dips[] = {
    { "Coin A",                        0, 0x07, 8, mswordj_dip0 },
    { "Coin B",                        0, 0x38, 8, mswordj_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, mswordj_dip2 },
    { "Player's vitality consumption", 1, 0x07, 8, mswordj_dip3 },
    { "Enemy's vitality and attacking power", 1, 0x38, 8, mswordj_dip4 },
    { "Stage Select",                  1, 0x40, 2, mswordj_dip5 },
    { "Vitality Packs",                2, 0x03, 4, mswordj_dip6 },
    { "Free Play",                     2, 0x04, 2, mswordj_dip7 },
    { "Freeze",                        2, 0x08, 2, mswordj_dip8 },
    { "Flip Screen",                   2, 0x10, 2, mswordj_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, mswordj_dip10 },
    { "Allow Continue",                2, 0x40, 2, mswordj_dip11 },
    { "Game Mode",                     2, 0x80, 2, mswordj_dip12 }
};

/* ===========================================================================================
 * Carrier Air Wing (World 901009) - MAME / FB Alpha set "cawingr1".
 *   MAME cps1.cpp   : ROM_START( cawingr1 ), cps1_10MHz, INPUT_PORTS_START( cawing ), ROT0
 *   MAME cps1_v.cpp : {"cawingr1", CPS_B_16, mapper_CA24B}
 *   FB Alpha 2012   : driver "cawingr1" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_16/mapper_CA24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t cawingr1_roms[] = {
    { "cae_30.11f",  0x020000UL, 0x23305cd5UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "cae_35.11h",  0x020000UL, 0x69419113UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "cae_31.12f",  0x020000UL, 0x9008dfb3UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "cae_36.12h",  0x020000UL, 0x4dbf6f8eUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ca-32m.8h",   0x080000UL, 0x0c4837d4UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ca-5m.7a",    0x080000UL, 0x66d4cc37UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ca-7m.9a",    0x080000UL, 0xb6f896f2UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ca-1m.3a",    0x080000UL, 0x4d0620fdUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ca-3m.5a",    0x080000UL, 0x0b0341c3UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "cae_09.12b",  0x010000UL, 0x96fe7485UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "cae_18.11c",  0x020000UL, 0x4a613a2cUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "cae_19.12c",  0x020000UL, 0x74584493UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t cawingr1_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t cawingr1_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t cawingr1_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingr1_dip3[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t cawingr1_dip4[] = { { 0x10, "Easy" }, { 0x18, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t cawingr1_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingr1_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingr1_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingr1_dip8[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingr1_dip9[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t cawingr1_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t cawingr1_dips[] = {
    { "Coin A",                        0, 0x07, 8, cawingr1_dip0 },
    { "Coin B",                        0, 0x38, 8, cawingr1_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, cawingr1_dip2 },
    { "Difficulty Level (Enemy's Strength)", 1, 0x07, 8, cawingr1_dip3 },
    { "Difficulty Level (Player's Strength)", 1, 0x18, 4, cawingr1_dip4 },
    { "Free Play",                     2, 0x04, 2, cawingr1_dip5 },
    { "Freeze",                        2, 0x08, 2, cawingr1_dip6 },
    { "Flip Screen",                   2, 0x10, 2, cawingr1_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, cawingr1_dip8 },
    { "Allow Continue",                2, 0x40, 2, cawingr1_dip9 },
    { "Game Mode",                     2, 0x80, 2, cawingr1_dip10 }
};

/* ===========================================================================================
 * Carrier Air Wing (USA 901130) - MAME / FB Alpha set "cawingu".
 *   MAME cps1.cpp   : ROM_START( cawingu ), cps1_10MHz, INPUT_PORTS_START( cawing ), ROT0
 *   MAME cps1_v.cpp : {"cawingu", CPS_B_05, mapper_CA22B}
 *   FB Alpha 2012   : driver "cawingu" is another revision (other ROMs): driver "cawingu", init DrvInit, ConfigTable CPS_B_16/mapper_CA24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t cawingu_roms[] = {
    { "cau_36.12f",  0x020000UL, 0xc2574c0cUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "cau_42.12h",  0x020000UL, 0xd89e00beUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "cau_37.13f",  0x020000UL, 0x8e6d4f8aUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "cau_43.13h",  0x020000UL, 0xece07955UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "cau_34.10f",  0x020000UL, 0x5fda906eUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "cau_40.10h",  0x020000UL, 0x736c1835UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "cau_35.11f",  0x020000UL, 0x74c2ddf0UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "cau_41.11h",  0x020000UL, 0x2a44bfe5UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "cau_09.4b",   0x020000UL, 0xd4b17c3aUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "cau_01.4a",   0x020000UL, 0x34c3094eUL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "cau_13.9b",   0x020000UL, 0x9d5c7911UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "cau_05.9a",   0x020000UL, 0xf042cc7bUL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "cau_24.5e",   0x020000UL, 0x0eac450fUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "cau_17.5c",   0x020000UL, 0x4fab0d0cUL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "cau_38.8h",   0x020000UL, 0xcb96ed24UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "cau_32.8f",   0x020000UL, 0x433a0859UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "cau_10.5b",   0x020000UL, 0x4af10ef2UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "cau_02.5a",   0x020000UL, 0x3e1f5b34UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "cau_14.10b",  0x020000UL, 0x2bef78c4UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "cau_06.10a",  0x020000UL, 0x3777ede1UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "cau_25.7e",   0x020000UL, 0x859ee531UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "cau_18.7c",   0x020000UL, 0x4c52edf1UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "cau_39.9h",   0x020000UL, 0x147be975UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "cau_33.9f",   0x020000UL, 0x8560c130UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "cau_23.13b",  0x010000UL, 0x96fe7485UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "cau_30.12c",  0x020000UL, 0x4a613a2cUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "cau_31.13c",  0x020000UL, 0x74584493UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t cawingu_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t cawingu_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t cawingu_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingu_dip3[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t cawingu_dip4[] = { { 0x10, "Easy" }, { 0x18, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t cawingu_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingu_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingu_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingu_dip8[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingu_dip9[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t cawingu_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t cawingu_dips[] = {
    { "Coin A",                        0, 0x07, 8, cawingu_dip0 },
    { "Coin B",                        0, 0x38, 8, cawingu_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, cawingu_dip2 },
    { "Difficulty Level (Enemy's Strength)", 1, 0x07, 8, cawingu_dip3 },
    { "Difficulty Level (Player's Strength)", 1, 0x18, 4, cawingu_dip4 },
    { "Free Play",                     2, 0x04, 2, cawingu_dip5 },
    { "Freeze",                        2, 0x08, 2, cawingu_dip6 },
    { "Flip Screen",                   2, 0x10, 2, cawingu_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, cawingu_dip8 },
    { "Allow Continue",                2, 0x40, 2, cawingu_dip9 },
    { "Game Mode",                     2, 0x80, 2, cawingu_dip10 }
};

/* ===========================================================================================
 * Carrier Air Wing (USA 901012) - MAME / FB Alpha set "cawingur1".
 *   MAME cps1.cpp   : ROM_START( cawingur1 ), cps1_10MHz, INPUT_PORTS_START( cawing ), ROT0
 *   MAME cps1_v.cpp : {"cawingur1", CPS_B_16, mapper_CA24B}
 *   FB Alpha 2012   : driver "cawingu" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_16/mapper_CA24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t cawingur1_roms[] = {
    { "cau_30a.11f", 0x020000UL, 0x91fceacdUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "cau_35a.11h", 0x020000UL, 0xf090d9b2UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "cau_31a.12f", 0x020000UL, 0xe5b75cafUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "cau_36a.12h", 0x020000UL, 0xc73fd713UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "ca-32m.8h",   0x080000UL, 0x0c4837d4UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ca-5m.7a",    0x080000UL, 0x66d4cc37UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ca-7m.9a",    0x080000UL, 0xb6f896f2UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ca-1m.3a",    0x080000UL, 0x4d0620fdUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ca-3m.5a",    0x080000UL, 0x0b0341c3UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "cau_09.12b",  0x010000UL, 0x96fe7485UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "cau_18.11c",  0x020000UL, 0x4a613a2cUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "cau_19.12c",  0x020000UL, 0x74584493UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t cawingur1_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t cawingur1_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t cawingur1_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingur1_dip3[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t cawingur1_dip4[] = { { 0x10, "Easy" }, { 0x18, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t cawingur1_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingur1_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingur1_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingur1_dip8[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingur1_dip9[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t cawingur1_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t cawingur1_dips[] = {
    { "Coin A",                        0, 0x07, 8, cawingur1_dip0 },
    { "Coin B",                        0, 0x38, 8, cawingur1_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, cawingur1_dip2 },
    { "Difficulty Level (Enemy's Strength)", 1, 0x07, 8, cawingur1_dip3 },
    { "Difficulty Level (Player's Strength)", 1, 0x18, 4, cawingur1_dip4 },
    { "Free Play",                     2, 0x04, 2, cawingur1_dip5 },
    { "Freeze",                        2, 0x08, 2, cawingur1_dip6 },
    { "Flip Screen",                   2, 0x10, 2, cawingur1_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, cawingur1_dip8 },
    { "Allow Continue",                2, 0x40, 2, cawingur1_dip9 },
    { "Game Mode",                     2, 0x80, 2, cawingur1_dip10 }
};

/* ===========================================================================================
 * U.S. Navy (Japan 901012) - MAME / FB Alpha set "cawingj".
 *   MAME cps1.cpp   : ROM_START( cawingj ), cps1_10MHz, INPUT_PORTS_START( cawing ), ROT0
 *   MAME cps1_v.cpp : {"cawingj", CPS_B_16, mapper_CA22B}
 *   FB Alpha 2012   : driver "cawingj" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_16/mapper_CA22B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t cawingj_roms[] = {
    { "caj_36a.12f", 0x020000UL, 0x91fceacdUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "caj_42a.12h", 0x020000UL, 0x039f8362UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "caj_37a.13f", 0x020000UL, 0xe5b75cafUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "caj_43a.13h", 0x020000UL, 0xc73fd713UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "caj_34.10f",  0x020000UL, 0x51ea57f4UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "caj_40.10h",  0x020000UL, 0x2ab71ae1UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "caj_35.11f",  0x020000UL, 0x01d71973UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "caj_41.11h",  0x020000UL, 0x3a43b538UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "caj_09.4b",   0x020000UL, 0x41b0f9a6UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "caj_01.4a",   0x020000UL, 0x1002d0b8UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "caj_13.9b",   0x020000UL, 0x6f3948b2UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "caj_05.9a",   0x020000UL, 0x207373d7UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "caj_24.5e",   0x020000UL, 0xe356aad7UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "caj_17.5c",   0x020000UL, 0x540f2fd8UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "caj_38.8h",   0x020000UL, 0x2464d4abUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "caj_32.8f",   0x020000UL, 0x9b5836b3UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "caj_10.5b",   0x020000UL, 0xbf8a5f52UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "caj_02.5a",   0x020000UL, 0x125b018dUL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "caj_14.10b",  0x020000UL, 0x8458e7d7UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "caj_06.10a",  0x020000UL, 0xcf80e164UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "caj_25.7e",   0x020000UL, 0xcdd0204dUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "caj_18.7c",   0x020000UL, 0x29c1d4b1UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "caj_39.9h",   0x020000UL, 0xeea23b67UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "caj_33.9f",   0x020000UL, 0xdde3891fUL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "caj_23.13b",  0x010000UL, 0x96fe7485UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "caj_30.12c",  0x020000UL, 0x4a613a2cUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "caj_31.13c",  0x020000UL, 0x74584493UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t cawingj_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t cawingj_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t cawingj_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingj_dip3[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t cawingj_dip4[] = { { 0x10, "Easy" }, { 0x18, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t cawingj_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingj_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingj_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingj_dip8[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t cawingj_dip9[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t cawingj_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t cawingj_dips[] = {
    { "Coin A",                        0, 0x07, 8, cawingj_dip0 },
    { "Coin B",                        0, 0x38, 8, cawingj_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, cawingj_dip2 },
    { "Difficulty Level (Enemy's Strength)", 1, 0x07, 8, cawingj_dip3 },
    { "Difficulty Level (Player's Strength)", 1, 0x18, 4, cawingj_dip4 },
    { "Free Play",                     2, 0x04, 2, cawingj_dip5 },
    { "Freeze",                        2, 0x08, 2, cawingj_dip6 },
    { "Flip Screen",                   2, 0x10, 2, cawingj_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, cawingj_dip8 },
    { "Allow Continue",                2, 0x40, 2, cawingj_dip9 },
    { "Game Mode",                     2, 0x80, 2, cawingj_dip10 }
};

/* ===========================================================================================
 * Nemo (World 901109) - MAME / FB Alpha set "nemor1".
 *   MAME cps1.cpp   : ROM_START( nemor1 ), cps1_10MHz, INPUT_PORTS_START( nemo ), ROT0
 *   MAME cps1_v.cpp : {"nemor1", CPS_B_15, mapper_NM24B}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "nemo" (init DrvInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t nemor1_roms[] = {
    { "nme_30.11f",  0x020000UL, 0x71b333dbUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "nme_35.11h",  0x020000UL, 0xd153bc18UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "nme_31.12f",  0x020000UL, 0x7e83dbd2UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "nme_36.12h",  0x020000UL, 0x6aeeec81UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "nm-32m.8h",   0x080000UL, 0xd6d1add3UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "nm-5m.7a",    0x080000UL, 0x487b8747UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "nm-7m.9a",    0x080000UL, 0x203dc8c6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "nm-1m.3a",    0x080000UL, 0x9e878024UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "nm-3m.5a",    0x080000UL, 0xbb01e6b6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "nme_09.12b",  0x010000UL, 0x0f4b0581UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "nme_18.11c",  0x020000UL, 0xbab333d4UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "nme_19.12c",  0x020000UL, 0x2650a0a8UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t nemor1_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t nemor1_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t nemor1_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemor1_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t nemor1_dip4[] = { { 0x00, "Minimum" }, { 0x18, "Medium" }, { 0x08, "Maximum" } };
static const zzc_dip_choice_t nemor1_dip5[] = { { 0x02, "1" }, { 0x03, "2" }, { 0x01, "3" }, { 0x00, "4" } };
static const zzc_dip_choice_t nemor1_dip6[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemor1_dip7[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemor1_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemor1_dip9[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemor1_dip10[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t nemor1_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t nemor1_dips[] = {
    { "Coin A",                        0, 0x07, 8, nemor1_dip0 },
    { "Coin B",                        0, 0x38, 8, nemor1_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, nemor1_dip2 },
    { "Difficulty",                    1, 0x07, 8, nemor1_dip3 },
    { "Life Bar",                      1, 0x18, 3, nemor1_dip4 },
    { "Lives",                         2, 0x03, 4, nemor1_dip5 },
    { "Free Play",                     2, 0x04, 2, nemor1_dip6 },
    { "Freeze",                        2, 0x08, 2, nemor1_dip7 },
    { "Flip Screen",                   2, 0x10, 2, nemor1_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, nemor1_dip9 },
    { "Allow Continue",                2, 0x40, 2, nemor1_dip10 },
    { "Game Mode",                     2, 0x80, 2, nemor1_dip11 }
};

/* ===========================================================================================
 * Nemo (Japan 901120, 88622B-3 ROM board) - MAME / FB Alpha set "nemoj".
 *   MAME cps1.cpp   : ROM_START( nemoj ), cps1_10MHz, INPUT_PORTS_START( nemo ), ROT0
 *   MAME cps1_v.cpp : {"nemoj", CPS_B_15, mapper_NM24B}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "nemo" (init DrvInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t nemoj_roms[] = {
    { "nmj_36a.12f", 0x020000UL, 0xdaeceabbUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "nmj_42a.12h", 0x020000UL, 0x55024740UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "nmj_37a.13f", 0x020000UL, 0x619068b6UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "nmj_43a.13h", 0x020000UL, 0xa948a53bUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "nmj_34.10f",  0x020000UL, 0x5737feedUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "nmj_40.10h",  0x020000UL, 0x8a4099f3UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "nmj_35.11f",  0x020000UL, 0xbd11a7f8UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "nmj_41.11h",  0x020000UL, 0x6309603dUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "nmj_09.4b",   0x020000UL, 0x9d60d286UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "nmj_01.4a",   0x020000UL, 0x8a83f7c4UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "nmj_13.9b",   0x020000UL, 0xa4909fe0UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "nmj_05.9a",   0x020000UL, 0x16db1e61UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "nmj_24.5e",   0x020000UL, 0x3312c648UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "nmj_17.5c",   0x020000UL, 0xccfc50e2UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "nmj_38.8h",   0x020000UL, 0xae98a997UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "nmj_32.8f",   0x020000UL, 0xb3704ddeUL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "nmj_10.5b",   0x020000UL, 0x33c1388cUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "nmj_02.5a",   0x020000UL, 0x84c69469UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "nmj_14.10b",  0x020000UL, 0x66612270UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "nmj_06.10a",  0x020000UL, 0x8b9bcf95UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "nmj_25.7e",   0x020000UL, 0xacfc84d2UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "nmj_18.7c",   0x020000UL, 0x4347deedUL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "nmj_39.9h",   0x020000UL, 0x6a274ecdUL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "nmj_33.9f",   0x020000UL, 0xc469dc74UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "nmj_23.13b",  0x010000UL, 0x8d3c5a42UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "nmj_30.12c",  0x020000UL, 0xbab333d4UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "nmj_31.13c",  0x020000UL, 0x2650a0a8UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t nemoj_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t nemoj_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t nemoj_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemoj_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t nemoj_dip4[] = { { 0x00, "Minimum" }, { 0x18, "Medium" }, { 0x08, "Maximum" } };
static const zzc_dip_choice_t nemoj_dip5[] = { { 0x02, "1" }, { 0x03, "2" }, { 0x01, "3" }, { 0x00, "4" } };
static const zzc_dip_choice_t nemoj_dip6[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemoj_dip7[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemoj_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemoj_dip9[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemoj_dip10[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t nemoj_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t nemoj_dips[] = {
    { "Coin A",                        0, 0x07, 8, nemoj_dip0 },
    { "Coin B",                        0, 0x38, 8, nemoj_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, nemoj_dip2 },
    { "Difficulty",                    1, 0x07, 8, nemoj_dip3 },
    { "Life Bar",                      1, 0x18, 3, nemoj_dip4 },
    { "Lives",                         2, 0x03, 4, nemoj_dip5 },
    { "Free Play",                     2, 0x04, 2, nemoj_dip6 },
    { "Freeze",                        2, 0x08, 2, nemoj_dip7 },
    { "Flip Screen",                   2, 0x10, 2, nemoj_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, nemoj_dip9 },
    { "Allow Continue",                2, 0x40, 2, nemoj_dip10 },
    { "Game Mode",                     2, 0x80, 2, nemoj_dip11 }
};

/* ===========================================================================================
 * Nemo (Japan 901120, 89625B-1 ROM board) - MAME / FB Alpha set "nemoja".
 *   MAME cps1.cpp   : ROM_START( nemoja ), cps1_10MHz, INPUT_PORTS_START( nemo ), ROT0
 *   MAME cps1_v.cpp : {"nemoja", CPS_B_15, mapper_NM24B}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "nemo" (init DrvInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t nemoja_roms[] = {
    { "nmj_36a.12f", 0x020000UL, 0xdaeceabbUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "nmj_42a.12h", 0x020000UL, 0x55024740UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "nmj_37a.13f", 0x020000UL, 0x619068b6UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "nmj_43a.13h", 0x020000UL, 0xa948a53bUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "nm_34.10f",   0x020000UL, 0x5737feedUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "nm_40.10h",   0x020000UL, 0x8a4099f3UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "nm_35.11f",   0x020000UL, 0xbd11a7f8UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "nm_41.11h",   0x020000UL, 0x6309603dUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "nm_09.4b",    0x020000UL, 0x9d60d286UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "nm_01.4a",    0x020000UL, 0x8a83f7c4UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "nm_13.9b",    0x020000UL, 0xa4909fe0UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "nm_05.9a",    0x020000UL, 0x16db1e61UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "nm_24.5e",    0x020000UL, 0x3312c648UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "nm_17.5c",    0x020000UL, 0xccfc50e2UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "nm_38.8h",    0x020000UL, 0xae98a997UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "nm_32.8f",    0x020000UL, 0xb3704ddeUL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "nm_10.5b",    0x020000UL, 0x33c1388cUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "nm_02.5a",    0x020000UL, 0x84c69469UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "nm_14.10b",   0x020000UL, 0x66612270UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "nm_06.10a",   0x020000UL, 0x8b9bcf95UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "nm_25.7e",    0x020000UL, 0xacfc84d2UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "nm_18.7c",    0x020000UL, 0x4347deedUL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "nm_39.9h",    0x020000UL, 0x6a274ecdUL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "nm_33.9f",    0x020000UL, 0xc469dc74UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "nm_23.13b",   0x010000UL, 0x8d3c5a42UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "nm_30.12c",   0x020000UL, 0xbab333d4UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "nm_31.13c",   0x020000UL, 0x2650a0a8UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t nemoja_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t nemoja_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t nemoja_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemoja_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t nemoja_dip4[] = { { 0x00, "Minimum" }, { 0x18, "Medium" }, { 0x08, "Maximum" } };
static const zzc_dip_choice_t nemoja_dip5[] = { { 0x02, "1" }, { 0x03, "2" }, { 0x01, "3" }, { 0x00, "4" } };
static const zzc_dip_choice_t nemoja_dip6[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemoja_dip7[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemoja_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemoja_dip9[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t nemoja_dip10[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t nemoja_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t nemoja_dips[] = {
    { "Coin A",                        0, 0x07, 8, nemoja_dip0 },
    { "Coin B",                        0, 0x38, 8, nemoja_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, nemoja_dip2 },
    { "Difficulty",                    1, 0x07, 8, nemoja_dip3 },
    { "Life Bar",                      1, 0x18, 3, nemoja_dip4 },
    { "Lives",                         2, 0x03, 4, nemoja_dip5 },
    { "Free Play",                     2, 0x04, 2, nemoja_dip6 },
    { "Freeze",                        2, 0x08, 2, nemoja_dip7 },
    { "Flip Screen",                   2, 0x10, 2, nemoja_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, nemoja_dip9 },
    { "Allow Continue",                2, 0x40, 2, nemoja_dip10 },
    { "Game Mode",                     2, 0x80, 2, nemoja_dip11 }
};

/* ===========================================================================================
 * Three Wonders (World 910513) - MAME / FB Alpha set "3wondersr1".
 *   MAME cps1.cpp   : ROM_START( 3wondersr1 ), cps1_10MHz, INPUT_PORTS_START( 3wonders ), ROT0
 *   MAME cps1_v.cpp : {"3wondersr1", CPS_B_21_BT1, mapper_RT24B}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "3wonders" (init DrvInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t threewondersr1_roms[] = {
    { "rte_30.11f",  0x020000UL, 0x0d541519UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "rte_35.11h",  0x020000UL, 0x73dd0e20UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "rte_31.12f",  0x020000UL, 0x33e0337dUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "rte_36.12h",  0x020000UL, 0xa8865243UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "rte_28.9f",   0x020000UL, 0x054137c8UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "rte_33.9h",   0x020000UL, 0x7264cb1bUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "rte_29.10f",  0x020000UL, 0x9a8df1e4UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "rte_34.10h",  0x020000UL, 0x6348a79dUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "rt-5m.7a",    0x080000UL, 0x86aef804UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "rt-7m.9a",    0x080000UL, 0x4f057110UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "rt-1m.3a",    0x080000UL, 0x902489d0UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "rt-3m.5a",    0x080000UL, 0xe35ce720UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "rt-6m.8a",    0x080000UL, 0x13cb0e7cUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "rt-8m.10a",   0x080000UL, 0x1f055014UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "rt-2m.4a",    0x080000UL, 0xe9a034f4UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "rt-4m.6a",    0x080000UL, 0xdf0eea8bUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "rt_9.12b",    0x010000UL, 0x7d5a77a7UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "rt_18.11c",   0x020000UL, 0xf6dc0d3dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "rt_19.12c",   0x020000UL, 0xdbe64ad0UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t threewondersr1_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t threewondersr1_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t threewondersr1_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t threewondersr1_dip3[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t threewondersr1_dip4[] = { { 0x03, "1" }, { 0x02, "2" }, { 0x01, "3" }, { 0x00, "5" } };
static const zzc_dip_choice_t threewondersr1_dip5[] = { { 0x0c, "Easy" }, { 0x08, "Normal" }, { 0x04, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t threewondersr1_dip6[] = { { 0x30, "1" }, { 0x20, "2" }, { 0x10, "3" }, { 0x00, "5" } };
static const zzc_dip_choice_t threewondersr1_dip7[] = { { 0xc0, "Easy" }, { 0x80, "Normal" }, { 0x40, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t threewondersr1_dip8[] = { { 0x03, "1" }, { 0x02, "2" }, { 0x01, "3" }, { 0x00, "5" } };
static const zzc_dip_choice_t threewondersr1_dip9[] = { { 0x0c, "Easy" }, { 0x08, "Normal" }, { 0x04, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t threewondersr1_dip10[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t threewondersr1_dip11[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t threewondersr1_dip12[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t threewondersr1_dip13[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t threewondersr1_dips[] = {
    { "Coin A",                        0, 0x07, 8, threewondersr1_dip0 },
    { "Coin B",                        0, 0x38, 8, threewondersr1_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, threewondersr1_dip2 },
    { "Freeze",                        0, 0x80, 2, threewondersr1_dip3 },
    { "Lives (Midnight Wanderers)",    1, 0x03, 4, threewondersr1_dip4 },
    { "Difficulty (Midnight Wanderers)", 1, 0x0c, 4, threewondersr1_dip5 },
    { "Lives (Chariot)",               1, 0x30, 4, threewondersr1_dip6 },
    { "Difficulty (Chariot)",          1, 0xc0, 4, threewondersr1_dip7 },
    { "Lives (Don't Pull)",            2, 0x03, 4, threewondersr1_dip8 },
    { "Difficulty (Don't Pull)",       2, 0x0c, 4, threewondersr1_dip9 },
    { "Flip Screen",                   2, 0x10, 2, threewondersr1_dip10 },
    { "Demo Sounds",                   2, 0x20, 2, threewondersr1_dip11 },
    { "Allow Continue",                2, 0x40, 2, threewondersr1_dip12 },
    { "Game Mode",                     2, 0x80, 2, threewondersr1_dip13 }
};

/* ===========================================================================================
 * Three Wonders (USA 910520) - MAME / FB Alpha set "3wondersu".
 *   MAME cps1.cpp   : ROM_START( 3wondersu ), cps1_10MHz, INPUT_PORTS_START( 3wonders ), ROT0
 *   MAME cps1_v.cpp : {"3wondersu", CPS_B_21_BT1, mapper_RT24B}
 *   FB Alpha 2012   : driver "3wondersu" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT1/mapper_RT24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t threewondersu_roms[] = {
    { "rtu_30a.11f", 0x020000UL, 0x0b156fd8UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "rtu_35a.11h", 0x020000UL, 0x57350bf4UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "rtu_31a.12f", 0x020000UL, 0x0e723fccUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "rtu_36a.12h", 0x020000UL, 0x523a45dcUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "rt_28a.9f",   0x020000UL, 0x054137c8UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "rt_33a.9h",   0x020000UL, 0x7264cb1bUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "rtu_29a.10f", 0x020000UL, 0x37ba3e20UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "rtu_34a.10h", 0x020000UL, 0xf99f46c0UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "rt-5m.7a",    0x080000UL, 0x86aef804UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "rt-7m.9a",    0x080000UL, 0x4f057110UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "rt-1m.3a",    0x080000UL, 0x902489d0UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "rt-3m.5a",    0x080000UL, 0xe35ce720UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "rt-6m.8a",    0x080000UL, 0x13cb0e7cUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "rt-8m.10a",   0x080000UL, 0x1f055014UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "rt-2m.4a",    0x080000UL, 0xe9a034f4UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "rt-4m.6a",    0x080000UL, 0xdf0eea8bUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "rt_9.12b",    0x010000UL, 0xabfca165UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "rt_18.11c",   0x020000UL, 0x26b211abUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "rt_19.12c",   0x020000UL, 0xdbe64ad0UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t threewondersu_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t threewondersu_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t threewondersu_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t threewondersu_dip3[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t threewondersu_dip4[] = { { 0x03, "1" }, { 0x02, "2" }, { 0x01, "3" }, { 0x00, "5" } };
static const zzc_dip_choice_t threewondersu_dip5[] = { { 0x0c, "Easy" }, { 0x08, "Normal" }, { 0x04, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t threewondersu_dip6[] = { { 0x30, "1" }, { 0x20, "2" }, { 0x10, "3" }, { 0x00, "5" } };
static const zzc_dip_choice_t threewondersu_dip7[] = { { 0xc0, "Easy" }, { 0x80, "Normal" }, { 0x40, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t threewondersu_dip8[] = { { 0x03, "1" }, { 0x02, "2" }, { 0x01, "3" }, { 0x00, "5" } };
static const zzc_dip_choice_t threewondersu_dip9[] = { { 0x0c, "Easy" }, { 0x08, "Normal" }, { 0x04, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t threewondersu_dip10[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t threewondersu_dip11[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t threewondersu_dip12[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t threewondersu_dip13[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t threewondersu_dips[] = {
    { "Coin A",                        0, 0x07, 8, threewondersu_dip0 },
    { "Coin B",                        0, 0x38, 8, threewondersu_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, threewondersu_dip2 },
    { "Freeze",                        0, 0x80, 2, threewondersu_dip3 },
    { "Lives (Midnight Wanderers)",    1, 0x03, 4, threewondersu_dip4 },
    { "Difficulty (Midnight Wanderers)", 1, 0x0c, 4, threewondersu_dip5 },
    { "Lives (Chariot)",               1, 0x30, 4, threewondersu_dip6 },
    { "Difficulty (Chariot)",          1, 0xc0, 4, threewondersu_dip7 },
    { "Lives (Don't Pull)",            2, 0x03, 4, threewondersu_dip8 },
    { "Difficulty (Don't Pull)",       2, 0x0c, 4, threewondersu_dip9 },
    { "Flip Screen",                   2, 0x10, 2, threewondersu_dip10 },
    { "Demo Sounds",                   2, 0x20, 2, threewondersu_dip11 },
    { "Allow Continue",                2, 0x40, 2, threewondersu_dip12 },
    { "Game Mode",                     2, 0x80, 2, threewondersu_dip13 }
};

/* ===========================================================================================
 * Wonder 3 (Japan 910520) - MAME / FB Alpha set "wonder3".
 *   MAME cps1.cpp   : ROM_START( wonder3 ), cps1_10MHz, INPUT_PORTS_START( 3wonders ), ROT0
 *   MAME cps1_v.cpp : {"wonder3", CPS_B_21_BT1, mapper_RT22B}
 *   FB Alpha 2012   : driver "wonder3" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT1/mapper_RT22B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t wonder3_roms[] = {
    { "rtj_36.12f",  0x020000UL, 0xe3741247UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "rtj_42.12h",  0x020000UL, 0xb4baa117UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "rtj_37.13f",  0x020000UL, 0xa1f677b0UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "rtj_43.13h",  0x020000UL, 0x85337a47UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "rt_34.10f",   0x020000UL, 0x054137c8UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "rt_40.10h",   0x020000UL, 0x7264cb1bUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "rtj_35.11f",  0x020000UL, 0xe72f9ea3UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "rtj_41.11h",  0x020000UL, 0xa11ee998UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "rt_09.4b",    0x020000UL, 0x2c40e480UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "rt_01.4a",    0x020000UL, 0x3e11f8cdUL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "rt_13.9b",    0x020000UL, 0x51009117UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "rt_05.9a",    0x020000UL, 0x283fd470UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "rt_24.5e",    0x020000UL, 0xee4484ceUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "rt_17.5c",    0x020000UL, 0xe5dcddebUL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "rt_38.8h",    0x020000UL, 0xb2940c2dUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "rt_32.8f",    0x020000UL, 0x08e2b758UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "rt_10.5b",    0x020000UL, 0xe3f3ff94UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "rt_02.5a",    0x020000UL, 0xfcffd73cUL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "rt_14.10b",   0x020000UL, 0x5c546d9aUL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "rt_06.10a",   0x020000UL, 0xd9650bc4UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "rt_25.7e",    0x020000UL, 0x11b28831UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "rt_18.7c",    0x020000UL, 0xce1afb7cUL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "rt_39.9h",    0x020000UL, 0xea7ac9eeUL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "rt_33.9f",    0x020000UL, 0xd6a99384UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "rt_11.7b",    0x020000UL, 0x04f3c298UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200000UL },
    { "rt_03.7a",    0x020000UL, 0x98087e08UL, ZZC_RK_GFX_B,         1, 0, 0, 0x200000UL },
    { "rt_15.11b",   0x020000UL, 0xb6aba565UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200000UL },
    { "rt_07.11a",   0x020000UL, 0xc62defa1UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200000UL },
    { "rt_26.8e",    0x020000UL, 0x532f542eUL, ZZC_RK_GFX_B,         0, 0, 0, 0x200004UL },
    { "rt_19.8c",    0x020000UL, 0x1f0f72bdUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200004UL },
    { "rt_28.10e",   0x020000UL, 0x6064e499UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200004UL },
    { "rt_21.10c",   0x020000UL, 0x20012ddcUL, ZZC_RK_GFX_B,         3, 0, 0, 0x200004UL },
    { "rt_12.8b",    0x020000UL, 0xe54664ccUL, ZZC_RK_GFX_B,         0, 0, 0, 0x300000UL },
    { "rt_04.8a",    0x020000UL, 0x4d7b9a1aUL, ZZC_RK_GFX_B,         1, 0, 0, 0x300000UL },
    { "rt_16.12b",   0x020000UL, 0x37c96cfcUL, ZZC_RK_GFX_B,         2, 0, 0, 0x300000UL },
    { "rt_08.12a",   0x020000UL, 0x75f4975bUL, ZZC_RK_GFX_B,         3, 0, 0, 0x300000UL },
    { "rt_27.9e",    0x020000UL, 0xec6edc0fUL, ZZC_RK_GFX_B,         0, 0, 0, 0x300004UL },
    { "rt_20.9c",    0x020000UL, 0x4fe52659UL, ZZC_RK_GFX_B,         1, 0, 0, 0x300004UL },
    { "rt_29.11e",   0x020000UL, 0x8fa77f9fUL, ZZC_RK_GFX_B,         2, 0, 0, 0x300004UL },
    { "rt_22.11c",   0x020000UL, 0x228a0d4aUL, ZZC_RK_GFX_B,         3, 0, 0, 0x300004UL },
    { "rt_23.13b",   0x010000UL, 0xabfca165UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "rt_30.12c",   0x020000UL, 0x26b211abUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "rt_31.13c",   0x020000UL, 0xdbe64ad0UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t wonder3_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t wonder3_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t wonder3_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t wonder3_dip3[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t wonder3_dip4[] = { { 0x03, "1" }, { 0x02, "2" }, { 0x01, "3" }, { 0x00, "5" } };
static const zzc_dip_choice_t wonder3_dip5[] = { { 0x0c, "Easy" }, { 0x08, "Normal" }, { 0x04, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t wonder3_dip6[] = { { 0x30, "1" }, { 0x20, "2" }, { 0x10, "3" }, { 0x00, "5" } };
static const zzc_dip_choice_t wonder3_dip7[] = { { 0xc0, "Easy" }, { 0x80, "Normal" }, { 0x40, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t wonder3_dip8[] = { { 0x03, "1" }, { 0x02, "2" }, { 0x01, "3" }, { 0x00, "5" } };
static const zzc_dip_choice_t wonder3_dip9[] = { { 0x0c, "Easy" }, { 0x08, "Normal" }, { 0x04, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t wonder3_dip10[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t wonder3_dip11[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t wonder3_dip12[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t wonder3_dip13[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t wonder3_dips[] = {
    { "Coin A",                        0, 0x07, 8, wonder3_dip0 },
    { "Coin B",                        0, 0x38, 8, wonder3_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, wonder3_dip2 },
    { "Freeze",                        0, 0x80, 2, wonder3_dip3 },
    { "Lives (Midnight Wanderers)",    1, 0x03, 4, wonder3_dip4 },
    { "Difficulty (Midnight Wanderers)", 1, 0x0c, 4, wonder3_dip5 },
    { "Lives (Chariot)",               1, 0x30, 4, wonder3_dip6 },
    { "Difficulty (Chariot)",          1, 0xc0, 4, wonder3_dip7 },
    { "Lives (Don't Pull)",            2, 0x03, 4, wonder3_dip8 },
    { "Difficulty (Don't Pull)",       2, 0x0c, 4, wonder3_dip9 },
    { "Flip Screen",                   2, 0x10, 2, wonder3_dip10 },
    { "Demo Sounds",                   2, 0x20, 2, wonder3_dip11 },
    { "Allow Continue",                2, 0x40, 2, wonder3_dip12 },
    { "Game Mode",                     2, 0x80, 2, wonder3_dip13 }
};

/* ---- A2b: revisions of 1941 and Mercs ---- */
/* ===========================================================================================
 * 1941: Counter Attack (World) - MAME / FB Alpha set "1941r1".
 *   MAME cps1.cpp   : ROM_START( 1941r1 ), cps1_10MHz, INPUT_PORTS_START( 1941 ), ROT270
 *   MAME cps1_v.cpp : {"1941r1", CPS_B_05, mapper_YI24B}
 *   FB Alpha 2012   : driver "1941r1" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_05/mapper_YI24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t c1941r1_roms[] = {
    { "41e_30.11f",  0x020000UL, 0x9deb1e75UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "41e_35.11h",  0x020000UL, 0xd63942b3UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "41e_31.12f",  0x020000UL, 0xdf201112UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "41e_36.12h",  0x020000UL, 0x816a818fUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "41-32m.8h",   0x080000UL, 0x4e9648caUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "41-5m.7a",    0x080000UL, 0x01d1cb11UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "41-7m.9a",    0x080000UL, 0xaeaa3509UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "41-1m.3a",    0x080000UL, 0xff77985aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "41-3m.5a",    0x080000UL, 0x983be58fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "41_9.12b",    0x010000UL, 0x0f9d8527UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "41_18.11c",   0x020000UL, 0xd1f15aebUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "41_19.12c",   0x020000UL, 0x15aec3a6UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t c1941r1_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t c1941r1_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t c1941r1_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941r1_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t c1941r1_dip4[] = { { 0x18, "More Slowly" }, { 0x10, "Slowly" }, { 0x08, "Quickly" }, { 0x00, "More Quickly" } };
static const zzc_dip_choice_t c1941r1_dip5[] = { { 0x60, "Very Slow" }, { 0x40, "Slow" }, { 0x20, "Fast" }, { 0x00, "Very Fast" } };
static const zzc_dip_choice_t c1941r1_dip6[] = { { 0x80, "3 Bars" }, { 0x00, "4 Bars" } };
static const zzc_dip_choice_t c1941r1_dip7[] = { { 0x00, "Off" }, { 0x01, "On" } };
static const zzc_dip_choice_t c1941r1_dip8[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941r1_dip9[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941r1_dip10[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941r1_dip11[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941r1_dip12[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t c1941r1_dip13[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t c1941r1_dips[] = {
    { "Coin A",                        0, 0x07, 8, c1941r1_dip0 },
    { "Coin B",                        0, 0x38, 8, c1941r1_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, c1941r1_dip2 },
    { "Difficulty",                    1, 0x07, 8, c1941r1_dip3 },
    { "Level Up Timer",                1, 0x18, 4, c1941r1_dip4 },
    { "Bullet's Speed",                1, 0x60, 4, c1941r1_dip5 },
    { "Initial Vitality",              1, 0x80, 2, c1941r1_dip6 },
    { "Throttle Game Speed",           2, 0x01, 2, c1941r1_dip7 },
    { "Free Play",                     2, 0x04, 2, c1941r1_dip8 },
    { "Freeze",                        2, 0x08, 2, c1941r1_dip9 },
    { "Flip Screen",                   2, 0x10, 2, c1941r1_dip10 },
    { "Demo Sounds",                   2, 0x20, 2, c1941r1_dip11 },
    { "Allow Continue",                2, 0x40, 2, c1941r1_dip12 },
    { "Game Mode",                     2, 0x80, 2, c1941r1_dip13 }
};

/* ===========================================================================================
 * 1941: Counter Attack (USA 900227) - MAME / FB Alpha set "1941u".
 *   MAME cps1.cpp   : ROM_START( 1941u ), cps1_10MHz, INPUT_PORTS_START( 1941 ), ROT270
 *   MAME cps1_v.cpp : {"1941u", CPS_B_05, mapper_YI24B}
 *   FB Alpha 2012   : driver "1941u" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_05/mapper_YI24B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t c1941u_roms[] = {
    { "41u_30.11f",  0x020000UL, 0xbe5439d0UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "41u_35.11h",  0x020000UL, 0x6ac96595UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "41u_31.12f",  0x020000UL, 0x9811d6ebUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "41u_36.12h",  0x020000UL, 0xa87e6137UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "41-32m.8h",   0x080000UL, 0x4e9648caUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "41-5m.7a",    0x080000UL, 0x01d1cb11UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "41-7m.9a",    0x080000UL, 0xaeaa3509UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "41-1m.3a",    0x080000UL, 0xff77985aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "41-3m.5a",    0x080000UL, 0x983be58fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "41_9.12b",    0x010000UL, 0x0f9d8527UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "41e_18.11c",  0x020000UL, 0xd1f15aebUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "41_19.12c",   0x020000UL, 0x15aec3a6UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t c1941u_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t c1941u_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t c1941u_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941u_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t c1941u_dip4[] = { { 0x18, "More Slowly" }, { 0x10, "Slowly" }, { 0x08, "Quickly" }, { 0x00, "More Quickly" } };
static const zzc_dip_choice_t c1941u_dip5[] = { { 0x60, "Very Slow" }, { 0x40, "Slow" }, { 0x20, "Fast" }, { 0x00, "Very Fast" } };
static const zzc_dip_choice_t c1941u_dip6[] = { { 0x80, "3 Bars" }, { 0x00, "4 Bars" } };
static const zzc_dip_choice_t c1941u_dip7[] = { { 0x00, "Off" }, { 0x01, "On" } };
static const zzc_dip_choice_t c1941u_dip8[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941u_dip9[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941u_dip10[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941u_dip11[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941u_dip12[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t c1941u_dip13[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t c1941u_dips[] = {
    { "Coin A",                        0, 0x07, 8, c1941u_dip0 },
    { "Coin B",                        0, 0x38, 8, c1941u_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, c1941u_dip2 },
    { "Difficulty",                    1, 0x07, 8, c1941u_dip3 },
    { "Level Up Timer",                1, 0x18, 4, c1941u_dip4 },
    { "Bullet's Speed",                1, 0x60, 4, c1941u_dip5 },
    { "Initial Vitality",              1, 0x80, 2, c1941u_dip6 },
    { "Throttle Game Speed",           2, 0x01, 2, c1941u_dip7 },
    { "Free Play",                     2, 0x04, 2, c1941u_dip8 },
    { "Freeze",                        2, 0x08, 2, c1941u_dip9 },
    { "Flip Screen",                   2, 0x10, 2, c1941u_dip10 },
    { "Demo Sounds",                   2, 0x20, 2, c1941u_dip11 },
    { "Allow Continue",                2, 0x40, 2, c1941u_dip12 },
    { "Game Mode",                     2, 0x80, 2, c1941u_dip13 }
};

/* ===========================================================================================
 * 1941: Counter Attack (Japan) - MAME / FB Alpha set "1941j".
 *   MAME cps1.cpp   : ROM_START( 1941j ), cps1_10MHz, INPUT_PORTS_START( 1941 ), ROT270
 *   MAME cps1_v.cpp : {"1941j", CPS_B_05, mapper_YI24B}
 *   FB Alpha 2012   : driver "1941j" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_05/mapper_YI24B
 *   Mapper: mapper_YI22B (MAME) = mapper_YI24B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t c1941j_roms[] = {
    { "41_36.12f",   0x020000UL, 0x7fbd42abUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "41_42.12h",   0x020000UL, 0xc7781f89UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "41_37.13f",   0x020000UL, 0xc6464b0bUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "41_43.13h",   0x020000UL, 0x440fc0b5UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "41_34.10f",   0x020000UL, 0xb5f341ecUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "41_40.10h",   0x020000UL, 0x3979837dUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "41_35.11f",   0x020000UL, 0x95cc979aUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "41_41.11h",   0x020000UL, 0x57496819UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "41_09.4b",    0x020000UL, 0xbe1b6bc2UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "41_01.4a",    0x020000UL, 0xd8946fc1UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "41_13.9b",    0x020000UL, 0x2e06d0ecUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "41_05.9a",    0x020000UL, 0xd8ba28e0UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "41_24.5e",    0x020000UL, 0x5aa43ceeUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "41_17.5c",    0x020000UL, 0xbbeff902UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "41_38.8h",    0x020000UL, 0x8889c0aaUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "41_32.8f",    0x020000UL, 0xf0168249UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "41_10.5b",    0x020000UL, 0xb7eb6a6dUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "41_02.5a",    0x020000UL, 0x802e8153UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "41_14.10b",   0x020000UL, 0x5a33f676UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "41_06.10a",   0x020000UL, 0x4e53650bUL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "41_25.7e",    0x020000UL, 0x94add360UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "41_18.7c",    0x020000UL, 0xa5e1c1f3UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "41_39.9h",    0x020000UL, 0x5b5c3949UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "41_33.9f",    0x020000UL, 0x7a31b0e2UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "41_23.13b",   0x010000UL, 0x0f9d8527UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "41_30.12c",   0x020000UL, 0xd1f15aebUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "41_31.13c",   0x020000UL, 0x15aec3a6UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t c1941j_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t c1941j_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t c1941j_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941j_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t c1941j_dip4[] = { { 0x18, "More Slowly" }, { 0x10, "Slowly" }, { 0x08, "Quickly" }, { 0x00, "More Quickly" } };
static const zzc_dip_choice_t c1941j_dip5[] = { { 0x60, "Very Slow" }, { 0x40, "Slow" }, { 0x20, "Fast" }, { 0x00, "Very Fast" } };
static const zzc_dip_choice_t c1941j_dip6[] = { { 0x80, "3 Bars" }, { 0x00, "4 Bars" } };
static const zzc_dip_choice_t c1941j_dip7[] = { { 0x00, "Off" }, { 0x01, "On" } };
static const zzc_dip_choice_t c1941j_dip8[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941j_dip9[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941j_dip10[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941j_dip11[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t c1941j_dip12[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t c1941j_dip13[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t c1941j_dips[] = {
    { "Coin A",                        0, 0x07, 8, c1941j_dip0 },
    { "Coin B",                        0, 0x38, 8, c1941j_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, c1941j_dip2 },
    { "Difficulty",                    1, 0x07, 8, c1941j_dip3 },
    { "Level Up Timer",                1, 0x18, 4, c1941j_dip4 },
    { "Bullet's Speed",                1, 0x60, 4, c1941j_dip5 },
    { "Initial Vitality",              1, 0x80, 2, c1941j_dip6 },
    { "Throttle Game Speed",           2, 0x01, 2, c1941j_dip7 },
    { "Free Play",                     2, 0x04, 2, c1941j_dip8 },
    { "Freeze",                        2, 0x08, 2, c1941j_dip9 },
    { "Flip Screen",                   2, 0x10, 2, c1941j_dip10 },
    { "Demo Sounds",                   2, 0x20, 2, c1941j_dip11 },
    { "Allow Continue",                2, 0x40, 2, c1941j_dip12 },
    { "Game Mode",                     2, 0x80, 2, c1941j_dip13 }
};

/* ===========================================================================================
 * Mercs (USA 900608) - MAME / FB Alpha set "mercsu".
 *   MAME cps1.cpp   : ROM_START( mercsu ), cps1_10MHz, INPUT_PORTS_START( mercs ), ROT270
 *   MAME cps1_v.cpp : {"mercsu", CPS_B_12, mapper_O224B}
 *   FB Alpha 2012   : driver "mercsu" (same ROM set by CRC32), init MercsInit, ConfigTable CPS_B_12/mapper_O224B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t mercsu_roms[] = {
    { "so2_30a.11f", 0x020000UL, 0xe4e725d7UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "so2_35a.11h", 0x020000UL, 0xe7843445UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "so2_31a.12f", 0x020000UL, 0xc0b91deaUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "so2_36a.12h", 0x020000UL, 0x591edf6cUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "so2-32m.8h",  0x080000UL, 0x2eb5cf0cUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "so2-6m.8a",   0x080000UL, 0xaa6102afUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "so2-8m.10a",  0x080000UL, 0x839e6869UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "so2-2m.4a",   0x080000UL, 0x597c2875UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "so2-4m.6a",   0x080000UL, 0x912a9ca0UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "so2_24.7d",   0x020000UL, 0x3f254efeUL, ZZC_RK_GFX_B,         0, 0, 0, 0x200000UL },
    { "so2_14.7c",   0x020000UL, 0xf5a8905eUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200000UL },
    { "so2_26.9d",   0x020000UL, 0xf3aa5a4aUL, ZZC_RK_GFX_B,         2, 0, 0, 0x200000UL },
    { "so2_16.9c",   0x020000UL, 0xb43cd1a8UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200000UL },
    { "so2_20.3d",   0x020000UL, 0x8ca751a3UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200004UL },
    { "so2_10.3c",   0x020000UL, 0xe9f569fdUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200004UL },
    { "so2_22.5d",   0x020000UL, 0xfce9a377UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200004UL },
    { "so2_12.5c",   0x020000UL, 0xb7df8a06UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200004UL },
    { "so2_09.12b",  0x010000UL, 0xd09d7c7aUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "so2_18.11c",  0x020000UL, 0xbbea1643UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "so2_19.12c",  0x020000UL, 0xac58aa71UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t mercsu_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t mercsu_dip1[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mercsu_dip2[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t mercsu_dip3[] = { { 0x00, "1" }, { 0x08, "3" } };
static const zzc_dip_choice_t mercsu_dip4[] = { { 0x00, "2 Players" }, { 0x10, "3 Players" } };
static const zzc_dip_choice_t mercsu_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mercsu_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mercsu_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mercsu_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t mercsu_dip9[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_t mercsu_dips[] = {
    { "Coinage",                       0, 0x07, 8, mercsu_dip0 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, mercsu_dip1 },
    { "Difficulty",                    1, 0x07, 8, mercsu_dip2 },
    { "Coin Slots",                    1, 0x08, 2, mercsu_dip3 },
    { "Play Mode",                     1, 0x10, 2, mercsu_dip4 },
    { "Freeze",                        2, 0x08, 2, mercsu_dip5 },
    { "Flip Screen",                   2, 0x10, 2, mercsu_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, mercsu_dip7 },
    { "Allow Continue",                2, 0x40, 2, mercsu_dip8 },
    { "Service Mode",                  2, 0x80, 2, mercsu_dip9 }
};

/* ===========================================================================================
 * Mercs (USA 900302) - MAME / FB Alpha set "mercsur1".
 *   MAME cps1.cpp   : ROM_START( mercsur1 ), cps1_10MHz, INPUT_PORTS_START( mercs ), ROT270
 *   MAME cps1_v.cpp : {"mercsur1", CPS_B_12, mapper_O224B}
 *   FB Alpha 2012   : driver "mercsur1" (same ROM set by CRC32), init MercsInit, ConfigTable CPS_B_12/mapper_O224B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t mercsur1_roms[] = {
    { "so2_30.11f",  0x020000UL, 0xe17f9bf7UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "so2_35.11h",  0x020000UL, 0x4477df61UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "so2_31.12f",  0x020000UL, 0x51204d36UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "so2_36.12h",  0x020000UL, 0x9cfba8b4UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "so2-32m.8h",  0x080000UL, 0x2eb5cf0cUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "so2-6m.8a",   0x080000UL, 0xaa6102afUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "so2-8m.10a",  0x080000UL, 0x839e6869UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "so2-2m.4a",   0x080000UL, 0x597c2875UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "so2-4m.6a",   0x080000UL, 0x912a9ca0UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "so2_24.7d",   0x020000UL, 0x3f254efeUL, ZZC_RK_GFX_B,         0, 0, 0, 0x200000UL },
    { "so2_14.7c",   0x020000UL, 0xf5a8905eUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200000UL },
    { "so2_26.9d",   0x020000UL, 0xf3aa5a4aUL, ZZC_RK_GFX_B,         2, 0, 0, 0x200000UL },
    { "so2_16.9c",   0x020000UL, 0xb43cd1a8UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200000UL },
    { "so2_20.3d",   0x020000UL, 0x8ca751a3UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200004UL },
    { "so2_10.3c",   0x020000UL, 0xe9f569fdUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200004UL },
    { "so2_22.5d",   0x020000UL, 0xfce9a377UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200004UL },
    { "so2_12.5c",   0x020000UL, 0xb7df8a06UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200004UL },
    { "so2_09.12b",  0x010000UL, 0xd09d7c7aUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "so2_18.11c",  0x020000UL, 0xbbea1643UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "so2_19.12c",  0x020000UL, 0xac58aa71UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t mercsur1_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t mercsur1_dip1[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mercsur1_dip2[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t mercsur1_dip3[] = { { 0x00, "1" }, { 0x08, "3" } };
static const zzc_dip_choice_t mercsur1_dip4[] = { { 0x00, "2 Players" }, { 0x10, "3 Players" } };
static const zzc_dip_choice_t mercsur1_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mercsur1_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mercsur1_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mercsur1_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t mercsur1_dip9[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_t mercsur1_dips[] = {
    { "Coinage",                       0, 0x07, 8, mercsur1_dip0 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, mercsur1_dip1 },
    { "Difficulty",                    1, 0x07, 8, mercsur1_dip2 },
    { "Coin Slots",                    1, 0x08, 2, mercsur1_dip3 },
    { "Play Mode",                     1, 0x10, 2, mercsur1_dip4 },
    { "Freeze",                        2, 0x08, 2, mercsur1_dip5 },
    { "Flip Screen",                   2, 0x10, 2, mercsur1_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, mercsur1_dip7 },
    { "Allow Continue",                2, 0x40, 2, mercsur1_dip8 },
    { "Service Mode",                  2, 0x80, 2, mercsur1_dip9 }
};

/* ===========================================================================================
 * Senjou no Ookami II (Japan 900302) - MAME / FB Alpha set "mercsj".
 *   MAME cps1.cpp   : ROM_START( mercsj ), cps1_10MHz, INPUT_PORTS_START( mercs ), ROT270
 *   MAME cps1_v.cpp : {"mercsj", CPS_B_12, mapper_O224B}
 *   FB Alpha 2012   : driver "mercsj" (same ROM set by CRC32), init MercsInit, ConfigTable CPS_B_12/mapper_O224B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t mercsj_roms[] = {
    { "so2_36.12f",  0x020000UL, 0xe17f9bf7UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "so2_42.12h",  0x020000UL, 0x2c3884c6UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "so2_37.13f",  0x020000UL, 0x51204d36UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "so2_43.13h",  0x020000UL, 0x9cfba8b4UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "so2_34.10f",  0x020000UL, 0xb8dae95fUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "so2_40.10h",  0x020000UL, 0xde37771cUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "so2_35.11f",  0x020000UL, 0x7d24394dUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "so2_41.11h",  0x020000UL, 0x914f85e0UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "so2_09.4b",   0x020000UL, 0x690c261dUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "so2_01.4a",   0x020000UL, 0x31fd2715UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "so2_13.9b",   0x020000UL, 0xb5e48282UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "so2_05.9a",   0x020000UL, 0x54bed82cUL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "so2_24.5e",   0x020000UL, 0x78b6f0cbUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "so2_17.5c",   0x020000UL, 0xe78bb308UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "so2_38.8h",   0x020000UL, 0x0010a9a2UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "so2_32.8f",   0x020000UL, 0x75dffc9aUL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "so2_10.5b",   0x020000UL, 0x2f871714UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "so2_02.5a",   0x020000UL, 0xb4b2a0b7UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "so2_14.10b",  0x020000UL, 0x737a744bUL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "so2_06.10a",  0x020000UL, 0x9d756f51UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "so2_25.7e",   0x020000UL, 0x6d0e05d6UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "so2_18.7c",   0x020000UL, 0x96f61f4eUL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "so2_39.9h",   0x020000UL, 0xd52ba336UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "so2_33.9f",   0x020000UL, 0x39b90d25UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "so2_11.7b",   0x020000UL, 0x3f254efeUL, ZZC_RK_GFX_B,         0, 0, 0, 0x200000UL },
    { "so2_03.7a",   0x020000UL, 0xf5a8905eUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200000UL },
    { "so2_15.11b",  0x020000UL, 0xf3aa5a4aUL, ZZC_RK_GFX_B,         2, 0, 0, 0x200000UL },
    { "so2_07.11a",  0x020000UL, 0xb43cd1a8UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200000UL },
    { "so2_26.8e",   0x020000UL, 0x8ca751a3UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200004UL },
    { "so2_19.8c",   0x020000UL, 0xe9f569fdUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200004UL },
    { "so2_28.10e",  0x020000UL, 0xfce9a377UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200004UL },
    { "so2_21.10c",  0x020000UL, 0xb7df8a06UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200004UL },
    { "so2_23.13b",  0x010000UL, 0xd09d7c7aUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "so2_30.12c",  0x020000UL, 0xbbea1643UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "so2_31.13c",  0x020000UL, 0xac58aa71UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t mercsj_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t mercsj_dip1[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mercsj_dip2[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t mercsj_dip3[] = { { 0x00, "1" }, { 0x08, "3" } };
static const zzc_dip_choice_t mercsj_dip4[] = { { 0x00, "2 Players" }, { 0x10, "3 Players" } };
static const zzc_dip_choice_t mercsj_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mercsj_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mercsj_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t mercsj_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t mercsj_dip9[] = { { 0x80, "Off" }, { 0x00, "On" } };
static const zzc_dip_t mercsj_dips[] = {
    { "Coinage",                       0, 0x07, 8, mercsj_dip0 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, mercsj_dip1 },
    { "Difficulty",                    1, 0x07, 8, mercsj_dip2 },
    { "Coin Slots",                    1, 0x08, 2, mercsj_dip3 },
    { "Play Mode",                     1, 0x10, 2, mercsj_dip4 },
    { "Freeze",                        2, 0x08, 2, mercsj_dip5 },
    { "Flip Screen",                   2, 0x10, 2, mercsj_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, mercsj_dip7 },
    { "Allow Continue",                2, 0x40, 2, mercsj_dip8 },
    { "Service Mode",                  2, 0x80, 2, mercsj_dip9 }
};

/* ------------------------------------------------------------------------------------------ */
/* ===========================================================================================
 * The King of Dragons (World 910805) - MAME / FB Alpha set "kod" (parent).
 *   MAME cps1.cpp   : ROM_START( kod ), cps1_10MHz, INPUT_PORTS_START( kod ), ROT0
 *   MAME cps1_v.cpp : {"kod", CPS_B_21_BT2, mapper_KD29B}
 *   FB Alpha 2012   : driver "kod" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT2/mapper_KD29B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t kod_roms[] = {
    { "kde_30a.11e", 0x020000UL, 0xfcb5efe2UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "kde_37a.11f", 0x020000UL, 0xf22e5266UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "kde_31a.12e", 0x020000UL, 0xc710d722UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "kde_38a.12f", 0x020000UL, 0x57d6ed3aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "kd_28.9e",    0x020000UL, 0x9367bcd9UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "kd_35.9f",    0x020000UL, 0x4ca6a48aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "kd_29.10e",   0x020000UL, 0x0360fa72UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "kd_36a.10f",  0x020000UL, 0x95a3cef8UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "kd-5m.4a",    0x080000UL, 0xe45b8701UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "kd-7m.6a",    0x080000UL, 0xa7750322UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "kd-1m.3a",    0x080000UL, 0x5f74bf78UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "kd-3m.5a",    0x080000UL, 0x5e5303bfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "kd-6m.4c",    0x080000UL, 0x113358f3UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "kd-8m.6c",    0x080000UL, 0x38853c44UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "kd-2m.3c",    0x080000UL, 0x9ef36604UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "kd-4m.5c",    0x080000UL, 0x402b9b4fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "kd_9.12a",    0x010000UL, 0xbac6ec26UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "kd_18.11c",   0x020000UL, 0x4c63181dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "kd_19.12c",   0x020000UL, 0x92941b80UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t kod_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t kod_dip1[] = { { 0x00, "1" }, { 0x08, "3" } };
static const zzc_dip_choice_t kod_dip2[] = { { 0x00, "2 Players" }, { 0x10, "3 Players" } };
static const zzc_dip_choice_t kod_dip3[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kod_dip4[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t kod_dip5[] = { { 0x30, "1" }, { 0x38, "2" }, { 0x28, "3" }, { 0x20, "4" }, { 0x18, "5" }, { 0x10, "6" }, { 0x08, "7" }, { 0x00, "8" } };
static const zzc_dip_choice_t kod_dip6[] = { { 0x80, "80k and every 400k" }, { 0x40, "160k and every 450k" }, { 0xc0, "200k and every 450k" }, { 0x00, "None" } };
static const zzc_dip_choice_t kod_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kod_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kod_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kod_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kod_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t kod_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t kod_dips[] = {
    { "Coinage",                       0, 0x07, 8, kod_dip0 },
    { "Coin Slots",                    0, 0x08, 2, kod_dip1 },
    { "Play Mode",                     0, 0x10, 2, kod_dip2 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, kod_dip3 },
    { "Difficulty",                    1, 0x07, 8, kod_dip4 },
    { "Lives",                         1, 0x38, 8, kod_dip5 },
    { "Bonus Life",                    1, 0xc0, 4, kod_dip6 },
    { "Free Play",                     2, 0x04, 2, kod_dip7 },
    { "Freeze",                        2, 0x08, 2, kod_dip8 },
    { "Flip Screen",                   2, 0x10, 2, kod_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, kod_dip10 },
    { "Allow Continue",                2, 0x40, 2, kod_dip11 },
    { "Game Mode",                     2, 0x80, 2, kod_dip12 }
};

/* ===========================================================================================
 * The King of Dragons (World 910711) - MAME / FB Alpha set "kodr1".
 *   MAME cps1.cpp   : ROM_START( kodr1 ), cps1_10MHz, INPUT_PORTS_START( kodr1 ), ROT0
 *   MAME cps1_v.cpp : {"kodr1", CPS_B_21_BT2, mapper_KD29B}
 *   FB Alpha 2012   : driver "kodr1" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT2/mapper_KD29B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t kodr1_roms[] = {
    { "kde_30.11e",  0x020000UL, 0xc7414fd4UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "kde_37.11f",  0x020000UL, 0xa5bf40d2UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "kde_31.12e",  0x020000UL, 0x1fffc7bdUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "kde_38.12f",  0x020000UL, 0x89e57a82UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "kde_28.9e",   0x020000UL, 0x9367bcd9UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "kde_35.9f",   0x020000UL, 0x4ca6a48aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "kde_29.10e",  0x020000UL, 0x6a0ba878UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "kde_36.10f",  0x020000UL, 0xb509b39dUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "kd-5m.4a",    0x080000UL, 0xe45b8701UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "kd-7m.6a",    0x080000UL, 0xa7750322UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "kd-1m.3a",    0x080000UL, 0x5f74bf78UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "kd-3m.5a",    0x080000UL, 0x5e5303bfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "kd-6m.4c",    0x080000UL, 0x113358f3UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "kd-8m.6c",    0x080000UL, 0x38853c44UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "kd-2m.3c",    0x080000UL, 0x9ef36604UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "kd-4m.5c",    0x080000UL, 0x402b9b4fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "kd_9.12a",    0x010000UL, 0xf5514510UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "kd_18.11c",   0x020000UL, 0x69ecb2c8UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "kd_19.12c",   0x020000UL, 0x02d851c1UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t kodr1_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t kodr1_dip1[] = { { 0x00, "1" }, { 0x08, "3" } };
static const zzc_dip_choice_t kodr1_dip2[] = { { 0x00, "2 Players" }, { 0x10, "3 Players" } };
static const zzc_dip_choice_t kodr1_dip3[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodr1_dip4[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t kodr1_dip5[] = { { 0x30, "1" }, { 0x38, "2" }, { 0x28, "3" }, { 0x20, "4" }, { 0x18, "5" }, { 0x10, "6" }, { 0x08, "7" }, { 0x00, "8" } };
static const zzc_dip_choice_t kodr1_dip6[] = { { 0x80, "80k and every 400k" }, { 0xc0, "100k and every 450k" }, { 0x40, "160k and every 450k" }, { 0x00, "None" } };
static const zzc_dip_choice_t kodr1_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodr1_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodr1_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodr1_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodr1_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t kodr1_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t kodr1_dips[] = {
    { "Coinage",                       0, 0x07, 8, kodr1_dip0 },
    { "Coin Slots",                    0, 0x08, 2, kodr1_dip1 },
    { "Play Mode",                     0, 0x10, 2, kodr1_dip2 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, kodr1_dip3 },
    { "Difficulty",                    1, 0x07, 8, kodr1_dip4 },
    { "Lives",                         1, 0x38, 8, kodr1_dip5 },
    { "Bonus Life",                    1, 0xc0, 4, kodr1_dip6 },
    { "Free Play",                     2, 0x04, 2, kodr1_dip7 },
    { "Freeze",                        2, 0x08, 2, kodr1_dip8 },
    { "Flip Screen",                   2, 0x10, 2, kodr1_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, kodr1_dip10 },
    { "Allow Continue",                2, 0x40, 2, kodr1_dip11 },
    { "Game Mode",                     2, 0x80, 2, kodr1_dip12 }
};

/* ===========================================================================================
 * The King of Dragons (World 910731) - MAME / FB Alpha set "kodr2".
 *   MAME cps1.cpp   : ROM_START( kodr2 ), cps1_10MHz, INPUT_PORTS_START( kodr1 ), ROT0
 *   MAME cps1_v.cpp : {"kodr2", CPS_B_21_BT2, mapper_KD29B}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "kod" (init DrvInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t kodr2_roms[] = {
    { "kde_30.11e",  0x020000UL, 0xf8dc4ce3UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "kde_37.11f",  0x020000UL, 0xd1276c1cUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "kde_31.12e",  0x020000UL, 0x309debd8UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "kde_38.12f",  0x020000UL, 0x76cd5738UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "kd_28.9e",    0x020000UL, 0x9367bcd9UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "kd_35.9f",    0x020000UL, 0x4ca6a48aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "kd_29.10e",   0x020000UL, 0x0360fa72UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "kd_36.10f",   0x020000UL, 0x3c66c32bUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "kd-5m.4a",    0x080000UL, 0xe45b8701UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "kd-7m.6a",    0x080000UL, 0xa7750322UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "kd-1m.3a",    0x080000UL, 0x5f74bf78UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "kd-3m.5a",    0x080000UL, 0x5e5303bfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "kd-6m.4c",    0x080000UL, 0x113358f3UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "kd-8m.6c",    0x080000UL, 0x38853c44UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "kd-2m.3c",    0x080000UL, 0x9ef36604UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "kd-4m.5c",    0x080000UL, 0x402b9b4fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "kd_9.12a",    0x010000UL, 0xbac6ec26UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "kd_18.11c",   0x020000UL, 0x4c63181dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "kd_19.12c",   0x020000UL, 0x92941b80UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t kodr2_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t kodr2_dip1[] = { { 0x00, "1" }, { 0x08, "3" } };
static const zzc_dip_choice_t kodr2_dip2[] = { { 0x00, "2 Players" }, { 0x10, "3 Players" } };
static const zzc_dip_choice_t kodr2_dip3[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodr2_dip4[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t kodr2_dip5[] = { { 0x30, "1" }, { 0x38, "2" }, { 0x28, "3" }, { 0x20, "4" }, { 0x18, "5" }, { 0x10, "6" }, { 0x08, "7" }, { 0x00, "8" } };
static const zzc_dip_choice_t kodr2_dip6[] = { { 0x80, "80k and every 400k" }, { 0xc0, "100k and every 450k" }, { 0x40, "160k and every 450k" }, { 0x00, "None" } };
static const zzc_dip_choice_t kodr2_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodr2_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodr2_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodr2_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodr2_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t kodr2_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t kodr2_dips[] = {
    { "Coinage",                       0, 0x07, 8, kodr2_dip0 },
    { "Coin Slots",                    0, 0x08, 2, kodr2_dip1 },
    { "Play Mode",                     0, 0x10, 2, kodr2_dip2 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, kodr2_dip3 },
    { "Difficulty",                    1, 0x07, 8, kodr2_dip4 },
    { "Lives",                         1, 0x38, 8, kodr2_dip5 },
    { "Bonus Life",                    1, 0xc0, 4, kodr2_dip6 },
    { "Free Play",                     2, 0x04, 2, kodr2_dip7 },
    { "Freeze",                        2, 0x08, 2, kodr2_dip8 },
    { "Flip Screen",                   2, 0x10, 2, kodr2_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, kodr2_dip10 },
    { "Allow Continue",                2, 0x40, 2, kodr2_dip11 },
    { "Game Mode",                     2, 0x80, 2, kodr2_dip12 }
};

/* ===========================================================================================
 * The King of Dragons (USA 910910) - MAME / FB Alpha set "kodu".
 *   MAME cps1.cpp   : ROM_START( kodu ), cps1_10MHz, INPUT_PORTS_START( kod ), ROT0
 *   MAME cps1_v.cpp : {"kodu", CPS_B_21_BT2, mapper_KD29B}
 *   FB Alpha 2012   : driver "kodu" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT2/mapper_KD29B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t kodu_roms[] = {
    { "kdu_30b.11e", 0x020000UL, 0x825817f9UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "kdu_37b.11f", 0x020000UL, 0xd2422dfbUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "kdu_31b.12e", 0x020000UL, 0x9af36039UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "kdu_38b.12f", 0x020000UL, 0xbe8405a1UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "kdu_28.9e",   0x020000UL, 0x9367bcd9UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "kdu_35.9f",   0x020000UL, 0x4ca6a48aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "kdu_29.10e",  0x020000UL, 0x0360fa72UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "kdu_36a.10f", 0x020000UL, 0x95a3cef8UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "kd-5m.4a",    0x080000UL, 0xe45b8701UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "kd-7m.6a",    0x080000UL, 0xa7750322UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "kd-1m.3a",    0x080000UL, 0x5f74bf78UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "kd-3m.5a",    0x080000UL, 0x5e5303bfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "kd-6m.4c",    0x080000UL, 0x113358f3UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "kd-8m.6c",    0x080000UL, 0x38853c44UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "kd-2m.3c",    0x080000UL, 0x9ef36604UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "kd-4m.5c",    0x080000UL, 0x402b9b4fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "kd_09.12a",   0x010000UL, 0xbac6ec26UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "kd_18.11c",   0x020000UL, 0x4c63181dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "kd_19.12c",   0x020000UL, 0x92941b80UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t kodu_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t kodu_dip1[] = { { 0x00, "1" }, { 0x08, "3" } };
static const zzc_dip_choice_t kodu_dip2[] = { { 0x00, "2 Players" }, { 0x10, "3 Players" } };
static const zzc_dip_choice_t kodu_dip3[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodu_dip4[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t kodu_dip5[] = { { 0x30, "1" }, { 0x38, "2" }, { 0x28, "3" }, { 0x20, "4" }, { 0x18, "5" }, { 0x10, "6" }, { 0x08, "7" }, { 0x00, "8" } };
static const zzc_dip_choice_t kodu_dip6[] = { { 0x80, "80k and every 400k" }, { 0x40, "160k and every 450k" }, { 0xc0, "200k and every 450k" }, { 0x00, "None" } };
static const zzc_dip_choice_t kodu_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodu_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodu_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodu_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodu_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t kodu_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t kodu_dips[] = {
    { "Coinage",                       0, 0x07, 8, kodu_dip0 },
    { "Coin Slots",                    0, 0x08, 2, kodu_dip1 },
    { "Play Mode",                     0, 0x10, 2, kodu_dip2 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, kodu_dip3 },
    { "Difficulty",                    1, 0x07, 8, kodu_dip4 },
    { "Lives",                         1, 0x38, 8, kodu_dip5 },
    { "Bonus Life",                    1, 0xc0, 4, kodu_dip6 },
    { "Free Play",                     2, 0x04, 2, kodu_dip7 },
    { "Freeze",                        2, 0x08, 2, kodu_dip8 },
    { "Flip Screen",                   2, 0x10, 2, kodu_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, kodu_dip10 },
    { "Allow Continue",                2, 0x40, 2, kodu_dip11 },
    { "Game Mode",                     2, 0x80, 2, kodu_dip12 }
};

/* ===========================================================================================
 * The King of Dragons (Japan 910805, B-Board 90629B-3) - MAME / FB Alpha set "kodj".
 *   MAME cps1.cpp   : ROM_START( kodj ), cps1_10MHz, INPUT_PORTS_START( kod ), ROT0
 *   MAME cps1_v.cpp : {"kodj", CPS_B_21_BT2, mapper_KD29B}
 *   FB Alpha 2012   : driver "kodj" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT2/mapper_KD29B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t kodj_roms[] = {
    { "kdj_30a.11e", 0x020000UL, 0xebc788adUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "kdj_37a.11f", 0x020000UL, 0xe55c3529UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "kdj_31a.12e", 0x020000UL, 0xc710d722UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "kdj_38a.12f", 0x020000UL, 0x57d6ed3aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "kd_33.6f",    0x080000UL, 0x9bd7ad4bUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "kd_06.8a",    0x080000UL, 0xe45b8701UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "kd_08.10a",   0x080000UL, 0xa7750322UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "kd_05.7a",    0x080000UL, 0x5f74bf78UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "kd_07.9a",    0x080000UL, 0x5e5303bfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "kd_15.8c",    0x080000UL, 0x113358f3UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "kd_17.10c",   0x080000UL, 0x38853c44UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "kd_14.7c",    0x080000UL, 0x9ef36604UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "kd_16.9c",    0x080000UL, 0x402b9b4fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "kd_09.12a",   0x010000UL, 0xbac6ec26UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "kd_18.11c",   0x020000UL, 0x4c63181dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "kd_19.12c",   0x020000UL, 0x92941b80UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t kodj_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t kodj_dip1[] = { { 0x00, "1" }, { 0x08, "3" } };
static const zzc_dip_choice_t kodj_dip2[] = { { 0x00, "2 Players" }, { 0x10, "3 Players" } };
static const zzc_dip_choice_t kodj_dip3[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodj_dip4[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t kodj_dip5[] = { { 0x30, "1" }, { 0x38, "2" }, { 0x28, "3" }, { 0x20, "4" }, { 0x18, "5" }, { 0x10, "6" }, { 0x08, "7" }, { 0x00, "8" } };
static const zzc_dip_choice_t kodj_dip6[] = { { 0x80, "80k and every 400k" }, { 0x40, "160k and every 450k" }, { 0xc0, "200k and every 450k" }, { 0x00, "None" } };
static const zzc_dip_choice_t kodj_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodj_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodj_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodj_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodj_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t kodj_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t kodj_dips[] = {
    { "Coinage",                       0, 0x07, 8, kodj_dip0 },
    { "Coin Slots",                    0, 0x08, 2, kodj_dip1 },
    { "Play Mode",                     0, 0x10, 2, kodj_dip2 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, kodj_dip3 },
    { "Difficulty",                    1, 0x07, 8, kodj_dip4 },
    { "Lives",                         1, 0x38, 8, kodj_dip5 },
    { "Bonus Life",                    1, 0xc0, 4, kodj_dip6 },
    { "Free Play",                     2, 0x04, 2, kodj_dip7 },
    { "Freeze",                        2, 0x08, 2, kodj_dip8 },
    { "Flip Screen",                   2, 0x10, 2, kodj_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, kodj_dip10 },
    { "Allow Continue",                2, 0x40, 2, kodj_dip11 },
    { "Game Mode",                     2, 0x80, 2, kodj_dip12 }
};

/* ===========================================================================================
 * The King of Dragons (Japan 910805, B-Board 89625B-1) - MAME / FB Alpha set "kodja".
 *   MAME cps1.cpp   : ROM_START( kodja ), cps1_10MHz, INPUT_PORTS_START( kod ), ROT0
 *   MAME cps1_v.cpp : {"kodja", CPS_B_21_BT2, mapper_KD29B}
 *   FB Alpha 2012   : driver "kodja" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT2/mapper_KD29B
 *   Mapper: mapper_KD22B (MAME) = mapper_KD29B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t kodja_roms[] = {
    { "kdj_36a.12f", 0x020000UL, 0xebc788adUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "kdj_42a.12h", 0x020000UL, 0xe55c3529UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "kdj_37a.13f", 0x020000UL, 0xc710d722UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "kdj_43a.13h", 0x020000UL, 0x57d6ed3aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "kd_34.10f",   0x020000UL, 0x9367bcd9UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "kd_40.10h",   0x020000UL, 0x4ca6a48aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "kd_35.11f",   0x020000UL, 0x0360fa72UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "kd_41a.11h",  0x020000UL, 0x95a3cef8UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "kd_9.4b",     0x020000UL, 0x401a98e3UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "kd_1.4a",     0x020000UL, 0x5894399aUL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "kd_13.9b",    0x020000UL, 0xb6685131UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "kd_5.9a",     0x020000UL, 0xc29b9ab3UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "kd_24.5e",    0x020000UL, 0x97008fdbUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "kd_17.5c",    0x020000UL, 0xdc9a83d3UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "kd_38.8h",    0x020000UL, 0x9c3dd2d1UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "kd_32.8f",    0x020000UL, 0x1b2a802aUL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "kd_10.5b",    0x020000UL, 0xe788ae96UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "kd_2.5a",     0x020000UL, 0xb022e3e3UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "kd_14.10b",   0x020000UL, 0x4840c5efUL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "kd_6.10a",    0x020000UL, 0x519faee4UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "kd_25.7e",    0x020000UL, 0x5d0fa853UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "kd_18.7c",    0x020000UL, 0x6ad3b2bbUL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "kd_39.9h",    0x020000UL, 0xd7920213UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "kd_33.9f",    0x020000UL, 0x65c2bed6UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "kd_11.7b",    0x020000UL, 0x147e3310UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200000UL },
    { "kd_3.7a",     0x020000UL, 0x5d18bc83UL, ZZC_RK_GFX_B,         1, 0, 0, 0x200000UL },
    { "kd_15.11b",   0x020000UL, 0x57359746UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200000UL },
    { "kd_7.11a",    0x020000UL, 0x7fe03079UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200000UL },
    { "kd_26.8e",    0x020000UL, 0x57e5fab5UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200004UL },
    { "kd_19.8c",    0x020000UL, 0xb1f30f7cUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200004UL },
    { "kd_28.10e",   0x020000UL, 0x3a424135UL, ZZC_RK_GFX_B,         2, 0, 0, 0x200004UL },
    { "kd_21.10c",   0x020000UL, 0xce10d2c3UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200004UL },
    { "kd_12.8b",    0x020000UL, 0xa6042aa2UL, ZZC_RK_GFX_B,         0, 0, 0, 0x300000UL },
    { "kd_4.8a",     0x020000UL, 0x0ce0ba30UL, ZZC_RK_GFX_B,         1, 0, 0, 0x300000UL },
    { "kd_16.12b",   0x020000UL, 0x63dcb7e0UL, ZZC_RK_GFX_B,         2, 0, 0, 0x300000UL },
    { "kd_8.12a",    0x020000UL, 0xc69b77aeUL, ZZC_RK_GFX_B,         3, 0, 0, 0x300000UL },
    { "kd_27.9e",    0x020000UL, 0x40d7bfedUL, ZZC_RK_GFX_B,         0, 0, 0, 0x300004UL },
    { "kd_20.9c",    0x020000UL, 0x01c1f399UL, ZZC_RK_GFX_B,         1, 0, 0, 0x300004UL },
    { "kd_29.11e",   0x020000UL, 0xa1eeac03UL, ZZC_RK_GFX_B,         2, 0, 0, 0x300004UL },
    { "kd_22.11c",   0x020000UL, 0x5ade98ebUL, ZZC_RK_GFX_B,         3, 0, 0, 0x300004UL },
    { "kd_23.13b",   0x010000UL, 0xbac6ec26UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "kd_30.12c",   0x020000UL, 0x4c63181dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "kd_31.13c",   0x020000UL, 0x92941b80UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t kodja_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t kodja_dip1[] = { { 0x00, "1" }, { 0x08, "3" } };
static const zzc_dip_choice_t kodja_dip2[] = { { 0x00, "2 Players" }, { 0x10, "3 Players" } };
static const zzc_dip_choice_t kodja_dip3[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodja_dip4[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t kodja_dip5[] = { { 0x30, "1" }, { 0x38, "2" }, { 0x28, "3" }, { 0x20, "4" }, { 0x18, "5" }, { 0x10, "6" }, { 0x08, "7" }, { 0x00, "8" } };
static const zzc_dip_choice_t kodja_dip6[] = { { 0x80, "80k and every 400k" }, { 0x40, "160k and every 450k" }, { 0xc0, "200k and every 450k" }, { 0x00, "None" } };
static const zzc_dip_choice_t kodja_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodja_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodja_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodja_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t kodja_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t kodja_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t kodja_dips[] = {
    { "Coinage",                       0, 0x07, 8, kodja_dip0 },
    { "Coin Slots",                    0, 0x08, 2, kodja_dip1 },
    { "Play Mode",                     0, 0x10, 2, kodja_dip2 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, kodja_dip3 },
    { "Difficulty",                    1, 0x07, 8, kodja_dip4 },
    { "Lives",                         1, 0x38, 8, kodja_dip5 },
    { "Bonus Life",                    1, 0xc0, 4, kodja_dip6 },
    { "Free Play",                     2, 0x04, 2, kodja_dip7 },
    { "Freeze",                        2, 0x08, 2, kodja_dip8 },
    { "Flip Screen",                   2, 0x10, 2, kodja_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, kodja_dip10 },
    { "Allow Continue",                2, 0x40, 2, kodja_dip11 },
    { "Game Mode",                     2, 0x80, 2, kodja_dip12 }
};

/* ===========================================================================================
 * Knights of the Round (World 911127) - MAME / FB Alpha set "knights" (parent).
 *   MAME cps1.cpp   : ROM_START( knights ), cps1_10MHz, INPUT_PORTS_START( knights ), ROT0
 *   MAME cps1_v.cpp : {"knights", CPS_B_21_BT4, mapper_KR63B}
 *   FB Alpha 2012   : driver "knights" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT4/mapper_KR63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t knights_roms[] = {
    { "kr_23e.8f",   0x080000UL, 0x1b3997ebUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "kr_22.7f",    0x080000UL, 0xd0b671a9UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "kr-5m.3a",    0x080000UL, 0x9e36c1a4UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "kr-7m.5a",    0x080000UL, 0xc5832caeUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "kr-1m.4a",    0x080000UL, 0xf095be2dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "kr-3m.6a",    0x080000UL, 0x179dfd96UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "kr-6m.7a",    0x080000UL, 0x1f4298d2UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "kr-8m.9a",    0x080000UL, 0x37fa8751UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "kr-2m.8a",    0x080000UL, 0x0200bc3dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "kr-4m.10a",   0x080000UL, 0x0bb2b4e7UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "kr_09.11a",   0x010000UL, 0x5e44d9eeUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "kr_18.11c",   0x020000UL, 0xda69d15fUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "kr_19.12c",   0x020000UL, 0xbfc654e9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t knights_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t knights_dip1[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knights_dip2[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t knights_dip3[] = { { 0x00, "1 (Easiest)" }, { 0x08, "2" }, { 0x10, "3" }, { 0x38, "4 (Normal)" }, { 0x30, "5" }, { 0x28, "6" }, { 0x20, "7" }, { 0x18, "8 (Hardest)" } };
static const zzc_dip_choice_t knights_dip4[] = { { 0x00, "1" }, { 0x40, "3" } };
static const zzc_dip_choice_t knights_dip5[] = { { 0x00, "2 Players" }, { 0x80, "3 Players" } };
static const zzc_dip_choice_t knights_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t knights_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knights_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knights_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knights_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knights_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t knights_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t knights_dips[] = {
    { "Coinage",                       0, 0x07, 8, knights_dip0 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, knights_dip1 },
    { "Enemy's attack frequency",      1, 0x07, 8, knights_dip2 },
    { "Enemy's attack power",          1, 0x38, 8, knights_dip3 },
    { "Coin Slots",                    1, 0x40, 2, knights_dip4 },
    { "Play Mode",                     1, 0x80, 2, knights_dip5 },
    { "Lives",                         2, 0x03, 4, knights_dip6 },
    { "Free Play",                     2, 0x04, 2, knights_dip7 },
    { "Freeze",                        2, 0x08, 2, knights_dip8 },
    { "Flip Screen",                   2, 0x10, 2, knights_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, knights_dip10 },
    { "Allow Continue",                2, 0x40, 2, knights_dip11 },
    { "Game Mode",                     2, 0x80, 2, knights_dip12 }
};

/* ===========================================================================================
 * Knights of the Round (USA 911127) - MAME / FB Alpha set "knightsu".
 *   MAME cps1.cpp   : ROM_START( knightsu ), cps1_10MHz, INPUT_PORTS_START( knights ), ROT0
 *   MAME cps1_v.cpp : {"knightsu", CPS_B_21_BT4, mapper_KR63B}
 *   FB Alpha 2012   : driver "knightsu" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT4/mapper_KR63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t knightsu_roms[] = {
    { "kr_23u.8f",   0x080000UL, 0x252bc2baUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "kr_22.7f",    0x080000UL, 0xd0b671a9UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "kr-5m.3a",    0x080000UL, 0x9e36c1a4UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "kr-7m.5a",    0x080000UL, 0xc5832caeUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "kr-1m.4a",    0x080000UL, 0xf095be2dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "kr-3m.6a",    0x080000UL, 0x179dfd96UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "kr-6m.7a",    0x080000UL, 0x1f4298d2UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "kr-8m.9a",    0x080000UL, 0x37fa8751UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "kr-2m.8a",    0x080000UL, 0x0200bc3dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "kr-4m.10a",   0x080000UL, 0x0bb2b4e7UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "kr_09.11a",   0x010000UL, 0x5e44d9eeUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "kr_18.11c",   0x020000UL, 0xda69d15fUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "kr_19.12c",   0x020000UL, 0xbfc654e9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t knightsu_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t knightsu_dip1[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knightsu_dip2[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t knightsu_dip3[] = { { 0x00, "1 (Easiest)" }, { 0x08, "2" }, { 0x10, "3" }, { 0x38, "4 (Normal)" }, { 0x30, "5" }, { 0x28, "6" }, { 0x20, "7" }, { 0x18, "8 (Hardest)" } };
static const zzc_dip_choice_t knightsu_dip4[] = { { 0x00, "1" }, { 0x40, "3" } };
static const zzc_dip_choice_t knightsu_dip5[] = { { 0x00, "2 Players" }, { 0x80, "3 Players" } };
static const zzc_dip_choice_t knightsu_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t knightsu_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knightsu_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knightsu_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knightsu_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knightsu_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t knightsu_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t knightsu_dips[] = {
    { "Coinage",                       0, 0x07, 8, knightsu_dip0 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, knightsu_dip1 },
    { "Enemy's attack frequency",      1, 0x07, 8, knightsu_dip2 },
    { "Enemy's attack power",          1, 0x38, 8, knightsu_dip3 },
    { "Coin Slots",                    1, 0x40, 2, knightsu_dip4 },
    { "Play Mode",                     1, 0x80, 2, knightsu_dip5 },
    { "Lives",                         2, 0x03, 4, knightsu_dip6 },
    { "Free Play",                     2, 0x04, 2, knightsu_dip7 },
    { "Freeze",                        2, 0x08, 2, knightsu_dip8 },
    { "Flip Screen",                   2, 0x10, 2, knightsu_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, knightsu_dip10 },
    { "Allow Continue",                2, 0x40, 2, knightsu_dip11 },
    { "Game Mode",                     2, 0x80, 2, knightsu_dip12 }
};

/* ===========================================================================================
 * Knights of the Round (Japan 911127, B-Board 91634B-2) - MAME / FB Alpha set "knightsj".
 *   MAME cps1.cpp   : ROM_START( knightsj ), cps1_10MHz, INPUT_PORTS_START( knights ), ROT0
 *   MAME cps1_v.cpp : {"knightsj", CPS_B_21_BT4, mapper_KR63B}
 *   FB Alpha 2012   : driver "knightsj" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT4/mapper_KR63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t knightsj_roms[] = {
    { "kr_23j.8f",   0x080000UL, 0xeae7417fUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "kr_22.7f",    0x080000UL, 0xd0b671a9UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "kr_01.3a",    0x080000UL, 0x9e36c1a4UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "kr_02.4a",    0x080000UL, 0xc5832caeUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "kr_03.5a",    0x080000UL, 0xf095be2dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "kr_04.6a",    0x080000UL, 0x179dfd96UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "kr_05.7a",    0x080000UL, 0x1f4298d2UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "kr_06.8a",    0x080000UL, 0x37fa8751UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "kr_07.9a",    0x080000UL, 0x0200bc3dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "kr_08.10a",   0x080000UL, 0x0bb2b4e7UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "kr_09.12a",   0x010000UL, 0x5e44d9eeUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "kr_18.11c",   0x020000UL, 0xda69d15fUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "kr_19.12c",   0x020000UL, 0xbfc654e9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t knightsj_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t knightsj_dip1[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knightsj_dip2[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t knightsj_dip3[] = { { 0x00, "1 (Easiest)" }, { 0x08, "2" }, { 0x10, "3" }, { 0x38, "4 (Normal)" }, { 0x30, "5" }, { 0x28, "6" }, { 0x20, "7" }, { 0x18, "8 (Hardest)" } };
static const zzc_dip_choice_t knightsj_dip4[] = { { 0x00, "1" }, { 0x40, "3" } };
static const zzc_dip_choice_t knightsj_dip5[] = { { 0x00, "2 Players" }, { 0x80, "3 Players" } };
static const zzc_dip_choice_t knightsj_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t knightsj_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knightsj_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knightsj_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knightsj_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knightsj_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t knightsj_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t knightsj_dips[] = {
    { "Coinage",                       0, 0x07, 8, knightsj_dip0 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, knightsj_dip1 },
    { "Enemy's attack frequency",      1, 0x07, 8, knightsj_dip2 },
    { "Enemy's attack power",          1, 0x38, 8, knightsj_dip3 },
    { "Coin Slots",                    1, 0x40, 2, knightsj_dip4 },
    { "Play Mode",                     1, 0x80, 2, knightsj_dip5 },
    { "Lives",                         2, 0x03, 4, knightsj_dip6 },
    { "Free Play",                     2, 0x04, 2, knightsj_dip7 },
    { "Freeze",                        2, 0x08, 2, knightsj_dip8 },
    { "Flip Screen",                   2, 0x10, 2, knightsj_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, knightsj_dip10 },
    { "Allow Continue",                2, 0x40, 2, knightsj_dip11 },
    { "Game Mode",                     2, 0x80, 2, knightsj_dip12 }
};

/* ===========================================================================================
 * Knights of the Round (Japan 911127, B-Board 89625B-1) - MAME / FB Alpha set "knightsja".
 *   MAME cps1.cpp   : ROM_START( knightsja ), cps1_10MHz, INPUT_PORTS_START( knights ), ROT0
 *   MAME cps1_v.cpp : {"knightsja", CPS_B_21_BT4, mapper_KR63B}
 *   FB Alpha 2012   : driver "knightsja" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT4/mapper_KR63B
 *   Mapper: mapper_KR22B (MAME) = mapper_KR63B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t knightsja_roms[] = {
    { "krj_36.12f",  0x020000UL, 0xad3d1a8eUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "krj_42.12h",  0x020000UL, 0xe694a491UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "krj_37.13f",  0x020000UL, 0x85596094UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "krj_43.13h",  0x020000UL, 0x9198bf8fUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "kr_34.10f",   0x020000UL, 0xfe6eb08dUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "kr_40.10h",   0x020000UL, 0x1172806dUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "kr_35.11f",   0x020000UL, 0xf854b020UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "kr_41.11h",   0x020000UL, 0xeb52e78dUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "kr_09.4b",    0x020000UL, 0x08b76e10UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "kr_01.4a",    0x020000UL, 0x40cecf5cUL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "kr_13.9b",    0x020000UL, 0x435aaa03UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "kr_05.9a",    0x020000UL, 0x5b8a615bUL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "kr_24.5e",    0x020000UL, 0xde65153eUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "kr_17.5c",    0x020000UL, 0xb171c968UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "kr_38.8h",    0x020000UL, 0xf4466bf4UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "kr_32.8f",    0x020000UL, 0x87380dddUL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "kr_10.5b",    0x020000UL, 0x37006d66UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "kr_02.5a",    0x020000UL, 0xb54612e3UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "kr_14.10b",   0x020000UL, 0x0ae88766UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "kr_06.10a",   0x020000UL, 0xecb1a09aUL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "kr_25.7e",    0x020000UL, 0x9aace189UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "kr_18.7c",    0x020000UL, 0x09fa14a5UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "kr_39.9h",    0x020000UL, 0xfd8a9aebUL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "kr_33.9f",    0x020000UL, 0x11803e95UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "kr_11.7b",    0x020000UL, 0xa967ceb3UL, ZZC_RK_GFX_B,         0, 0, 0, 0x200000UL },
    { "kr_03.7a",    0x020000UL, 0xea10db07UL, ZZC_RK_GFX_B,         1, 0, 0, 0x200000UL },
    { "kr_15.11b",   0x020000UL, 0x8140b83bUL, ZZC_RK_GFX_B,         2, 0, 0, 0x200000UL },
    { "kr_07.11a",   0x020000UL, 0x6af10648UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200000UL },
    { "kr_26.8e",    0x020000UL, 0x8865d86bUL, ZZC_RK_GFX_B,         0, 0, 0, 0x200004UL },
    { "kr_19.8c",    0x020000UL, 0x029f4abeUL, ZZC_RK_GFX_B,         1, 0, 0, 0x200004UL },
    { "kr_28.10e",   0x020000UL, 0x5f84f92fUL, ZZC_RK_GFX_B,         2, 0, 0, 0x200004UL },
    { "kr_21.10c",   0x020000UL, 0x01b35065UL, ZZC_RK_GFX_B,         3, 0, 0, 0x200004UL },
    { "kr_12.8b",    0x020000UL, 0x03d945b1UL, ZZC_RK_GFX_B,         0, 0, 0, 0x300000UL },
    { "kr_04.8a",    0x020000UL, 0xe30c8388UL, ZZC_RK_GFX_B,         1, 0, 0, 0x300000UL },
    { "kr_16.12b",   0x020000UL, 0x40c39d1bUL, ZZC_RK_GFX_B,         2, 0, 0, 0x300000UL },
    { "kr_08.12a",   0x020000UL, 0xd310c9e8UL, ZZC_RK_GFX_B,         3, 0, 0, 0x300000UL },
    { "kr_27.9e",    0x020000UL, 0x3e041444UL, ZZC_RK_GFX_B,         0, 0, 0, 0x300004UL },
    { "kr_20.9c",    0x020000UL, 0xbd4bffb8UL, ZZC_RK_GFX_B,         1, 0, 0, 0x300004UL },
    { "kr_29.11e",   0x020000UL, 0x1387a076UL, ZZC_RK_GFX_B,         2, 0, 0, 0x300004UL },
    { "kr_22.11c",   0x020000UL, 0xfd351922UL, ZZC_RK_GFX_B,         3, 0, 0, 0x300004UL },
    { "kr_23.13b",   0x010000UL, 0x5e44d9eeUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "kr_30.12c",   0x020000UL, 0xda69d15fUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "kr_31.13c",   0x020000UL, 0xbfc654e9UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t knightsja_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t knightsja_dip1[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knightsja_dip2[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t knightsja_dip3[] = { { 0x00, "1 (Easiest)" }, { 0x08, "2" }, { 0x10, "3" }, { 0x38, "4 (Normal)" }, { 0x30, "5" }, { 0x28, "6" }, { 0x20, "7" }, { 0x18, "8 (Hardest)" } };
static const zzc_dip_choice_t knightsja_dip4[] = { { 0x00, "1" }, { 0x40, "3" } };
static const zzc_dip_choice_t knightsja_dip5[] = { { 0x00, "2 Players" }, { 0x80, "3 Players" } };
static const zzc_dip_choice_t knightsja_dip6[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t knightsja_dip7[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knightsja_dip8[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knightsja_dip9[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knightsja_dip10[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t knightsja_dip11[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t knightsja_dip12[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t knightsja_dips[] = {
    { "Coinage",                       0, 0x07, 8, knightsja_dip0 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, knightsja_dip1 },
    { "Enemy's attack frequency",      1, 0x07, 8, knightsja_dip2 },
    { "Enemy's attack power",          1, 0x38, 8, knightsja_dip3 },
    { "Coin Slots",                    1, 0x40, 2, knightsja_dip4 },
    { "Play Mode",                     1, 0x80, 2, knightsja_dip5 },
    { "Lives",                         2, 0x03, 4, knightsja_dip6 },
    { "Free Play",                     2, 0x04, 2, knightsja_dip7 },
    { "Freeze",                        2, 0x08, 2, knightsja_dip8 },
    { "Flip Screen",                   2, 0x10, 2, knightsja_dip9 },
    { "Demo Sounds",                   2, 0x20, 2, knightsja_dip10 },
    { "Allow Continue",                2, 0x40, 2, knightsja_dip11 },
    { "Game Mode",                     2, 0x80, 2, knightsja_dip12 }
};

/* ===========================================================================================
 * Captain Commando (World 911202) - MAME / FB Alpha set "captcomm" (parent).
 *   MAME cps1.cpp   : ROM_START( captcomm ), cps1_10MHz, INPUT_PORTS_START( captcomm ), ROT0
 *   MAME cps1_v.cpp : {"captcomm", CPS_B_21_BT3, mapper_CC63B}
 *   FB Alpha 2012   : driver "captcomm" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT3/mapper_CC63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t captcomm_roms[] = {
    { "cce_23f.8f",  0x080000UL, 0x42c814c5UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "cc_22f.7f",   0x080000UL, 0x0fd34195UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "cc_24f.9e",   0x020000UL, 0x3a794f25UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x100000UL },
    { "cc_28f.9f",   0x020000UL, 0xfc3c2906UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x100000UL },
    { "cc-5m.3a",    0x080000UL, 0x7261d8baUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "cc-7m.5a",    0x080000UL, 0x6a60f949UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "cc-1m.4a",    0x080000UL, 0x00637302UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "cc-3m.6a",    0x080000UL, 0xcc87cf61UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "cc-6m.7a",    0x080000UL, 0x28718bedUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "cc-8m.9a",    0x080000UL, 0xd4acc53aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "cc-2m.8a",    0x080000UL, 0x0c69f151UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "cc-4m.10a",   0x080000UL, 0x1f9ebb97UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "cc_09.11a",   0x010000UL, 0x698e8b58UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "cc_18.11c",   0x020000UL, 0x6de2c2dbUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "cc_19.12c",   0x020000UL, 0xb99091aeUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t captcomm_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t captcomm_dip1[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcomm_dip2[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t captcomm_dip3[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t captcomm_dip4[] = { { 0x40, "1 Players" }, { 0xc0, "2 Players" }, { 0x80, "3 Players" }, { 0x00, "4 Players" } };
static const zzc_dip_choice_t captcomm_dip5[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t captcomm_dip6[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcomm_dip7[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcomm_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcomm_dip9[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcomm_dip10[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t captcomm_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t captcomm_dips[] = {
    { "Coinage",                       0, 0x07, 8, captcomm_dip0 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, captcomm_dip1 },
    { "Difficulty 1",                  1, 0x07, 8, captcomm_dip2 },
    { "Difficulty 2",                  1, 0x18, 4, captcomm_dip3 },
    { "Play Mode",                     1, 0xc0, 4, captcomm_dip4 },
    { "Lives",                         2, 0x03, 4, captcomm_dip5 },
    { "Free Play",                     2, 0x04, 2, captcomm_dip6 },
    { "Freeze",                        2, 0x08, 2, captcomm_dip7 },
    { "Flip Screen",                   2, 0x10, 2, captcomm_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, captcomm_dip9 },
    { "Allow Continue",                2, 0x40, 2, captcomm_dip10 },
    { "Game Mode",                     2, 0x80, 2, captcomm_dip11 }
};

/* ===========================================================================================
 * Captain Commando (World 911014) - MAME / FB Alpha set "captcommr1".
 *   MAME cps1.cpp   : ROM_START( captcommr1 ), cps1_10MHz, INPUT_PORTS_START( captcomm ), ROT0
 *   MAME cps1_v.cpp : {"captcommr1", CPS_B_21_BT3, mapper_CC63B}
 *   FB Alpha 2012   : driver "captcommr1" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT3/mapper_CC63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t captcommr1_roms[] = {
    { "cce_23d.8f",  0x080000UL, 0x19c58eceUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "cc_22d.7f",   0x080000UL, 0xa91949b7UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "cc_24d.9e",   0x020000UL, 0x680e543fUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x100000UL },
    { "cc_28d.9f",   0x020000UL, 0x8820039fUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x100000UL },
    { "cc-5m.3a",    0x080000UL, 0x7261d8baUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "cc-7m.5a",    0x080000UL, 0x6a60f949UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "cc-1m.4a",    0x080000UL, 0x00637302UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "cc-3m.6a",    0x080000UL, 0xcc87cf61UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "cc-6m.7a",    0x080000UL, 0x28718bedUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "cc-8m.9a",    0x080000UL, 0xd4acc53aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "cc-2m.8a",    0x080000UL, 0x0c69f151UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "cc-4m.10a",   0x080000UL, 0x1f9ebb97UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "cc_09.11a",   0x010000UL, 0x698e8b58UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "cc_18.11c",   0x020000UL, 0x6de2c2dbUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "cc_19.12c",   0x020000UL, 0xb99091aeUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t captcommr1_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t captcommr1_dip1[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommr1_dip2[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t captcommr1_dip3[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t captcommr1_dip4[] = { { 0x40, "1 Players" }, { 0xc0, "2 Players" }, { 0x80, "3 Players" }, { 0x00, "4 Players" } };
static const zzc_dip_choice_t captcommr1_dip5[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t captcommr1_dip6[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommr1_dip7[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommr1_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommr1_dip9[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommr1_dip10[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t captcommr1_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t captcommr1_dips[] = {
    { "Coinage",                       0, 0x07, 8, captcommr1_dip0 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, captcommr1_dip1 },
    { "Difficulty 1",                  1, 0x07, 8, captcommr1_dip2 },
    { "Difficulty 2",                  1, 0x18, 4, captcommr1_dip3 },
    { "Play Mode",                     1, 0xc0, 4, captcommr1_dip4 },
    { "Lives",                         2, 0x03, 4, captcommr1_dip5 },
    { "Free Play",                     2, 0x04, 2, captcommr1_dip6 },
    { "Freeze",                        2, 0x08, 2, captcommr1_dip7 },
    { "Flip Screen",                   2, 0x10, 2, captcommr1_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, captcommr1_dip9 },
    { "Allow Continue",                2, 0x40, 2, captcommr1_dip10 },
    { "Game Mode",                     2, 0x80, 2, captcommr1_dip11 }
};

/* ===========================================================================================
 * Captain Commando (USA 910928) - MAME / FB Alpha set "captcommu".
 *   MAME cps1.cpp   : ROM_START( captcommu ), cps1_10MHz, INPUT_PORTS_START( captcomm ), ROT0
 *   MAME cps1_v.cpp : {"captcommu", CPS_B_21_BT3, mapper_CC63B}
 *   FB Alpha 2012   : driver "captcommu" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT3/mapper_CC63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t captcommu_roms[] = {
    { "ccu_23b.8f",  0x080000UL, 0x03da44fdUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "ccu_22c.7f",  0x080000UL, 0x9b82a052UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ccu_24b.9e",  0x020000UL, 0x84ff99b2UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x100000UL },
    { "ccu_28b.9f",  0x020000UL, 0xfbcec223UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x100000UL },
    { "cc-5m.3a",    0x080000UL, 0x7261d8baUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "cc-7m.5a",    0x080000UL, 0x6a60f949UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "cc-1m.4a",    0x080000UL, 0x00637302UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "cc-3m.6a",    0x080000UL, 0xcc87cf61UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "cc-6m.7a",    0x080000UL, 0x28718bedUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "cc-8m.9a",    0x080000UL, 0xd4acc53aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "cc-2m.8a",    0x080000UL, 0x0c69f151UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "cc-4m.10a",   0x080000UL, 0x1f9ebb97UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "ccu_09.11a",  0x010000UL, 0x698e8b58UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ccu_18.11c",  0x020000UL, 0x6de2c2dbUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ccu_19.12c",  0x020000UL, 0xb99091aeUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t captcommu_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t captcommu_dip1[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommu_dip2[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t captcommu_dip3[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t captcommu_dip4[] = { { 0x40, "1 Players" }, { 0xc0, "2 Players" }, { 0x80, "3 Players" }, { 0x00, "4 Players" } };
static const zzc_dip_choice_t captcommu_dip5[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t captcommu_dip6[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommu_dip7[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommu_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommu_dip9[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommu_dip10[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t captcommu_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t captcommu_dips[] = {
    { "Coinage",                       0, 0x07, 8, captcommu_dip0 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, captcommu_dip1 },
    { "Difficulty 1",                  1, 0x07, 8, captcommu_dip2 },
    { "Difficulty 2",                  1, 0x18, 4, captcommu_dip3 },
    { "Play Mode",                     1, 0xc0, 4, captcommu_dip4 },
    { "Lives",                         2, 0x03, 4, captcommu_dip5 },
    { "Free Play",                     2, 0x04, 2, captcommu_dip6 },
    { "Freeze",                        2, 0x08, 2, captcommu_dip7 },
    { "Flip Screen",                   2, 0x10, 2, captcommu_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, captcommu_dip9 },
    { "Allow Continue",                2, 0x40, 2, captcommu_dip10 },
    { "Game Mode",                     2, 0x80, 2, captcommu_dip11 }
};

/* ===========================================================================================
 * Captain Commando (Japan 911202) - MAME / FB Alpha set "captcommj".
 *   MAME cps1.cpp   : ROM_START( captcommj ), cps1_10MHz, INPUT_PORTS_START( captcomm ), ROT0
 *   MAME cps1_v.cpp : {"captcommj", CPS_B_21_BT3, mapper_CC63B}
 *   FB Alpha 2012   : driver "captcommj" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT3/mapper_CC63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t captcommj_roms[] = {
    { "ccj_23f.8f",  0x080000UL, 0x5b482b62UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "ccj_22f.7f",  0x080000UL, 0x0fd34195UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ccj_24f.9e",  0x020000UL, 0x3a794f25UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x100000UL },
    { "ccj_28f.9f",  0x020000UL, 0xfc3c2906UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x100000UL },
    { "cc_01.3a",    0x080000UL, 0x7261d8baUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "cc_02.4a",    0x080000UL, 0x6a60f949UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "cc_03.5a",    0x080000UL, 0x00637302UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "cc_04.6a",    0x080000UL, 0xcc87cf61UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "cc_05.7a",    0x080000UL, 0x28718bedUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "cc_06.8a",    0x080000UL, 0xd4acc53aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "cc_07.9a",    0x080000UL, 0x0c69f151UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "cc_08.10a",   0x080000UL, 0x1f9ebb97UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "ccj_09.12a",  0x010000UL, 0x698e8b58UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ccj_18.11c",  0x020000UL, 0x6de2c2dbUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ccj_19.12c",  0x020000UL, 0xb99091aeUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t captcommj_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t captcommj_dip1[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommj_dip2[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t captcommj_dip3[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t captcommj_dip4[] = { { 0x40, "1 Players" }, { 0xc0, "2 Players" }, { 0x80, "3 Players" }, { 0x00, "4 Players" } };
static const zzc_dip_choice_t captcommj_dip5[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t captcommj_dip6[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommj_dip7[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommj_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommj_dip9[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommj_dip10[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t captcommj_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t captcommj_dips[] = {
    { "Coinage",                       0, 0x07, 8, captcommj_dip0 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, captcommj_dip1 },
    { "Difficulty 1",                  1, 0x07, 8, captcommj_dip2 },
    { "Difficulty 2",                  1, 0x18, 4, captcommj_dip3 },
    { "Play Mode",                     1, 0xc0, 4, captcommj_dip4 },
    { "Lives",                         2, 0x03, 4, captcommj_dip5 },
    { "Free Play",                     2, 0x04, 2, captcommj_dip6 },
    { "Freeze",                        2, 0x08, 2, captcommj_dip7 },
    { "Flip Screen",                   2, 0x10, 2, captcommj_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, captcommj_dip9 },
    { "Allow Continue",                2, 0x40, 2, captcommj_dip10 },
    { "Game Mode",                     2, 0x80, 2, captcommj_dip11 }
};

/* ===========================================================================================
 * Captain Commando (Japan 910928) - MAME / FB Alpha set "captcommjr1".
 *   MAME cps1.cpp   : ROM_START( captcommjr1 ), cps1_10MHz, INPUT_PORTS_START( captcomm ), ROT0
 *   MAME cps1_v.cpp : {"captcommjr1", CPS_B_21_BT3, mapper_CC63B}
 *   FB Alpha 2012   : driver "captcommjr1" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_21_BT3/mapper_CC63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t captcommjr1_roms[] = {
    { "ccj_23b.8f",  0x080000UL, 0xe2a2d80eUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "ccj_22c.7f",  0x080000UL, 0x9b82a052UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "ccj_24b.9e",  0x020000UL, 0x84ff99b2UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x100000UL },
    { "ccj_28b.9f",  0x020000UL, 0xfbcec223UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x100000UL },
    { "cc_01.3a",    0x080000UL, 0x7261d8baUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "cc_02.4a",    0x080000UL, 0x6a60f949UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "cc_03.5a",    0x080000UL, 0x00637302UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "cc_04.6a",    0x080000UL, 0xcc87cf61UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "cc_05.7a",    0x080000UL, 0x28718bedUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "cc_06.8a",    0x080000UL, 0xd4acc53aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "cc_07.9a",    0x080000UL, 0x0c69f151UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "cc_08.10a",   0x080000UL, 0x1f9ebb97UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "ccj_09.12a",  0x010000UL, 0x698e8b58UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ccj_18.11c",  0x020000UL, 0x6de2c2dbUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "ccj_19.12c",  0x020000UL, 0xb99091aeUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t captcommjr1_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t captcommjr1_dip1[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommjr1_dip2[] = { { 0x07, "1 (Easiest)" }, { 0x06, "2" }, { 0x05, "3" }, { 0x04, "4 (Normal)" }, { 0x03, "5" }, { 0x02, "6" }, { 0x01, "7" }, { 0x00, "8 (Hardest)" } };
static const zzc_dip_choice_t captcommjr1_dip3[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t captcommjr1_dip4[] = { { 0x40, "1 Players" }, { 0xc0, "2 Players" }, { 0x80, "3 Players" }, { 0x00, "4 Players" } };
static const zzc_dip_choice_t captcommjr1_dip5[] = { { 0x00, "1" }, { 0x03, "2" }, { 0x02, "3" }, { 0x01, "4" } };
static const zzc_dip_choice_t captcommjr1_dip6[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommjr1_dip7[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommjr1_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommjr1_dip9[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t captcommjr1_dip10[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t captcommjr1_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t captcommjr1_dips[] = {
    { "Coinage",                       0, 0x07, 8, captcommjr1_dip0 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, captcommjr1_dip1 },
    { "Difficulty 1",                  1, 0x07, 8, captcommjr1_dip2 },
    { "Difficulty 2",                  1, 0x18, 4, captcommjr1_dip3 },
    { "Play Mode",                     1, 0xc0, 4, captcommjr1_dip4 },
    { "Lives",                         2, 0x03, 4, captcommjr1_dip5 },
    { "Free Play",                     2, 0x04, 2, captcommjr1_dip6 },
    { "Freeze",                        2, 0x08, 2, captcommjr1_dip7 },
    { "Flip Screen",                   2, 0x10, 2, captcommjr1_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, captcommjr1_dip9 },
    { "Allow Continue",                2, 0x40, 2, captcommjr1_dip10 },
    { "Game Mode",                     2, 0x80, 2, captcommjr1_dip11 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (World 910522) - MAME / FB Alpha set "sf2" (parent).
 *   MAME cps1.cpp   : ROM_START( sf2 ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2", CPS_B_11, mapper_STF29}
 *   FB Alpha 2012   : driver "sf2" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_11/mapper_STF29
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2_roms[] = {
    { "sf2e_30g.11e", 0x020000UL, 0xfe39ee33UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2e_37g.11f", 0x020000UL, 0xfb92cd74UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2e_31g.12e", 0x020000UL, 0x69a0a301UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2e_38g.12f", 0x020000UL, 0x5e22db70UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2e_28g.9e", 0x020000UL, 0x8bf9f1e5UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2e_35g.9f", 0x020000UL, 0x626ef934UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29b.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36b.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_9.12a",   0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (World 910204) - MAME / FB Alpha set "sf2ea".
 *   MAME cps1.cpp   : ROM_START( sf2ea ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2ea", CPS_B_17, mapper_STF29}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "sf2" (init DrvInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ea_roms[] = {
    { "sf2e_30a.11e", 0x020000UL, 0xbc02c14cUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2e_37a.11f", 0x020000UL, 0x1c1266b3UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2e_31a.12e", 0x020000UL, 0x8b8221e6UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2e_38a.12f", 0x020000UL, 0x2d42d82aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2_28a.9e",  0x020000UL, 0x852e10ecUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2_35a.9f",  0x020000UL, 0x3b075de1UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29.10e",  0x020000UL, 0xfdd0b5c1UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36.10f",  0x020000UL, 0xdb66b127UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_9.12a",   0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ea_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ea_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ea_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ea_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ea_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ea_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ea_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ea_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ea_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ea_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ea_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ea_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ea_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ea_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ea_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2ea_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2ea_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2ea_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ea_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2ea_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2ea_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (World 910214) - MAME / FB Alpha set "sf2eb".
 *   MAME cps1.cpp   : ROM_START( sf2eb ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2eb", CPS_B_17, mapper_STF29}
 *   FB Alpha 2012   : driver "sf2eb" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_17/mapper_STF29
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2eb_roms[] = {
    { "sf2e_30b.11e", 0x020000UL, 0x57bd7051UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2e_37b.11f", 0x020000UL, 0x62691cddUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2e_31b.12e", 0x020000UL, 0xa673143dUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2e_38b.12f", 0x020000UL, 0x4c2ccef7UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2_28b.9e",  0x020000UL, 0x4009955eUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2_35b.9f",  0x020000UL, 0x8c1f3994UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29b.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36b.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_9.12a",   0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2eb_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2eb_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2eb_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2eb_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2eb_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2eb_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2eb_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2eb_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2eb_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2eb_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2eb_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2eb_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2eb_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2eb_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2eb_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2eb_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2eb_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2eb_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2eb_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2eb_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2eb_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (World 910318) - MAME / FB Alpha set "sf2ed".
 *   MAME cps1.cpp   : ROM_START( sf2ed ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2ed", CPS_B_05, mapper_STF29}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "sf2" (init DrvInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ed_roms[] = {
    { "sf2e_30d.11e", 0x020000UL, 0x4bb2657cUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2e_37d.11f", 0x020000UL, 0x102f4561UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2e_31d.12e", 0x020000UL, 0xd57b67d7UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2e_38d.12f", 0x020000UL, 0x9c8916efUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2e_28d.9e", 0x020000UL, 0x175819d1UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2e_35d.9f", 0x020000UL, 0x82060da4UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29b.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36b.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_9.12a",   0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ed_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ed_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ed_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ed_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ed_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ed_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ed_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ed_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ed_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ed_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ed_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ed_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ed_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ed_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ed_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2ed_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2ed_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2ed_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ed_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2ed_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2ed_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (World 910228) - MAME / FB Alpha set "sf2ee".
 *   MAME cps1.cpp   : ROM_START( sf2ee ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2ee", CPS_B_18, mapper_STF29}
 *   FB Alpha 2012   : driver "sf2ee" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_18/mapper_STF29
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ee_roms[] = {
    { "sf2e_30e.11e", 0x020000UL, 0xf37cd088UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2e_37e.11f", 0x020000UL, 0xc39468e6UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2e_31e.12e", 0x020000UL, 0x7c4771b4UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2e_38e.12f", 0x020000UL, 0xa4bd0cd9UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2e_28e.9e", 0x020000UL, 0xe3b95625UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2e_35e.9f", 0x020000UL, 0x3648769aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29b.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36b.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_9.12a",   0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ee_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ee_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ee_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ee_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ee_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ee_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ee_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ee_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ee_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ee_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ee_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ee_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ee_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ee_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ee_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2ee_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2ee_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2ee_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ee_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2ee_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2ee_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (World 910411) - MAME / FB Alpha set "sf2ef".
 *   MAME cps1.cpp   : ROM_START( sf2ef ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2ef", CPS_B_15, mapper_STF29}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "sf2" (init DrvInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ef_roms[] = {
    { "sf2e_30f.11e", 0x020000UL, 0xfe39ee33UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2e_37f.11f", 0x020000UL, 0xb58a741bUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2e_31f.12e", 0x020000UL, 0x69a0a301UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2e_38f.12f", 0x020000UL, 0x1510e4e2UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2e_28f.9e", 0x020000UL, 0xacd8175bUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2e_35f.9f", 0x020000UL, 0xc0a80bd1UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29b.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36b.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_9.12a",   0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ef_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ef_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ef_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ef_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ef_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ef_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ef_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ef_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ef_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ef_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ef_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ef_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ef_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ef_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ef_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2ef_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2ef_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2ef_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ef_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2ef_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2ef_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (World 910129) - MAME / FB Alpha set "sf2em".
 *   MAME cps1.cpp   : ROM_START( sf2em ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2em", CPS_B_17, mapper_STF29}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "sf2" (init DrvInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2em_roms[] = {
    { "sf2e_30.11e", 0x020000UL, 0x997bdac4UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2e_37.11f", 0x020000UL, 0xf11b3d64UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2e_31.12e", 0x020000UL, 0x53e54744UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2e_38.12f", 0x020000UL, 0x5ff4dc81UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2_28.9e",   0x020000UL, 0x55d88c35UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2_35.9f",   0x020000UL, 0x4b964478UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29.10e",  0x020000UL, 0xfdd0b5c1UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36.10f",  0x020000UL, 0xdb66b127UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_9.12a",   0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2em_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2em_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2em_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2em_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2em_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2em_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2em_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2em_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2em_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2em_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2em_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2em_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2em_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2em_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2em_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2em_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2em_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2em_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2em_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2em_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2em_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (USA 910206) - MAME / FB Alpha set "sf2ua".
 *   MAME cps1.cpp   : ROM_START( sf2ua ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2ua", CPS_B_17, mapper_STF29}
 *   FB Alpha 2012   : driver "sf2ua" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_17/mapper_STF29
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ua_roms[] = {
    { "sf2u_30a.11e", 0x020000UL, 0x08beb861UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2u_37a.11f", 0x020000UL, 0xb7638d69UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2u_31a.12e", 0x020000UL, 0x0d5394e0UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2u_38a.12f", 0x020000UL, 0x42d6a79eUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2u_28a.9e", 0x020000UL, 0x387a175cUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2u_35a.9f", 0x020000UL, 0xa1a5adccUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29b.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36b.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_9.12a",   0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ua_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ua_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ua_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ua_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ua_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ua_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ua_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ua_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ua_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ua_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ua_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ua_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ua_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ua_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ua_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2ua_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2ua_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2ua_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ua_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2ua_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2ua_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (USA 910214) - MAME / FB Alpha set "sf2ub".
 *   MAME cps1.cpp   : ROM_START( sf2ub ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2ub", CPS_B_17, mapper_STF29}
 *   FB Alpha 2012   : driver "sf2ub" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_17/mapper_STF29
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ub_roms[] = {
    { "sf2u_30b.11e", 0x020000UL, 0x57bd7051UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2u_37b.11f", 0x020000UL, 0x4a54d479UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2u_31b.12e", 0x020000UL, 0xa673143dUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2u_38b.12f", 0x020000UL, 0x4c2ccef7UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2u_28b.9e", 0x020000UL, 0x4009955eUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2u_35b.9f", 0x020000UL, 0x8c1f3994UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29b.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36b.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_9.12a",   0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ub_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ub_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ub_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ub_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ub_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ub_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ub_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ub_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ub_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ub_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ub_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ub_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ub_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ub_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ub_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2ub_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2ub_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2ub_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ub_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2ub_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2ub_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (USA 910306) - MAME / FB Alpha set "sf2uc".
 *   MAME cps1.cpp   : ROM_START( sf2uc ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2uc", CPS_B_12, mapper_STF29}
 *   FB Alpha 2012   : driver "sf2uc" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_12/mapper_STF29
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2uc_roms[] = {
    { "sf2u_30c.11e", 0x020000UL, 0x6cb59385UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2u_37c.11f", 0x020000UL, 0x32e2c278UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2u_31c.12e", 0x020000UL, 0xc4fff4a9UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2u_38c.12f", 0x020000UL, 0x8210fc0eUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2u_28c.9e", 0x020000UL, 0x6eddd5e8UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2u_35c.9f", 0x020000UL, 0x6bcb404cUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29b.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36b.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_9.12a",   0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2uc_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2uc_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2uc_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uc_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2uc_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uc_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uc_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uc_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uc_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2uc_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2uc_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2uc_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2uc_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2uc_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2uc_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2uc_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2uc_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2uc_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2uc_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2uc_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2uc_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (USA 910318) - MAME / FB Alpha set "sf2ud".
 *   MAME cps1.cpp   : ROM_START( sf2ud ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2ud", CPS_B_05, mapper_STF29}
 *   FB Alpha 2012   : driver "sf2ud" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_05/mapper_STF29
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ud_roms[] = {
    { "sf2u_30d.11e", 0x020000UL, 0x4bb2657cUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2u_37d.11f", 0x020000UL, 0xb33b42f2UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2u_31d.12e", 0x020000UL, 0xd57b67d7UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2u_38d.12f", 0x020000UL, 0x9c8916efUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2u_28d.9e", 0x020000UL, 0x175819d1UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2u_35d.9f", 0x020000UL, 0x82060da4UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29b.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36b.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_9.12a",   0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ud_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ud_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ud_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ud_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ud_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ud_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ud_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ud_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ud_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ud_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ud_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ud_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ud_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ud_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ud_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2ud_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2ud_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2ud_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ud_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2ud_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2ud_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (USA 910228) - MAME / FB Alpha set "sf2ue".
 *   MAME cps1.cpp   : ROM_START( sf2ue ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2ue", CPS_B_18, mapper_STF29}
 *   FB Alpha 2012   : driver "sf2ue" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_18/mapper_STF29
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ue_roms[] = {
    { "sf2u_30e.11e", 0x020000UL, 0xf37cd088UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2u_37e.11f", 0x020000UL, 0x6c61a513UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2u_31e.12e", 0x020000UL, 0x7c4771b4UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2u_38e.12f", 0x020000UL, 0xa4bd0cd9UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2u_28e.9e", 0x020000UL, 0xe3b95625UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2u_35e.9f", 0x020000UL, 0x3648769aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29b.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36b.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_9.12a",   0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ue_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ue_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ue_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ue_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ue_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ue_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ue_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ue_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ue_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ue_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ue_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ue_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ue_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ue_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ue_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2ue_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2ue_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2ue_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ue_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2ue_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2ue_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (USA 910411) - MAME / FB Alpha set "sf2uf".
 *   MAME cps1.cpp   : ROM_START( sf2uf ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2uf", CPS_B_15, mapper_STF29}
 *   FB Alpha 2012   : driver "sf2uf" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_15/mapper_STF29
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2uf_roms[] = {
    { "sf2u_30f.11e", 0x020000UL, 0xfe39ee33UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2u_37f.11f", 0x020000UL, 0x169e7388UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2u_31f.12e", 0x020000UL, 0x69a0a301UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2u_38f.12f", 0x020000UL, 0x1510e4e2UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2u_28f.9e", 0x020000UL, 0xacd8175bUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2u_35f.9f", 0x020000UL, 0xc0a80bd1UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29b.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36b.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_9.12a",   0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2uf_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2uf_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2uf_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uf_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2uf_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uf_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uf_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uf_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uf_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2uf_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2uf_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2uf_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2uf_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2uf_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2uf_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2uf_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2uf_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2uf_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2uf_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2uf_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2uf_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (USA 910522, Rev. G) - MAME / FB Alpha set "sf2ug".
 *   MAME cps1.cpp   : ROM_START( sf2ug ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2ug", CPS_B_11, mapper_STF29}
 *   FB Alpha 2012   : driver "sf2ug" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_11/mapper_STF29
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ug_roms[] = {
    { "sf2u_30g.11e", 0x020000UL, 0xfe39ee33UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2u_37g.11f", 0x020000UL, 0x5886cae7UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2u_31g.12e", 0x020000UL, 0x69a0a301UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2u_38g.12f", 0x020000UL, 0x5e22db70UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2u_28g.9e", 0x020000UL, 0x8bf9f1e5UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2u_35g.9f", 0x020000UL, 0x626ef934UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29b.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36b.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_9.12a",   0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ug_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ug_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ug_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ug_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ug_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ug_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ug_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ug_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ug_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ug_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ug_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ug_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ug_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ug_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ug_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2ug_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2ug_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2ug_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ug_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2ug_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2ug_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (USA 910522, Rev. H) - MAME / FB Alpha set "sf2uh".
 *   MAME cps1.cpp   : ROM_START( sf2uh ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2uh", CPS_B_13, mapper_STF29}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "sf2" (init DrvInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2uh_roms[] = {
    { "sf2u_30h.11e", 0x020000UL, 0xfe39ee33UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2u_37h.11f", 0x020000UL, 0xe4dffbfeUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2u_31h.12e", 0x020000UL, 0x69a0a301UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2u_38h.12f", 0x020000UL, 0xa659f678UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2u_28h.9e", 0x020000UL, 0x8a5c8ee0UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2u_35h.9f", 0x020000UL, 0xc828fc4dUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29b.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36b.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_9.12a",   0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2uh_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2uh_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2uh_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uh_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2uh_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uh_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uh_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uh_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uh_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2uh_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2uh_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2uh_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2uh_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2uh_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2uh_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2uh_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2uh_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2uh_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2uh_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2uh_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2uh_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (USA 910522, Rev. I) - MAME / FB Alpha set "sf2ui".
 *   MAME cps1.cpp   : ROM_START( sf2ui ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2ui", CPS_B_14, mapper_STF29}
 *   FB Alpha 2012   : driver "sf2ui" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_14/mapper_STF29
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ui_roms[] = {
    { "sf2u_30i.11e", 0x020000UL, 0xfe39ee33UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2u_37i.11f", 0x020000UL, 0x9df707ddUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2u_31i.12e", 0x020000UL, 0x69a0a301UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2u_38i.12f", 0x020000UL, 0x4cb46dafUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2u_28i.9e", 0x020000UL, 0x1580be4cUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2u_35i.9f", 0x020000UL, 0x1468d185UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29b.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36b.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_9.12a",   0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ui_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ui_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ui_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ui_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ui_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ui_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ui_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ui_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ui_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ui_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ui_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ui_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ui_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ui_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ui_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2ui_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2ui_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2ui_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ui_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2ui_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2ui_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (USA 911101) - MAME / FB Alpha set "sf2uk".
 *   MAME cps1.cpp   : ROM_START( sf2uk ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2uk", CPS_B_17, mapper_STF29}
 *   FB Alpha 2012   : driver "sf2uk" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_17/mapper_STF29
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2uk_roms[] = {
    { "sf2u_30k.11e", 0x020000UL, 0x8f66076cUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2u_37k.11f", 0x020000UL, 0x4e1f6a83UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2u_31k.12e", 0x020000UL, 0xf9f89f60UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2u_38k.12f", 0x020000UL, 0x6ce0a85aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2u_28k.9e", 0x020000UL, 0x8e958f31UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2u_35k.9f", 0x020000UL, 0xfce76fadUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2u_29a.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2u_36a.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_09.12a",  0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2uk_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2uk_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2uk_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uk_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2uk_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uk_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uk_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uk_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2uk_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2uk_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2uk_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2uk_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2uk_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2uk_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2uk_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2uk_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2uk_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2uk_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2uk_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2uk_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2uk_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (USA 920312) - MAME / FB Alpha set "sf2um".
 *   MAME cps1.cpp   : ROM_START( sf2um ), cps1_10MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2um", CPS_B_17, mapper_STF29}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "sf2" (init DrvInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2um_roms[] = {
    { "sf-2u_30m.11e", 0x020000UL, 0x34a1ce02UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf-2u_37m.11f", 0x020000UL, 0x8cbff19cUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf-2u_31m.12e", 0x020000UL, 0x64ebc8d2UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf-2u_38m.12f", 0x020000UL, 0x73847443UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf-2u_28m.9e", 0x020000UL, 0xeee2b426UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf-2u_35m.9f", 0x020000UL, 0xeca8b452UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf-2u_29m.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf-2u_36m.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2-5m.4a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2-7m.6a",   0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2-1m.3a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2-3m.5a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2-6m.4c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2-8m.6c",   0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2-2m.3c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2-4m.5c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2-13m.4d",  0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2-15m.6d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2-9m.3d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2-11m.5d",  0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_09.12a",  0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2um_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2um_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2um_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2um_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2um_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2um_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2um_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2um_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2um_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2um_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2um_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2um_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2um_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2um_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2um_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2um_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2um_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2um_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2um_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2um_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2um_dip9 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (Japan 911210, CPS-B-13) - MAME / FB Alpha set "sf2j".
 *   MAME cps1.cpp   : ROM_START( sf2j ), cps1_10MHz, INPUT_PORTS_START( sf2j ), ROT0
 *   MAME cps1_v.cpp : {"sf2j", CPS_B_13, mapper_STF29}
 *   FB Alpha 2012   : driver "sf2j" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_13/mapper_STF29
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2j_roms[] = {
    { "sf2j30.bin",  0x020000UL, 0x79022b31UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2j37.bin",  0x020000UL, 0x516776ecUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2j31.bin",  0x020000UL, 0xfe15cb39UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2j38.bin",  0x020000UL, 0x38614d70UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2j28.bin",  0x020000UL, 0xd283187aUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2j35.bin",  0x020000UL, 0xd28158e4UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29a.bin", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36a.bin", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2_06.8a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2_08.10a",  0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2_05.7a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2_07.9a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2_15.8c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2_17.10c",  0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2_14.7c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2_16.9c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2_25.8d",   0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2_27.10d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2_24.7d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2_26.9d",   0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_09.bin",  0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.bin",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.bin",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2j_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2j_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2j_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2j_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2j_dip4[] = { { 0x08, "1 Credit/No Continue" }, { 0x00, "2 Credits/Winner Continue" } };
static const zzc_dip_choice_t sf2j_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2j_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2j_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2j_dip8[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2j_dip9[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2j_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2j_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2j_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2j_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2j_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2j_dip3 },
    { "2 Players Game",                1, 0x08, 2, sf2j_dip4 },
    { "Free Play",                     2, 0x04, 2, sf2j_dip5 },
    { "Freeze",                        2, 0x08, 2, sf2j_dip6 },
    { "Flip Screen",                   2, 0x10, 2, sf2j_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, sf2j_dip8 },
    { "Allow Continue",                2, 0x40, 2, sf2j_dip9 },
    { "Game Mode",                     2, 0x80, 2, sf2j_dip10 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (Japan 911210, CPS-B-17) - MAME / FB Alpha set "sf2j17".
 *   MAME cps1.cpp   : ROM_START( sf2j17 ), cps1_10MHz, INPUT_PORTS_START( sf2j ), ROT0
 *   MAME cps1_v.cpp : {"sf2j17", CPS_B_17, mapper_STF29}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "sf2" (init DrvInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2j17_roms[] = {
    { "sf2_30l.11e", 0x020000UL, 0x79022b31UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2j_37l.11f", 0x020000UL, 0x04ba20c7UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2_31l.12e", 0x020000UL, 0xfe15cb39UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2_38l.12f", 0x020000UL, 0x65cb1883UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2_28l.9e",  0x020000UL, 0xd283187aUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2_35l.9f",  0x020000UL, 0xe3266622UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2_29l.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2_36l.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2_06.8a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2_08.10a",  0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2_05.7a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2_07.9a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2_15.8c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2_17.10c",  0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2_14.7c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2_16.9c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2_25.8d",   0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2_27.10d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2_24.7d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2_26.9d",   0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_09.12a",  0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2j17_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2j17_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2j17_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2j17_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2j17_dip4[] = { { 0x08, "1 Credit/No Continue" }, { 0x00, "2 Credits/Winner Continue" } };
static const zzc_dip_choice_t sf2j17_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2j17_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2j17_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2j17_dip8[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2j17_dip9[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2j17_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2j17_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2j17_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2j17_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2j17_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2j17_dip3 },
    { "2 Players Game",                1, 0x08, 2, sf2j17_dip4 },
    { "Free Play",                     2, 0x04, 2, sf2j17_dip5 },
    { "Freeze",                        2, 0x08, 2, sf2j17_dip6 },
    { "Flip Screen",                   2, 0x10, 2, sf2j17_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, sf2j17_dip8 },
    { "Allow Continue",                2, 0x40, 2, sf2j17_dip9 },
    { "Game Mode",                     2, 0x80, 2, sf2j17_dip10 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (Japan 910214) - MAME / FB Alpha set "sf2ja".
 *   MAME cps1.cpp   : ROM_START( sf2ja ), cps1_10MHz, INPUT_PORTS_START( sf2j ), ROT0
 *   MAME cps1_v.cpp : {"sf2ja", CPS_B_17, mapper_STF29}
 *   FB Alpha 2012   : driver "sf2ja" (same ROM set by CRC32), init DrvInit, ConfigTable CPS_B_17/mapper_STF29
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ja_roms[] = {
    { "sf2j_30a.11e", 0x020000UL, 0x57bd7051UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2j_37a.11f", 0x020000UL, 0x1e1f6844UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2j_31a.12e", 0x020000UL, 0xa673143dUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2j_38a.12f", 0x020000UL, 0x4c2ccef7UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2j_28a.9e", 0x020000UL, 0x4009955eUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2j_35a.9f", 0x020000UL, 0x8c1f3994UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2j_29a.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2j_36a.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2_06.8a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2_08.10a",  0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2_05.7a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2_07.9a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2_15.8c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2_17.10c",  0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2_14.7c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2_16.9c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2_25.8d",   0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2_27.10d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2_24.7d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2_26.9d",   0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2j_09.12a", 0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2j_18.11c", 0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2j_19.12c", 0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ja_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ja_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ja_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ja_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ja_dip4[] = { { 0x08, "1 Credit/No Continue" }, { 0x00, "2 Credits/Winner Continue" } };
static const zzc_dip_choice_t sf2ja_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ja_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ja_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ja_dip8[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ja_dip9[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ja_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ja_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ja_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ja_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ja_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ja_dip3 },
    { "2 Players Game",                1, 0x08, 2, sf2ja_dip4 },
    { "Free Play",                     2, 0x04, 2, sf2ja_dip5 },
    { "Freeze",                        2, 0x08, 2, sf2ja_dip6 },
    { "Flip Screen",                   2, 0x10, 2, sf2ja_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ja_dip8 },
    { "Allow Continue",                2, 0x40, 2, sf2ja_dip9 },
    { "Game Mode",                     2, 0x80, 2, sf2ja_dip10 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (Japan 910306) - MAME / FB Alpha set "sf2jc".
 *   MAME cps1.cpp   : ROM_START( sf2jc ), cps1_10MHz, INPUT_PORTS_START( sf2j ), ROT0
 *   MAME cps1_v.cpp : {"sf2jc", CPS_B_12, mapper_STF29}
 *   FB Alpha 2012   : driver "sf2jc" (same ROM set by CRC32), init Sf2jcInit, ConfigTable CPS_B_12/mapper_STF29
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2jc_roms[] = {
    { "sf2j_30c.11e", 0x020000UL, 0x8add35ecUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2j_37c.11f", 0x020000UL, 0x0d74a256UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2j_31c.12e", 0x020000UL, 0xc4fff4a9UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2j_38c.12f", 0x020000UL, 0x8210fc0eUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2j_28c.9e", 0x020000UL, 0x6eddd5e8UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2j_35c.9f", 0x020000UL, 0x6bcb404cUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2j_29a.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2j_36a.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2_06.8a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2_08.10a",  0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2_05.7a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2_07.9a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2_15.8c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2_17.10c",  0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2_14.7c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2_16.9c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2_25.8d",   0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2_27.10d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2_24.7d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2_26.9d",   0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_09.12a",  0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2j_18.11c", 0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2j_19.12c", 0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2jc_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2jc_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2jc_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jc_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2jc_dip4[] = { { 0x08, "1 Credit/No Continue" }, { 0x00, "2 Credits/Winner Continue" } };
static const zzc_dip_choice_t sf2jc_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jc_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jc_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jc_dip8[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jc_dip9[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2jc_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2jc_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2jc_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2jc_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2jc_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2jc_dip3 },
    { "2 Players Game",                1, 0x08, 2, sf2jc_dip4 },
    { "Free Play",                     2, 0x04, 2, sf2jc_dip5 },
    { "Freeze",                        2, 0x08, 2, sf2jc_dip6 },
    { "Flip Screen",                   2, 0x10, 2, sf2jc_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, sf2jc_dip8 },
    { "Allow Continue",                2, 0x40, 2, sf2jc_dip9 },
    { "Game Mode",                     2, 0x80, 2, sf2jc_dip10 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (Japan 910411) - MAME / FB Alpha set "sf2jf".
 *   MAME cps1.cpp   : ROM_START( sf2jf ), cps1_10MHz, INPUT_PORTS_START( sf2j ), ROT0
 *   MAME cps1_v.cpp : {"sf2jf", CPS_B_15, mapper_STF29}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "sf2" (init DrvInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2jf_roms[] = {
    { "sf2j_30f.11e", 0x020000UL, 0xfe39ee33UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2j_37f.11f", 0x020000UL, 0xc1428cc6UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2j_31f.12e", 0x020000UL, 0x69a0a301UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2j_38f.12f", 0x020000UL, 0x1510e4e2UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2j_28f.9e", 0x020000UL, 0xacd8175bUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2j_35f.9f", 0x020000UL, 0xc0a80bd1UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2j_29a.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2j_36a.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2_06.8a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2_08.10a",  0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2_05.7a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2_07.9a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2_15.8c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2_17.10c",  0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2_14.7c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2_16.9c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2_25.8d",   0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2_27.10d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2_24.7d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2_26.9d",   0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_09.12a",  0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2jf_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2jf_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2jf_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jf_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2jf_dip4[] = { { 0x08, "1 Credit/No Continue" }, { 0x00, "2 Credits/Winner Continue" } };
static const zzc_dip_choice_t sf2jf_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jf_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jf_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jf_dip8[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jf_dip9[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2jf_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2jf_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2jf_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2jf_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2jf_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2jf_dip3 },
    { "2 Players Game",                1, 0x08, 2, sf2jf_dip4 },
    { "Free Play",                     2, 0x04, 2, sf2jf_dip5 },
    { "Freeze",                        2, 0x08, 2, sf2jf_dip6 },
    { "Flip Screen",                   2, 0x10, 2, sf2jf_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, sf2jf_dip8 },
    { "Allow Continue",                2, 0x40, 2, sf2jf_dip9 },
    { "Game Mode",                     2, 0x80, 2, sf2jf_dip10 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (Japan 910522) - MAME / FB Alpha set "sf2jh".
 *   MAME cps1.cpp   : ROM_START( sf2jh ), cps1_10MHz, INPUT_PORTS_START( sf2j ), ROT0
 *   MAME cps1_v.cpp : {"sf2jh", CPS_B_13, mapper_STF29}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "sf2" (init DrvInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2jh_roms[] = {
    { "sf2j_30h.11e", 0x020000UL, 0xfe39ee33UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf2j_37h.11f", 0x020000UL, 0x330304b0UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf2j_31h.12e", 0x020000UL, 0x69a0a301UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf2j_38h.12f", 0x020000UL, 0xa659f678UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf2j_28h.9e", 0x020000UL, 0x8a5c8ee0UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf2j_35h.9f", 0x020000UL, 0xc828fc4dUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2j_29a.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2j_36a.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2_06.8a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2_08.10a",  0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2_05.7a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2_07.9a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2_15.8c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2_17.10c",  0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2_14.7c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2_16.9c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2_25.8d",   0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2_27.10d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2_24.7d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2_26.9d",   0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2_09.12a",  0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2jh_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2jh_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2jh_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jh_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2jh_dip4[] = { { 0x08, "1 Credit/No Continue" }, { 0x00, "2 Credits/Winner Continue" } };
static const zzc_dip_choice_t sf2jh_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jh_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jh_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jh_dip8[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jh_dip9[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2jh_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2jh_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2jh_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2jh_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2jh_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2jh_dip3 },
    { "2 Players Game",                1, 0x08, 2, sf2jh_dip4 },
    { "Free Play",                     2, 0x04, 2, sf2jh_dip5 },
    { "Freeze",                        2, 0x08, 2, sf2jh_dip6 },
    { "Flip Screen",                   2, 0x10, 2, sf2jh_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, sf2jh_dip8 },
    { "Allow Continue",                2, 0x40, 2, sf2jh_dip9 },
    { "Game Mode",                     2, 0x80, 2, sf2jh_dip10 }
};

/* ===========================================================================================
 * Street Fighter II: The World Warrior (Japan 920312) - MAME / FB Alpha set "sf2jl".
 *   MAME cps1.cpp   : ROM_START( sf2jl ), cps1_10MHz, INPUT_PORTS_START( sf2j ), ROT0
 *   MAME cps1_v.cpp : {"sf2jl", CPS_B_17, mapper_STF29}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "sf2" (init DrvInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2jl_roms[] = {
    { "sf-2_30l.11e", 0x020000UL, 0x34a1ce02UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "sf-2_37l.11f", 0x020000UL, 0x5b630ed2UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "sf-2_31l.12e", 0x020000UL, 0x64ebc8d2UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "sf-2_38l.12f", 0x020000UL, 0x73847443UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "sf-2_28l.9e", 0x020000UL, 0xeee2b426UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "sf-2_35l.9f", 0x020000UL, 0xeca8b452UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "sf2j_29a.10e", 0x020000UL, 0xbb4af315UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "sf2j_36a.10f", 0x020000UL, 0xc02a13ebUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "sf2_06.8a",   0x080000UL, 0x22c9cc8eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sf2_08.10a",  0x080000UL, 0x57213be8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sf2_05.7a",   0x080000UL, 0xba529b4fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sf2_07.9a",   0x080000UL, 0x4b1b33a8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sf2_15.8c",   0x080000UL, 0x2c7e2229UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sf2_17.10c",  0x080000UL, 0xb5548f17UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sf2_14.7c",   0x080000UL, 0x14b84312UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sf2_16.9c",   0x080000UL, 0x5e9cd89aUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sf2_25.8d",   0x080000UL, 0x994bfa58UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sf2_27.10d",  0x080000UL, 0x3e66ad9dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sf2_24.7d",   0x080000UL, 0xc1befaa8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sf2_26.9d",   0x080000UL, 0x0627c831UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sf2j_09.12a", 0x010000UL, 0xa4823a1bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sf2j_18.11c", 0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sf2j_19.12c", 0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2jl_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2jl_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2jl_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jl_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2jl_dip4[] = { { 0x08, "1 Credit/No Continue" }, { 0x00, "2 Credits/Winner Continue" } };
static const zzc_dip_choice_t sf2jl_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jl_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jl_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jl_dip8[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2jl_dip9[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2jl_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2jl_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2jl_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2jl_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2jl_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2jl_dip3 },
    { "2 Players Game",                1, 0x08, 2, sf2jl_dip4 },
    { "Free Play",                     2, 0x04, 2, sf2jl_dip5 },
    { "Freeze",                        2, 0x08, 2, sf2jl_dip6 },
    { "Flip Screen",                   2, 0x10, 2, sf2jl_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, sf2jl_dip8 },
    { "Allow Continue",                2, 0x40, 2, sf2jl_dip9 },
    { "Game Mode",                     2, 0x80, 2, sf2jl_dip10 }
};

/* ===========================================================================================
 * Street Fighter II': Champion Edition (World 920513) - MAME / FB Alpha set "sf2ce" (parent).
 *   MAME cps1.cpp   : ROM_START( sf2ce ), cps1_12MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2ce", CPS_B_21_DEF, mapper_S9263B}
 *   FB Alpha 2012   : driver "sf2ce" (same ROM set by CRC32), init Sf2ceInit, ConfigTable CPS_B_21_DEF/mapper_S9263B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ce_roms[] = {
    { "s92e_23b.8f", 0x080000UL, 0x0aaa1a3aUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "s92_22b.7f",  0x080000UL, 0x2bbe15edUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "s92_21a.6f",  0x080000UL, 0x925a7877UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "s92-1m.3a",   0x080000UL, 0x03b0d852UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "s92-3m.5a",   0x080000UL, 0x840289ecUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "s92-2m.4a",   0x080000UL, 0xcdb5f027UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "s92-4m.6a",   0x080000UL, 0xe2799472UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "s92-5m.7a",   0x080000UL, 0xba8a2761UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "s92-7m.9a",   0x080000UL, 0xe584bfb5UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "s92-6m.8a",   0x080000UL, 0x21e3f87dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "s92-8m.10a",  0x080000UL, 0xbefc47dfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "s92-10m.3c",  0x080000UL, 0x960687d5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "s92-12m.5c",  0x080000UL, 0x978ecd18UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "s92-11m.4c",  0x080000UL, 0xd6ec9a0aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "s92-13m.6c",  0x080000UL, 0xed2c67f6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "s92_09.11a",  0x010000UL, 0x08f6b60eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "s92_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "s92_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ce_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ce_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ce_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ce_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ce_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ce_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ce_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ce_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ce_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ce_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ce_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ce_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ce_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ce_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ce_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2ce_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2ce_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2ce_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ce_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2ce_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2ce_dip9 }
};

/* ===========================================================================================
 * Street Fighter II': Champion Edition (World 920313) - MAME / FB Alpha set "sf2ceea".
 *   MAME cps1.cpp   : ROM_START( sf2ceea ), cps1_12MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2ceea", CPS_B_21_DEF, mapper_S9263B}
 *   FB Alpha 2012   : driver "sf2ceea" (same ROM set by CRC32), init Sf2ceInit, ConfigTable CPS_B_21_DEF/mapper_S9263B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ceea_roms[] = {
    { "s92e_23a.8f", 0x080000UL, 0x3f846b74UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "s92_22a.7f",  0x080000UL, 0x99f1cca4UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "s92_21a.6f",  0x080000UL, 0x925a7877UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "s92-1m.3a",   0x080000UL, 0x03b0d852UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "s92-3m.5a",   0x080000UL, 0x840289ecUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "s92-2m.4a",   0x080000UL, 0xcdb5f027UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "s92-4m.6a",   0x080000UL, 0xe2799472UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "s92-5m.7a",   0x080000UL, 0xba8a2761UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "s92-7m.9a",   0x080000UL, 0xe584bfb5UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "s92-6m.8a",   0x080000UL, 0x21e3f87dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "s92-8m.10a",  0x080000UL, 0xbefc47dfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "s92-10m.3c",  0x080000UL, 0x960687d5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "s92-12m.5c",  0x080000UL, 0x978ecd18UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "s92-11m.4c",  0x080000UL, 0xd6ec9a0aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "s92-13m.6c",  0x080000UL, 0xed2c67f6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "s92_09.11a",  0x010000UL, 0x08f6b60eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "s92_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "s92_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ceea_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ceea_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ceea_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceea_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ceea_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceea_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceea_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceea_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceea_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ceea_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ceea_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ceea_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ceea_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ceea_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ceea_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2ceea_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2ceea_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2ceea_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ceea_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2ceea_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2ceea_dip9 }
};

/* ===========================================================================================
 * Street Fighter II': Champion Edition (World 920803) - MAME / FB Alpha set "sf2ceec".
 *   MAME cps1.cpp   : ROM_START( sf2ceec ), cps1_12MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2ceec", CPS_B_21_DEF, mapper_S9263B}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "sf2ce" (init Sf2ceInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ceec_roms[] = {
    { "s92e_23c.8f", 0x080000UL, 0x994b408dUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "s92_22c.7f",  0x080000UL, 0x5fd8630bUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "s92_21a.6f",  0x080000UL, 0x925a7877UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "s92-1m.3a",   0x080000UL, 0x03b0d852UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "s92-3m.5a",   0x080000UL, 0x840289ecUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "s92-2m.4a",   0x080000UL, 0xcdb5f027UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "s92-4m.6a",   0x080000UL, 0xe2799472UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "s92-5m.7a",   0x080000UL, 0xba8a2761UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "s92-7m.9a",   0x080000UL, 0xe584bfb5UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "s92-6m.8a",   0x080000UL, 0x21e3f87dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "s92-8m.10a",  0x080000UL, 0xbefc47dfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "s92-10m.3c",  0x080000UL, 0x960687d5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "s92-12m.5c",  0x080000UL, 0x978ecd18UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "s92-11m.4c",  0x080000UL, 0xd6ec9a0aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "s92-13m.6c",  0x080000UL, 0xed2c67f6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "s92_09.11a",  0x010000UL, 0x08f6b60eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "s92_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "s92_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ceec_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ceec_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ceec_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceec_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ceec_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceec_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceec_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceec_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceec_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ceec_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ceec_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ceec_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ceec_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ceec_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ceec_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2ceec_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2ceec_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2ceec_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ceec_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2ceec_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2ceec_dip9 }
};

/* ===========================================================================================
 * Street Fighter II': Champion Edition (USA 920313) - MAME / FB Alpha set "sf2ceua".
 *   MAME cps1.cpp   : ROM_START( sf2ceua ), cps1_12MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2ceua", CPS_B_21_DEF, mapper_S9263B}
 *   FB Alpha 2012   : driver "sf2ceua" (same ROM set by CRC32), init Sf2ceInit, ConfigTable CPS_B_21_DEF/mapper_S9263B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ceua_roms[] = {
    { "s92u_23a.8f", 0x080000UL, 0xac44415bUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "s92_22a.7f",  0x080000UL, 0x99f1cca4UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "s92_21a.6f",  0x080000UL, 0x925a7877UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "s92-1m.3a",   0x080000UL, 0x03b0d852UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "s92-3m.5a",   0x080000UL, 0x840289ecUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "s92-2m.4a",   0x080000UL, 0xcdb5f027UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "s92-4m.6a",   0x080000UL, 0xe2799472UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "s92-5m.7a",   0x080000UL, 0xba8a2761UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "s92-7m.9a",   0x080000UL, 0xe584bfb5UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "s92-6m.8a",   0x080000UL, 0x21e3f87dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "s92-8m.10a",  0x080000UL, 0xbefc47dfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "s92-10m.3c",  0x080000UL, 0x960687d5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "s92-12m.5c",  0x080000UL, 0x978ecd18UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "s92-11m.4c",  0x080000UL, 0xd6ec9a0aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "s92-13m.6c",  0x080000UL, 0xed2c67f6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "s92_09.11a",  0x010000UL, 0x08f6b60eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "s92_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "s92_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ceua_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ceua_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ceua_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceua_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ceua_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceua_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceua_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceua_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceua_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ceua_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ceua_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ceua_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ceua_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ceua_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ceua_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2ceua_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2ceua_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2ceua_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ceua_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2ceua_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2ceua_dip9 }
};

/* ===========================================================================================
 * Street Fighter II': Champion Edition (USA 920513) - MAME / FB Alpha set "sf2ceub".
 *   MAME cps1.cpp   : ROM_START( sf2ceub ), cps1_12MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2ceub", CPS_B_21_DEF, mapper_S9263B}
 *   FB Alpha 2012   : driver "sf2ceub" (same ROM set by CRC32), init Sf2ceInit, ConfigTable CPS_B_21_DEF/mapper_S9263B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ceub_roms[] = {
    { "s92u_23b.8f", 0x080000UL, 0x996a3015UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "s92_22b.7f",  0x080000UL, 0x2bbe15edUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "s92_21a.6f",  0x080000UL, 0x925a7877UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "s92-1m.3a",   0x080000UL, 0x03b0d852UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "s92-3m.5a",   0x080000UL, 0x840289ecUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "s92-2m.4a",   0x080000UL, 0xcdb5f027UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "s92-4m.6a",   0x080000UL, 0xe2799472UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "s92-5m.7a",   0x080000UL, 0xba8a2761UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "s92-7m.9a",   0x080000UL, 0xe584bfb5UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "s92-6m.8a",   0x080000UL, 0x21e3f87dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "s92-8m.10a",  0x080000UL, 0xbefc47dfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "s92-10m.3c",  0x080000UL, 0x960687d5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "s92-12m.5c",  0x080000UL, 0x978ecd18UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "s92-11m.4c",  0x080000UL, 0xd6ec9a0aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "s92-13m.6c",  0x080000UL, 0xed2c67f6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "s92_09.11a",  0x010000UL, 0x08f6b60eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "s92_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "s92_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ceub_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ceub_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ceub_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceub_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ceub_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceub_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceub_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceub_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceub_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ceub_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ceub_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ceub_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ceub_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ceub_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ceub_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2ceub_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2ceub_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2ceub_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ceub_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2ceub_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2ceub_dip9 }
};

/* ===========================================================================================
 * Street Fighter II': Champion Edition (USA 920803) - MAME / FB Alpha set "sf2ceuc".
 *   MAME cps1.cpp   : ROM_START( sf2ceuc ), cps1_12MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2ceuc", CPS_B_21_DEF, mapper_S9263B}
 *   FB Alpha 2012   : driver "sf2ceuc" (same ROM set by CRC32), init Sf2ceInit, ConfigTable CPS_B_21_DEF/mapper_S9263B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ceuc_roms[] = {
    { "s92u_23c.8f", 0x080000UL, 0x0a8b6aa2UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "s92_22c.7f",  0x080000UL, 0x5fd8630bUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "s92_21a.6f",  0x080000UL, 0x925a7877UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "s92-1m.3a",   0x080000UL, 0x03b0d852UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "s92-3m.5a",   0x080000UL, 0x840289ecUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "s92-2m.4a",   0x080000UL, 0xcdb5f027UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "s92-4m.6a",   0x080000UL, 0xe2799472UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "s92-5m.7a",   0x080000UL, 0xba8a2761UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "s92-7m.9a",   0x080000UL, 0xe584bfb5UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "s92-6m.8a",   0x080000UL, 0x21e3f87dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "s92-8m.10a",  0x080000UL, 0xbefc47dfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "s92-10m.3c",  0x080000UL, 0x960687d5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "s92-12m.5c",  0x080000UL, 0x978ecd18UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "s92-11m.4c",  0x080000UL, 0xd6ec9a0aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "s92-13m.6c",  0x080000UL, 0xed2c67f6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "s92_09.11a",  0x010000UL, 0x08f6b60eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "s92_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "s92_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ceuc_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ceuc_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ceuc_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceuc_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ceuc_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceuc_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceuc_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceuc_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceuc_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ceuc_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ceuc_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ceuc_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ceuc_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ceuc_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ceuc_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2ceuc_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2ceuc_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2ceuc_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ceuc_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2ceuc_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2ceuc_dip9 }
};

/* ===========================================================================================
 * Street Fighter II': Champion Edition (Taiwan 920313) - MAME / FB Alpha set "sf2cet".
 *   MAME cps1.cpp   : ROM_START( sf2cet ), cps1_12MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2cet", CPS_B_21_DEF, mapper_S9263B}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "sf2ce" (init Sf2ceInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2cet_roms[] = {
    { "s92t_23a.8f", 0x080000UL, 0xd7c28adeUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "s92_22a.7f",  0x080000UL, 0x99f1cca4UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "s92_21a.6f",  0x080000UL, 0x925a7877UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "s92-1m.3a",   0x080000UL, 0x03b0d852UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "s92-3m.5a",   0x080000UL, 0x840289ecUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "s92-2m.4a",   0x080000UL, 0xcdb5f027UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "s92-4m.6a",   0x080000UL, 0xe2799472UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "s92-5m.7a",   0x080000UL, 0xba8a2761UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "s92-7m.9a",   0x080000UL, 0xe584bfb5UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "s92-6m.8a",   0x080000UL, 0x21e3f87dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "s92-8m.10a",  0x080000UL, 0xbefc47dfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "s92-10m.3c",  0x080000UL, 0x960687d5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "s92-12m.5c",  0x080000UL, 0x978ecd18UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "s92-11m.4c",  0x080000UL, 0xd6ec9a0aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "s92-13m.6c",  0x080000UL, 0xed2c67f6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "s92_09.11a",  0x010000UL, 0x08f6b60eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "s92_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "s92_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2cet_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2cet_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2cet_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2cet_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2cet_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2cet_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2cet_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2cet_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2cet_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2cet_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2cet_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2cet_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2cet_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2cet_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2cet_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2cet_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2cet_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2cet_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2cet_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2cet_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2cet_dip9 }
};

/* ===========================================================================================
 * Street Fighter II': Champion Edition (Japan 920322) - MAME / FB Alpha set "sf2ceja".
 *   MAME cps1.cpp   : ROM_START( sf2ceja ), cps1_12MHz, INPUT_PORTS_START( sf2cej ), ROT0
 *   MAME cps1_v.cpp : {"sf2ceja", CPS_B_21_DEF, mapper_S9263B}
 *   FB Alpha 2012   : driver "sf2ceja" (same ROM set by CRC32), init Sf2ceInit, ConfigTable CPS_B_21_DEF/mapper_S9263B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2ceja_roms[] = {
    { "s92j_23a.8f", 0x080000UL, 0x4f42bb5aUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "s92j_22a.7f", 0x080000UL, 0xc4f64bcdUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "s92_21a.6f",  0x080000UL, 0x925a7877UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "s92_01.3a",   0x080000UL, 0x03b0d852UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "s92_02.4a",   0x080000UL, 0x840289ecUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "s92_03.5a",   0x080000UL, 0xcdb5f027UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "s92_04.6a",   0x080000UL, 0xe2799472UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "s92_05.7a",   0x080000UL, 0xba8a2761UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "s92_06.8a",   0x080000UL, 0xe584bfb5UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "s92_07.9a",   0x080000UL, 0x21e3f87dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "s92_08.10a",  0x080000UL, 0xbefc47dfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "s92_10.3c",   0x080000UL, 0x960687d5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "s92_11.4c",   0x080000UL, 0x978ecd18UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "s92_12.5c",   0x080000UL, 0xd6ec9a0aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "s92_13.6c",   0x080000UL, 0xed2c67f6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "s92_09.12a",  0x010000UL, 0x08f6b60eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "s92_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "s92_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2ceja_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ceja_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2ceja_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceja_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2ceja_dip4[] = { { 0x08, "2 Credits/Winner Continue" }, { 0x00, "1 Credit/No Continue" } };
static const zzc_dip_choice_t sf2ceja_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceja_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceja_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceja_dip8[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2ceja_dip9[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2ceja_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2ceja_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2ceja_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2ceja_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2ceja_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2ceja_dip3 },
    { "2 Players Game",                1, 0x08, 2, sf2ceja_dip4 },
    { "Free Play",                     2, 0x04, 2, sf2ceja_dip5 },
    { "Freeze",                        2, 0x08, 2, sf2ceja_dip6 },
    { "Flip Screen",                   2, 0x10, 2, sf2ceja_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, sf2ceja_dip8 },
    { "Allow Continue",                2, 0x40, 2, sf2ceja_dip9 },
    { "Game Mode",                     2, 0x80, 2, sf2ceja_dip10 }
};

/* ===========================================================================================
 * Street Fighter II': Champion Edition (Japan 920513) - MAME / FB Alpha set "sf2cejb".
 *   MAME cps1.cpp   : ROM_START( sf2cejb ), cps1_12MHz, INPUT_PORTS_START( sf2cej ), ROT0
 *   MAME cps1_v.cpp : {"sf2cejb", CPS_B_21_DEF, mapper_S9263B}
 *   FB Alpha 2012   : driver "sf2cejb" (same ROM set by CRC32), init Sf2ceInit, ConfigTable CPS_B_21_DEF/mapper_S9263B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2cejb_roms[] = {
    { "s92j_23b.8f", 0x080000UL, 0x140876c5UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "s92j_22b.7f", 0x080000UL, 0x2fbb3bfeUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "s92_21a.6f",  0x080000UL, 0x925a7877UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "s92_01.3a",   0x080000UL, 0x03b0d852UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "s92_02.4a",   0x080000UL, 0x840289ecUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "s92_03.5a",   0x080000UL, 0xcdb5f027UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "s92_04.6a",   0x080000UL, 0xe2799472UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "s92_05.7a",   0x080000UL, 0xba8a2761UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "s92_06.8a",   0x080000UL, 0xe584bfb5UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "s92_07.9a",   0x080000UL, 0x21e3f87dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "s92_08.10a",  0x080000UL, 0xbefc47dfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "s92_10.3c",   0x080000UL, 0x960687d5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "s92_11.4c",   0x080000UL, 0x978ecd18UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "s92_12.5c",   0x080000UL, 0xd6ec9a0aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "s92_13.6c",   0x080000UL, 0xed2c67f6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "s92_09.12a",  0x010000UL, 0x08f6b60eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "s92_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "s92_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2cejb_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2cejb_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2cejb_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2cejb_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2cejb_dip4[] = { { 0x08, "2 Credits/Winner Continue" }, { 0x00, "1 Credit/No Continue" } };
static const zzc_dip_choice_t sf2cejb_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2cejb_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2cejb_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2cejb_dip8[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2cejb_dip9[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2cejb_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2cejb_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2cejb_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2cejb_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2cejb_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2cejb_dip3 },
    { "2 Players Game",                1, 0x08, 2, sf2cejb_dip4 },
    { "Free Play",                     2, 0x04, 2, sf2cejb_dip5 },
    { "Freeze",                        2, 0x08, 2, sf2cejb_dip6 },
    { "Flip Screen",                   2, 0x10, 2, sf2cejb_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, sf2cejb_dip8 },
    { "Allow Continue",                2, 0x40, 2, sf2cejb_dip9 },
    { "Game Mode",                     2, 0x80, 2, sf2cejb_dip10 }
};

/* ===========================================================================================
 * Street Fighter II': Champion Edition (Japan 920803) - MAME / FB Alpha set "sf2cejc".
 *   MAME cps1.cpp   : ROM_START( sf2cejc ), cps1_12MHz, INPUT_PORTS_START( sf2cej ), ROT0
 *   MAME cps1_v.cpp : {"sf2cejc", CPS_B_21_DEF, mapper_S9263B}
 *   FB Alpha 2012   : driver "sf2cejc" (same ROM set by CRC32), init Sf2ceInit, ConfigTable CPS_B_21_DEF/mapper_S9263B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2cejc_roms[] = {
    { "s92j_23c.8f", 0x080000UL, 0xf0120635UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "s92j_22c.7f", 0x080000UL, 0x8c0b2ed6UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "s92j_21a.6f", 0x080000UL, 0x925a7877UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "s92_01.3a",   0x080000UL, 0x03b0d852UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "s92_02.4a",   0x080000UL, 0x840289ecUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "s92_03.5a",   0x080000UL, 0xcdb5f027UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "s92_04.6a",   0x080000UL, 0xe2799472UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "s92_05.7a",   0x080000UL, 0xba8a2761UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "s92_06.8a",   0x080000UL, 0xe584bfb5UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "s92_07.9a",   0x080000UL, 0x21e3f87dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "s92_08.10a",  0x080000UL, 0xbefc47dfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "s92_10.3c",   0x080000UL, 0x960687d5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "s92_11.4c",   0x080000UL, 0x978ecd18UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "s92_12.5c",   0x080000UL, 0xd6ec9a0aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "s92_13.6c",   0x080000UL, 0xed2c67f6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "s92_09.12a",  0x010000UL, 0x08f6b60eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "s92_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "s92_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2cejc_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2cejc_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2cejc_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2cejc_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2cejc_dip4[] = { { 0x08, "2 Credits/Winner Continue" }, { 0x00, "1 Credit/No Continue" } };
static const zzc_dip_choice_t sf2cejc_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2cejc_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2cejc_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2cejc_dip8[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2cejc_dip9[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2cejc_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2cejc_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2cejc_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2cejc_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2cejc_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2cejc_dip3 },
    { "2 Players Game",                1, 0x08, 2, sf2cejc_dip4 },
    { "Free Play",                     2, 0x04, 2, sf2cejc_dip5 },
    { "Freeze",                        2, 0x08, 2, sf2cejc_dip6 },
    { "Flip Screen",                   2, 0x10, 2, sf2cejc_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, sf2cejc_dip8 },
    { "Allow Continue",                2, 0x40, 2, sf2cejc_dip9 },
    { "Game Mode",                     2, 0x80, 2, sf2cejc_dip10 }
};

/* ===========================================================================================
 * Street Fighter II': Hyper Fighting (World 921209) - MAME / FB Alpha set "sf2hf" (parent).
 *   MAME cps1.cpp   : ROM_START( sf2hf ), cps1_12MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2hf", CPS_B_21_DEF, mapper_S9263B}
 *   FB Alpha 2012   : driver "sf2hf" (same ROM set by CRC32), init Sf2ceInit, ConfigTable CPS_B_21_DEF/mapper_S9263B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2hf_roms[] = {
    { "s2te_23.8f",  0x080000UL, 0x2dd72514UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "s2te_22.7f",  0x080000UL, 0xaea6e035UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "s2te_21.6f",  0x080000UL, 0xfd200288UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "s92-1m.3a",   0x080000UL, 0x03b0d852UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "s92-3m.5a",   0x080000UL, 0x840289ecUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "s92-2m.4a",   0x080000UL, 0xcdb5f027UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "s92-4m.6a",   0x080000UL, 0xe2799472UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "s92-5m.7a",   0x080000UL, 0xba8a2761UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "s92-7m.9a",   0x080000UL, 0xe584bfb5UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "s92-6m.8a",   0x080000UL, 0x21e3f87dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "s92-8m.10a",  0x080000UL, 0xbefc47dfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "s92-10m.3c",  0x080000UL, 0x960687d5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "s92-12m.5c",  0x080000UL, 0x978ecd18UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "s92-11m.4c",  0x080000UL, 0xd6ec9a0aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "s92-13m.6c",  0x080000UL, 0xed2c67f6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "s92_09.11a",  0x010000UL, 0x08f6b60eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "s92_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "s92_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2hf_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2hf_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2hf_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2hf_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2hf_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2hf_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2hf_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2hf_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2hf_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2hf_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2hf_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2hf_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2hf_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2hf_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2hf_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2hf_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2hf_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2hf_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2hf_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2hf_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2hf_dip9 }
};

/* ===========================================================================================
 * Street Fighter II': Hyper Fighting (USA 921209) - MAME / FB Alpha set "sf2hfu".
 *   MAME cps1.cpp   : ROM_START( sf2hfu ), cps1_12MHz, INPUT_PORTS_START( sf2 ), ROT0
 *   MAME cps1_v.cpp : {"sf2hfu", CPS_B_21_DEF, mapper_S9263B}
 *   FB Alpha 2012   : driver "sf2hfu" (same ROM set by CRC32), init Sf2ceInit, ConfigTable CPS_B_21_DEF/mapper_S9263B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2hfu_roms[] = {
    { "s2tu_23.8f",  0x080000UL, 0x89a1fc38UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "s2tu_22.7f",  0x080000UL, 0xaea6e035UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "s2tu_21.6f",  0x080000UL, 0xfd200288UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "s92-1m.3a",   0x080000UL, 0x03b0d852UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "s92-3m.5a",   0x080000UL, 0x840289ecUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "s92-2m.4a",   0x080000UL, 0xcdb5f027UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "s92-4m.6a",   0x080000UL, 0xe2799472UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "s92-5m.7a",   0x080000UL, 0xba8a2761UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "s92-7m.9a",   0x080000UL, 0xe584bfb5UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "s92-6m.8a",   0x080000UL, 0x21e3f87dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "s92-8m.10a",  0x080000UL, 0xbefc47dfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "s92-10m.3c",  0x080000UL, 0x960687d5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "s92-12m.5c",  0x080000UL, 0x978ecd18UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "s92-11m.4c",  0x080000UL, 0xd6ec9a0aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "s92-13m.6c",  0x080000UL, 0xed2c67f6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "s92_09.11a",  0x010000UL, 0x08f6b60eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "s92_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "s92_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2hfu_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2hfu_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2hfu_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2hfu_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2hfu_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2hfu_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2hfu_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2hfu_dip7[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2hfu_dip8[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2hfu_dip9[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2hfu_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2hfu_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2hfu_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2hfu_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2hfu_dip3 },
    { "Free Play",                     2, 0x04, 2, sf2hfu_dip4 },
    { "Freeze",                        2, 0x08, 2, sf2hfu_dip5 },
    { "Flip Screen",                   2, 0x10, 2, sf2hfu_dip6 },
    { "Demo Sounds",                   2, 0x20, 2, sf2hfu_dip7 },
    { "Allow Continue",                2, 0x40, 2, sf2hfu_dip8 },
    { "Game Mode",                     2, 0x80, 2, sf2hfu_dip9 }
};

/* ===========================================================================================
 * Street Fighter II' Turbo: Hyper Fighting (Japan 921209) - MAME / FB Alpha set "sf2hfj".
 *   MAME cps1.cpp   : ROM_START( sf2hfj ), cps1_12MHz, INPUT_PORTS_START( sf2cej ), ROT0
 *   MAME cps1_v.cpp : {"sf2hfj", CPS_B_21_DEF, mapper_S9263B}
 *   FB Alpha 2012   : driver "sf2hfj" (same ROM set by CRC32), init Sf2ceInit, ConfigTable CPS_B_21_DEF/mapper_S9263B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sf2hfj_roms[] = {
    { "s2tj_23.8f",  0x080000UL, 0xea73b4dcUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "s2tj_22.7f",  0x080000UL, 0xaea6e035UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "s2tj_21.6f",  0x080000UL, 0xfd200288UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "s92_01.3a",   0x080000UL, 0x03b0d852UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "s92_02.4a",   0x080000UL, 0x840289ecUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "s92_03.5a",   0x080000UL, 0xcdb5f027UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "s92_04.6a",   0x080000UL, 0xe2799472UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "s92_05.7a",   0x080000UL, 0xba8a2761UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "s92_06.8a",   0x080000UL, 0xe584bfb5UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "s92_07.9a",   0x080000UL, 0x21e3f87dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "s92_08.10a",  0x080000UL, 0xbefc47dfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "s2t_10.3c",   0x080000UL, 0x3c042686UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "s2t_11.4c",   0x080000UL, 0x8b7e7183UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "s2t_12.5c",   0x080000UL, 0x293c888cUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "s2t_13.6c",   0x080000UL, 0x842b35a4UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "s92_09.12a",  0x010000UL, 0x08f6b60eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "s92_18.11c",  0x020000UL, 0x7f162009UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "s92_19.12c",  0x020000UL, 0xbeade53fUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t sf2hfj_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2hfj_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t sf2hfj_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2hfj_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t sf2hfj_dip4[] = { { 0x08, "2 Credits/Winner Continue" }, { 0x00, "1 Credit/No Continue" } };
static const zzc_dip_choice_t sf2hfj_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2hfj_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2hfj_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2hfj_dip8[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t sf2hfj_dip9[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t sf2hfj_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t sf2hfj_dips[] = {
    { "Coin A",                        0, 0x07, 8, sf2hfj_dip0 },
    { "Coin B",                        0, 0x38, 8, sf2hfj_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, sf2hfj_dip2 },
    { "Difficulty",                    1, 0x07, 8, sf2hfj_dip3 },
    { "2 Players Game",                1, 0x08, 2, sf2hfj_dip4 },
    { "Free Play",                     2, 0x04, 2, sf2hfj_dip5 },
    { "Freeze",                        2, 0x08, 2, sf2hfj_dip6 },
    { "Flip Screen",                   2, 0x10, 2, sf2hfj_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, sf2hfj_dip8 },
    { "Allow Continue",                2, 0x40, 2, sf2hfj_dip9 },
    { "Game Mode",                     2, 0x80, 2, sf2hfj_dip10 }
};

/* ===========================================================================================
 * Varth: Operation Thunderstorm (World 920714) - MAME / FB Alpha set "varth" (parent).
 *   MAME cps1.cpp   : ROM_START( varth ), cps1_12MHz, INPUT_PORTS_START( varth ), ROT270
 *   MAME cps1_v.cpp : {"varth", CPS_B_04, mapper_VA63B}
 *   FB Alpha 2012   : driver "varth" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_04/mapper_VA63B
 *   Mapper: mapper_VA24B (MAME) = mapper_VA63B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t varth_roms[] = {
    { "vae_30b.11f", 0x020000UL, 0xadb8d391UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "vae_35b.11h", 0x020000UL, 0x44e5548fUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "vae_31b.12f", 0x020000UL, 0x1749a71cUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "vae_36b.12h", 0x020000UL, 0x5f2e2450UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "vae_28b.9f",  0x020000UL, 0xe524ca50UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "vae_33b.9h",  0x020000UL, 0xc0bbf8c9UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "vae_29b.10f", 0x020000UL, 0x6640996aUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "vae_34b.10h", 0x020000UL, 0xfa59be8aUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "va-5m.7a",    0x080000UL, 0xb1fb726eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "va-7m.9a",    0x080000UL, 0x4c6588cdUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "va-1m.3a",    0x080000UL, 0x0b1ace37UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "va-3m.5a",    0x080000UL, 0x44dfe706UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "va_09.12b",   0x010000UL, 0x7a99446eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "va_18.11c",   0x020000UL, 0xde30510eUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "va_19.12c",   0x020000UL, 0x0610a4acUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t varth_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t varth_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t varth_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varth_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t varth_dip4[] = { { 0x18, "600k and every 1.400k" }, { 0x10, "600k 2.000k and 4500k" }, { 0x08, "1.200k 3.500k" }, { 0x00, "2000k only" } };
static const zzc_dip_choice_t varth_dip5[] = { { 0x02, "1" }, { 0x01, "2" }, { 0x03, "3" }, { 0x00, "4" } };
static const zzc_dip_choice_t varth_dip6[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varth_dip7[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varth_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varth_dip9[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varth_dip10[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t varth_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t varth_dips[] = {
    { "Coin A",                        0, 0x07, 8, varth_dip0 },
    { "Coin B",                        0, 0x38, 8, varth_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, varth_dip2 },
    { "Difficulty",                    1, 0x07, 8, varth_dip3 },
    { "Bonus Life",                    1, 0x18, 4, varth_dip4 },
    { "Lives",                         2, 0x03, 4, varth_dip5 },
    { "Free Play",                     2, 0x04, 2, varth_dip6 },
    { "Freeze",                        2, 0x08, 2, varth_dip7 },
    { "Flip Screen",                   2, 0x10, 2, varth_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, varth_dip9 },
    { "Allow Continue",                2, 0x40, 2, varth_dip10 },
    { "Game Mode",                     2, 0x80, 2, varth_dip11 }
};

/* ===========================================================================================
 * Varth: Operation Thunderstorm (World 920612) - MAME / FB Alpha set "varthr1".
 *   MAME cps1.cpp   : ROM_START( varthr1 ), cps1_12MHz, INPUT_PORTS_START( varth ), ROT270
 *   MAME cps1_v.cpp : {"varthr1", CPS_B_04, mapper_VA63B}
 *   FB Alpha 2012   : driver "varthr1" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_04/mapper_VA63B
 *   Mapper: mapper_VA24B (MAME) = mapper_VA63B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t varthr1_roms[] = {
    { "vae_30a.11f", 0x020000UL, 0x7fcd0091UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "vae_35a.11h", 0x020000UL, 0x35cf9509UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "vae_31a.12f", 0x020000UL, 0x15e5ee81UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "vae_36a.12h", 0x020000UL, 0x153a201eUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "vae_28a.9f",  0x020000UL, 0x7a0e0d25UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "vae_33a.9h",  0x020000UL, 0xf2365922UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "vae_29a.10f", 0x020000UL, 0x5e2cd2c3UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "vae_34a.10h", 0x020000UL, 0x3d9bdf83UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "va-5m.7a",    0x080000UL, 0xb1fb726eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "va-7m.9a",    0x080000UL, 0x4c6588cdUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "va-1m.3a",    0x080000UL, 0x0b1ace37UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "va-3m.5a",    0x080000UL, 0x44dfe706UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "va_09.12b",   0x010000UL, 0x7a99446eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "va_18.11c",   0x020000UL, 0xde30510eUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "va_19.12c",   0x020000UL, 0x0610a4acUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t varthr1_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t varthr1_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t varthr1_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthr1_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t varthr1_dip4[] = { { 0x18, "600k and every 1.400k" }, { 0x10, "600k 2.000k and 4500k" }, { 0x08, "1.200k 3.500k" }, { 0x00, "2000k only" } };
static const zzc_dip_choice_t varthr1_dip5[] = { { 0x02, "1" }, { 0x01, "2" }, { 0x03, "3" }, { 0x00, "4" } };
static const zzc_dip_choice_t varthr1_dip6[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthr1_dip7[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthr1_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthr1_dip9[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthr1_dip10[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t varthr1_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t varthr1_dips[] = {
    { "Coin A",                        0, 0x07, 8, varthr1_dip0 },
    { "Coin B",                        0, 0x38, 8, varthr1_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, varthr1_dip2 },
    { "Difficulty",                    1, 0x07, 8, varthr1_dip3 },
    { "Bonus Life",                    1, 0x18, 4, varthr1_dip4 },
    { "Lives",                         2, 0x03, 4, varthr1_dip5 },
    { "Free Play",                     2, 0x04, 2, varthr1_dip6 },
    { "Freeze",                        2, 0x08, 2, varthr1_dip7 },
    { "Flip Screen",                   2, 0x10, 2, varthr1_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, varthr1_dip9 },
    { "Allow Continue",                2, 0x40, 2, varthr1_dip10 },
    { "Game Mode",                     2, 0x80, 2, varthr1_dip11 }
};

/* ===========================================================================================
 * Varth: Operation Thunderstorm (USA 920612) - MAME / FB Alpha set "varthu".
 *   MAME cps1.cpp   : ROM_START( varthu ), cps1_12MHz, INPUT_PORTS_START( varth ), ROT270
 *   MAME cps1_v.cpp : {"varthu", CPS_B_04, mapper_VA63B}
 *   FB Alpha 2012   : driver "varthu" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_04/mapper_VA63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t varthu_roms[] = {
    { "vau_23a.8f",  0x080000UL, 0xfbe68726UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "vau_22a.7f",  0x080000UL, 0x0ed71bbdUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "va-5m.3a",    0x080000UL, 0xb1fb726eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "va-7m.5a",    0x080000UL, 0x4c6588cdUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "va-1m.4a",    0x080000UL, 0x0b1ace37UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "va-3m.6a",    0x080000UL, 0x44dfe706UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "va_09.11a",   0x010000UL, 0x7a99446eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "va_18.11c",   0x020000UL, 0xde30510eUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "va_19.12c",   0x020000UL, 0x0610a4acUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t varthu_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t varthu_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t varthu_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthu_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t varthu_dip4[] = { { 0x18, "600k and every 1.400k" }, { 0x10, "600k 2.000k and 4500k" }, { 0x08, "1.200k 3.500k" }, { 0x00, "2000k only" } };
static const zzc_dip_choice_t varthu_dip5[] = { { 0x02, "1" }, { 0x01, "2" }, { 0x03, "3" }, { 0x00, "4" } };
static const zzc_dip_choice_t varthu_dip6[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthu_dip7[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthu_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthu_dip9[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthu_dip10[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t varthu_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t varthu_dips[] = {
    { "Coin A",                        0, 0x07, 8, varthu_dip0 },
    { "Coin B",                        0, 0x38, 8, varthu_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, varthu_dip2 },
    { "Difficulty",                    1, 0x07, 8, varthu_dip3 },
    { "Bonus Life",                    1, 0x18, 4, varthu_dip4 },
    { "Lives",                         2, 0x03, 4, varthu_dip5 },
    { "Free Play",                     2, 0x04, 2, varthu_dip6 },
    { "Freeze",                        2, 0x08, 2, varthu_dip7 },
    { "Flip Screen",                   2, 0x10, 2, varthu_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, varthu_dip9 },
    { "Allow Continue",                2, 0x40, 2, varthu_dip10 },
    { "Game Mode",                     2, 0x80, 2, varthu_dip11 }
};

/* ===========================================================================================
 * Varth: Operation Thunderstorm (Japan 920714) - MAME / FB Alpha set "varthj".
 *   MAME cps1.cpp   : ROM_START( varthj ), cps1_12MHz, INPUT_PORTS_START( varth ), ROT270
 *   MAME cps1_v.cpp : {"varthj", CPS_B_21_BT5, mapper_VA22B}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "varth" (init TwelveMhzInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t varthj_roms[] = {
    { "vaj_36b.12f", 0x020000UL, 0x1d798d6aUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "vaj_42b.12h", 0x020000UL, 0x0f720233UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "vaj_37b.13f", 0x020000UL, 0x24414b17UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "vaj_43b.13h", 0x020000UL, 0x34b4b06cUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "vaj_34b.10f", 0x020000UL, 0x87c79aedUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "vaj_40b.10h", 0x020000UL, 0x210b4bd0UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "vaj_35b.11f", 0x020000UL, 0x6b0da69fUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "vaj_41b.11h", 0x020000UL, 0x6542c8a4UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "va_09.4b",    0x020000UL, 0x183dfaa8UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "va_01.4a",    0x020000UL, 0xc41312b5UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "va_13.9b",    0x020000UL, 0x45537e69UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "va_05.9a",    0x020000UL, 0x7065d4e9UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "va_24.5e",    0x020000UL, 0x57191ccfUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "va_17.5c",    0x020000UL, 0x054f5a5bUL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "va_38.8h",    0x020000UL, 0xe117a17eUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "va_32.8f",    0x020000UL, 0x3b4f40b2UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "va_10.5b",    0x020000UL, 0xd62750cdUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "va_02.5a",    0x020000UL, 0x11590325UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "va_14.10b",   0x020000UL, 0xdc2f4783UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "va_06.10a",   0x020000UL, 0x06e833acUL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "va_25.7e",    0x020000UL, 0x51d90690UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "va_18.7c",    0x020000UL, 0xa17817c0UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "va_39.9h",    0x020000UL, 0xb0b12f51UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "va_33.9f",    0x020000UL, 0x4b003af7UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "va_23.13c",   0x010000UL, 0x7a99446eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "va_30.12e",   0x020000UL, 0xde30510eUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "va_31.13e",   0x020000UL, 0x0610a4acUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t varthj_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t varthj_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t varthj_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthj_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t varthj_dip4[] = { { 0x18, "600k and every 1.400k" }, { 0x10, "600k 2.000k and 4500k" }, { 0x08, "1.200k 3.500k" }, { 0x00, "2000k only" } };
static const zzc_dip_choice_t varthj_dip5[] = { { 0x02, "1" }, { 0x01, "2" }, { 0x03, "3" }, { 0x00, "4" } };
static const zzc_dip_choice_t varthj_dip6[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthj_dip7[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthj_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthj_dip9[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthj_dip10[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t varthj_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t varthj_dips[] = {
    { "Coin A",                        0, 0x07, 8, varthj_dip0 },
    { "Coin B",                        0, 0x38, 8, varthj_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, varthj_dip2 },
    { "Difficulty",                    1, 0x07, 8, varthj_dip3 },
    { "Bonus Life",                    1, 0x18, 4, varthj_dip4 },
    { "Lives",                         2, 0x03, 4, varthj_dip5 },
    { "Free Play",                     2, 0x04, 2, varthj_dip6 },
    { "Freeze",                        2, 0x08, 2, varthj_dip7 },
    { "Flip Screen",                   2, 0x10, 2, varthj_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, varthj_dip9 },
    { "Allow Continue",                2, 0x40, 2, varthj_dip10 },
    { "Game Mode",                     2, 0x80, 2, varthj_dip11 }
};

/* ===========================================================================================
 * Varth: Operation Thunderstorm (Japan Resale Ver. 920714) - MAME / FB Alpha set "varthjr".
 *   MAME cps1.cpp   : ROM_START( varthjr ), cps1_12MHz, INPUT_PORTS_START( varth ), ROT270
 *   MAME cps1_v.cpp : {"varthjr", CPS_B_21_BT5, mapper_VA63B}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "varth" (init TwelveMhzInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t varthjr_roms[] = {
    { "vaj_23b.8f",  0x080000UL, 0xad3d3522UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "vaj_22b.7f",  0x080000UL, 0x034e3e55UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "va_01.3a",    0x080000UL, 0xb1fb726eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "va_02.4a",    0x080000UL, 0x4c6588cdUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "va_03.5a",    0x080000UL, 0x0b1ace37UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "va_04.6a",    0x080000UL, 0x44dfe706UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "va_09.12a",   0x010000UL, 0x7a99446eUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "va_18.11c",   0x020000UL, 0xde30510eUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "va_19.12c",   0x020000UL, 0x0610a4acUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t varthjr_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t varthjr_dip1[] = { { 0x00, "4 coins 1 credit" }, { 0x08, "3 coins 1 credit" }, { 0x10, "2 coins 1 credit" }, { 0x38, "1 coin 1 credit" }, { 0x30, "1 coin 2 credits" }, { 0x28, "1 coin 3 credits" }, { 0x20, "1 coin 4 credits" }, { 0x18, "1 coin 6 credits" } };
static const zzc_dip_choice_t varthjr_dip2[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthjr_dip3[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t varthjr_dip4[] = { { 0x18, "600k and every 1.400k" }, { 0x10, "600k 2.000k and 4500k" }, { 0x08, "1.200k 3.500k" }, { 0x00, "2000k only" } };
static const zzc_dip_choice_t varthjr_dip5[] = { { 0x02, "1" }, { 0x01, "2" }, { 0x03, "3" }, { 0x00, "4" } };
static const zzc_dip_choice_t varthjr_dip6[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthjr_dip7[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthjr_dip8[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthjr_dip9[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t varthjr_dip10[] = { { 0x40, "No" }, { 0x00, "Yes" } };
static const zzc_dip_choice_t varthjr_dip11[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t varthjr_dips[] = {
    { "Coin A",                        0, 0x07, 8, varthjr_dip0 },
    { "Coin B",                        0, 0x38, 8, varthjr_dip1 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, varthjr_dip2 },
    { "Difficulty",                    1, 0x07, 8, varthjr_dip3 },
    { "Bonus Life",                    1, 0x18, 4, varthjr_dip4 },
    { "Lives",                         2, 0x03, 4, varthjr_dip5 },
    { "Free Play",                     2, 0x04, 2, varthjr_dip6 },
    { "Freeze",                        2, 0x08, 2, varthjr_dip7 },
    { "Flip Screen",                   2, 0x10, 2, varthjr_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, varthjr_dip9 },
    { "Allow Continue",                2, 0x40, 2, varthjr_dip10 },
    { "Game Mode",                     2, 0x80, 2, varthjr_dip11 }
};

/* ===========================================================================================
 * Mega Man: The Power Battle (CPS1, USA 951006) - MAME / FB Alpha set "megaman" (parent).
 *   MAME cps1.cpp   : ROM_START( megaman ), cps1_12MHz, INPUT_PORTS_START( megaman ), ROT0
 *   MAME cps1_v.cpp : {"megaman", CPS_B_21_DEF, mapper_RCM63B}
 *   FB Alpha 2012   : driver "megaman" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_DEF/mapper_RCM63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t megaman_roms[] = {
    { "rcmu_23b.8f", 0x080000UL, 0x1cd33c7aUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "rcmu_22b.7f", 0x080000UL, 0x708268c4UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "rcmu_21a.6f", 0x080000UL, 0x4376ea95UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "rcm_01.3a",   0x080000UL, 0x6ecdf13fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "rcm_02.4a",   0x080000UL, 0x944d4f0fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "rcm_03.5a",   0x080000UL, 0x36f3073cUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "rcm_04.6a",   0x080000UL, 0x54e622ffUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "rcm_05.7a",   0x080000UL, 0x5dd131fdUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "rcm_06.8a",   0x080000UL, 0xf0faf813UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "rcm_07.9a",   0x080000UL, 0x826de013UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "rcm_08.10a",  0x080000UL, 0xfbff64cfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "rcm_10.3c",   0x080000UL, 0x4dc8ada9UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "rcm_11.4c",   0x080000UL, 0xf2b9ee06UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "rcm_12.5c",   0x080000UL, 0xfed5f203UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "rcm_13.6c",   0x080000UL, 0x5069d4a9UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "rcm_14.7c",   0x080000UL, 0x303be3bdUL, ZZC_RK_GFX_W,         0, 0, 0, 0x600000UL },
    { "rcm_15.8c",   0x080000UL, 0x4f2d372fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x600000UL },
    { "rcm_16.9c",   0x080000UL, 0x93d97fdeUL, ZZC_RK_GFX_W,         0, 0, 0, 0x600004UL },
    { "rcm_17.10c",  0x080000UL, 0x92371042UL, ZZC_RK_GFX_W,         2, 0, 0, 0x600004UL },
    { "rcm_09.11a",  0x010000UL, 0x22ac8f5fUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "rcm_18.11c",  0x020000UL, 0x80f1f8aaUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "rcm_19.12c",  0x020000UL, 0xf257dbe1UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t megaman_dip0[] = { { 0x0f, "9C 1C" }, { 0x10, "8C 1C" }, { 0x11, "7C 1C" }, { 0x12, "6C 1C" }, { 0x13, "5C 1C" }, { 0x14, "4 coins 1 credit" }, { 0x15, "3 coins 1 credit" }, { 0x16, "2 coins 1 credit" }, { 0x0e, "2 Coins to Start, 1 to Continue" }, { 0x1f, "1 coin 1 credit" }, { 0x1e, "1 coin 2 credits" }, { 0x1d, "1 coin 3 credits" }, { 0x1c, "1 coin 4 credits" }, { 0x1b, "1C 5C" }, { 0x1a, "1 coin 6 credits" }, { 0x19, "1C 7C" }, { 0x18, "1C 8C" }, { 0x17, "1C 9C" }, { 0x0d, "Free Play" } };
static const zzc_dip_choice_t megaman_dip1[] = { { 0x20, "1, Common" }, { 0x60, "2, Common" }, { 0x40, "2, Individual" } };
static const zzc_dip_choice_t megaman_dip2[] = { { 0x03, "Easy" }, { 0x02, "Normal" }, { 0x01, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t megaman_dip3[] = { { 0x0c, "100" }, { 0x08, "90" }, { 0x04, "70" }, { 0x00, "60" } };
static const zzc_dip_choice_t megaman_dip4[] = { { 0x00, "Off" }, { 0x40, "On" } };
static const zzc_dip_choice_t megaman_dip5[] = { { 0x01, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t megaman_dip6[] = { { 0x00, "Off" }, { 0x02, "On" } };
static const zzc_dip_choice_t megaman_dip7[] = { { 0x00, "No" }, { 0x04, "Yes" } };
static const zzc_dip_choice_t megaman_dip8[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t megaman_dips[] = {
    { "Coinage",                       0, 0x1f, 19, megaman_dip0 },
    { "Coin slots",                    0, 0x60, 3, megaman_dip1 },
    { "Difficulty",                    1, 0x03, 4, megaman_dip2 },
    { "Time",                          1, 0x0c, 4, megaman_dip3 },
    { "Voice",                         1, 0x40, 2, megaman_dip4 },
    { "Flip Screen",                   2, 0x01, 2, megaman_dip5 },
    { "Demo Sounds",                   2, 0x02, 2, megaman_dip6 },
    { "Allow Continue",                2, 0x04, 2, megaman_dip7 },
    { "Game Mode",                     2, 0x80, 2, megaman_dip8 }
};

/* ===========================================================================================
 * Mega Man: The Power Battle (CPS1, Asia 951006) - MAME / FB Alpha set "megamana".
 *   MAME cps1.cpp   : ROM_START( megamana ), cps1_12MHz, INPUT_PORTS_START( megaman ), ROT0
 *   MAME cps1_v.cpp : {"megamana", CPS_B_21_DEF, mapper_RCM63B}
 *   FB Alpha 2012   : driver "megamana" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_DEF/mapper_RCM63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t megamana_roms[] = {
    { "rcma_23b.8f", 0x080000UL, 0x61e4a397UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "rcma_22b.7f", 0x080000UL, 0x708268c4UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "rcma_21a.6f", 0x080000UL, 0x4376ea95UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "rcm_01.3a",   0x080000UL, 0x6ecdf13fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "rcm_02.4a",   0x080000UL, 0x944d4f0fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "rcm_03.5a",   0x080000UL, 0x36f3073cUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "rcm_04.6a",   0x080000UL, 0x54e622ffUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "rcm_05.7a",   0x080000UL, 0x5dd131fdUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "rcm_06.8a",   0x080000UL, 0xf0faf813UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "rcm_07.9a",   0x080000UL, 0x826de013UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "rcm_08.10a",  0x080000UL, 0xfbff64cfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "rcm_10.3c",   0x080000UL, 0x4dc8ada9UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "rcm_11.4c",   0x080000UL, 0xf2b9ee06UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "rcm_12.5c",   0x080000UL, 0xfed5f203UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "rcm_13.6c",   0x080000UL, 0x5069d4a9UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "rcm_14.7c",   0x080000UL, 0x303be3bdUL, ZZC_RK_GFX_W,         0, 0, 0, 0x600000UL },
    { "rcm_15.8c",   0x080000UL, 0x4f2d372fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x600000UL },
    { "rcm_16.9c",   0x080000UL, 0x93d97fdeUL, ZZC_RK_GFX_W,         0, 0, 0, 0x600004UL },
    { "rcm_17.10c",  0x080000UL, 0x92371042UL, ZZC_RK_GFX_W,         2, 0, 0, 0x600004UL },
    { "rcm_09.12a",  0x020000UL, 0x9632d6efUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "rcm_18.11c",  0x020000UL, 0x80f1f8aaUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "rcm_19.12c",  0x020000UL, 0xf257dbe1UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t megamana_dip0[] = { { 0x0f, "9C 1C" }, { 0x10, "8C 1C" }, { 0x11, "7C 1C" }, { 0x12, "6C 1C" }, { 0x13, "5C 1C" }, { 0x14, "4 coins 1 credit" }, { 0x15, "3 coins 1 credit" }, { 0x16, "2 coins 1 credit" }, { 0x0e, "2 Coins to Start, 1 to Continue" }, { 0x1f, "1 coin 1 credit" }, { 0x1e, "1 coin 2 credits" }, { 0x1d, "1 coin 3 credits" }, { 0x1c, "1 coin 4 credits" }, { 0x1b, "1C 5C" }, { 0x1a, "1 coin 6 credits" }, { 0x19, "1C 7C" }, { 0x18, "1C 8C" }, { 0x17, "1C 9C" }, { 0x0d, "Free Play" } };
static const zzc_dip_choice_t megamana_dip1[] = { { 0x20, "1, Common" }, { 0x60, "2, Common" }, { 0x40, "2, Individual" } };
static const zzc_dip_choice_t megamana_dip2[] = { { 0x03, "Easy" }, { 0x02, "Normal" }, { 0x01, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t megamana_dip3[] = { { 0x0c, "100" }, { 0x08, "90" }, { 0x04, "70" }, { 0x00, "60" } };
static const zzc_dip_choice_t megamana_dip4[] = { { 0x00, "Off" }, { 0x40, "On" } };
static const zzc_dip_choice_t megamana_dip5[] = { { 0x01, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t megamana_dip6[] = { { 0x00, "Off" }, { 0x02, "On" } };
static const zzc_dip_choice_t megamana_dip7[] = { { 0x00, "No" }, { 0x04, "Yes" } };
static const zzc_dip_choice_t megamana_dip8[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t megamana_dips[] = {
    { "Coinage",                       0, 0x1f, 19, megamana_dip0 },
    { "Coin slots",                    0, 0x60, 3, megamana_dip1 },
    { "Difficulty",                    1, 0x03, 4, megamana_dip2 },
    { "Time",                          1, 0x0c, 4, megamana_dip3 },
    { "Voice",                         1, 0x40, 2, megamana_dip4 },
    { "Flip Screen",                   2, 0x01, 2, megamana_dip5 },
    { "Demo Sounds",                   2, 0x02, 2, megamana_dip6 },
    { "Allow Continue",                2, 0x04, 2, megamana_dip7 },
    { "Game Mode",                     2, 0x80, 2, megamana_dip8 }
};

/* ===========================================================================================
 * Rockman: The Power Battle (CPS1, Japan 950922) - MAME / FB Alpha set "rockmanj".
 *   MAME cps1.cpp   : ROM_START( rockmanj ), cps1_12MHz, INPUT_PORTS_START( rockmanj ), ROT0
 *   MAME cps1_v.cpp : {"rockmanj", CPS_B_21_DEF, mapper_RCM63B}
 *   FB Alpha 2012   : driver "rockmanj" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_DEF/mapper_RCM63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t rockmanj_roms[] = {
    { "rcm_23a.8f",  0x080000UL, 0xefd96cb2UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "rcm_22a.7f",  0x080000UL, 0x8729a689UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "rcm_21a.6f",  0x080000UL, 0x517ccde2UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "rcm_01.3a",   0x080000UL, 0x6ecdf13fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "rcm_02.4a",   0x080000UL, 0x944d4f0fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "rcm_03.5a",   0x080000UL, 0x36f3073cUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "rcm_04.6a",   0x080000UL, 0x54e622ffUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "rcm_05.7a",   0x080000UL, 0x5dd131fdUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "rcm_06.8a",   0x080000UL, 0xf0faf813UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "rcm_07.9a",   0x080000UL, 0x826de013UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "rcm_08.10a",  0x080000UL, 0xfbff64cfUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "rcm_10.3c",   0x080000UL, 0x4dc8ada9UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "rcm_11.4c",   0x080000UL, 0xf2b9ee06UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "rcm_12.5c",   0x080000UL, 0xfed5f203UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "rcm_13.6c",   0x080000UL, 0x5069d4a9UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "rcm_14.7c",   0x080000UL, 0x303be3bdUL, ZZC_RK_GFX_W,         0, 0, 0, 0x600000UL },
    { "rcm_15.8c",   0x080000UL, 0x4f2d372fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x600000UL },
    { "rcm_16.9c",   0x080000UL, 0x93d97fdeUL, ZZC_RK_GFX_W,         0, 0, 0, 0x600004UL },
    { "rcm_17.10c",  0x080000UL, 0x92371042UL, ZZC_RK_GFX_W,         2, 0, 0, 0x600004UL },
    { "rcm_09.12a",  0x020000UL, 0x9632d6efUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "rcm_18.11c",  0x020000UL, 0x80f1f8aaUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "rcm_19.12c",  0x020000UL, 0xf257dbe1UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t rockmanj_dip0[] = { { 0x0f, "9C 1C" }, { 0x10, "8C 1C" }, { 0x11, "7C 1C" }, { 0x12, "6C 1C" }, { 0x13, "5C 1C" }, { 0x14, "4 coins 1 credit" }, { 0x15, "3 coins 1 credit" }, { 0x16, "2 coins 1 credit" }, { 0x0e, "2 Coins to Start, 1 to Continue" }, { 0x1f, "1 coin 1 credit" }, { 0x1e, "1 coin 2 credits" }, { 0x1d, "1 coin 3 credits" }, { 0x1c, "1 coin 4 credits" }, { 0x1b, "1C 5C" }, { 0x1a, "1 coin 6 credits" }, { 0x19, "1C 7C" }, { 0x18, "1C 8C" }, { 0x17, "1C 9C" }, { 0x0d, "Free Play" } };
static const zzc_dip_choice_t rockmanj_dip1[] = { { 0x20, "1, Common" }, { 0x60, "2, Common" }, { 0x40, "2, Individual" } };
static const zzc_dip_choice_t rockmanj_dip2[] = { { 0x03, "Easy" }, { 0x02, "Normal" }, { 0x01, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t rockmanj_dip3[] = { { 0x0c, "100" }, { 0x08, "90" }, { 0x04, "70" }, { 0x00, "60" } };
static const zzc_dip_choice_t rockmanj_dip4[] = { { 0x01, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t rockmanj_dip5[] = { { 0x00, "Off" }, { 0x02, "On" } };
static const zzc_dip_choice_t rockmanj_dip6[] = { { 0x00, "No" }, { 0x04, "Yes" } };
static const zzc_dip_choice_t rockmanj_dip7[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t rockmanj_dips[] = {
    { "Coinage",                       0, 0x1f, 19, rockmanj_dip0 },
    { "Coin slots",                    0, 0x60, 3, rockmanj_dip1 },
    { "Difficulty",                    1, 0x03, 4, rockmanj_dip2 },
    { "Time",                          1, 0x0c, 4, rockmanj_dip3 },
    { "Flip Screen",                   2, 0x01, 2, rockmanj_dip4 },
    { "Demo Sounds",                   2, 0x02, 2, rockmanj_dip5 },
    { "Allow Continue",                2, 0x04, 2, rockmanj_dip6 },
    { "Game Mode",                     2, 0x80, 2, rockmanj_dip7 }
};

/* ===========================================================================================
 * Street Fighter Zero (CPS Changer, Japan 951020) - MAME / FB Alpha set "sfzch" (parent).
 *   MAME cps1.cpp   : ROM_START( sfzch ), cps1_12MHz, INPUT_PORTS_START( sfzch ), ROT0
 *   MAME cps1_v.cpp : {"sfzch", CPS_B_21_DEF, mapper_RCM63B}
 *   FB Alpha 2012   : driver "sfzch" (same ROM set by CRC32), init SfzchInit, ConfigTable CPS_B_21_DEF/mapper_sfzch
 *   Mapper: mapper_SFZ63B (MAME) = mapper_RCM63B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sfzch_roms[] = {
    { "sfzch23",     0x080000UL, 0x1140743fUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "sfza22",      0x080000UL, 0x8d9b2480UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "sfzch21",     0x080000UL, 0x5435225dUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "sfza20",      0x080000UL, 0x806e8f38UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x180000UL },
    { "sfz_01.3a",   0x080000UL, 0x0dd53e62UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sfz_02.4a",   0x080000UL, 0x94c31e3fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sfz_03.5a",   0x080000UL, 0x9584ac85UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sfz_04.6a",   0x080000UL, 0xb983624cUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sfz_05.7a",   0x080000UL, 0x2b47b645UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sfz_06.8a",   0x080000UL, 0x74fd9fb1UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sfz_07.9a",   0x080000UL, 0xbb2c734dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sfz_08.10a",  0x080000UL, 0x454f7868UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sfz_10.3c",   0x080000UL, 0x2a7d675eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sfz_11.4c",   0x080000UL, 0xe35546c8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sfz_12.5c",   0x080000UL, 0xf122693aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sfz_13.6c",   0x080000UL, 0x7cf942c8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sfz_14.7c",   0x080000UL, 0x09038c81UL, ZZC_RK_GFX_W,         0, 0, 0, 0x600000UL },
    { "sfz_15.8c",   0x080000UL, 0x1aa17391UL, ZZC_RK_GFX_W,         2, 0, 0, 0x600000UL },
    { "sfz_16.9c",   0x080000UL, 0x19a5abd6UL, ZZC_RK_GFX_W,         0, 0, 0, 0x600004UL },
    { "sfz_17.10c",  0x080000UL, 0x248b3b73UL, ZZC_RK_GFX_W,         2, 0, 0, 0x600004UL },
    { "sfz_09.12a",  0x010000UL, 0xc772628bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sfz_18.11c",  0x020000UL, 0x61022b2dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sfz_19.12c",  0x020000UL, 0x3b5886d5UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_t sfzch_dips[] = {
};

/* ===========================================================================================
 * Street Fighter Alpha: Warriors' Dreams (CPS Changer, Publicity USA 950727) - MAME / FB Alpha set "sfach".
 *   MAME cps1.cpp   : ROM_START( sfach ), cps1_12MHz, INPUT_PORTS_START( sfzch ), ROT0
 *   MAME cps1_v.cpp : {"sfach", CPS_B_21_DEF, mapper_RCM63B}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "sfzch" (init SfzchInit), CPS-B and mapper from MAME
 *   Mapper: mapper_SFZ63B (MAME) = mapper_RCM63B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sfach_roms[] = {
    { "sfach23",     0x080000UL, 0x02a1a853UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "sfza22",      0x080000UL, 0x8d9b2480UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "sfzch21",     0x080000UL, 0x5435225dUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "sfza20",      0x080000UL, 0x806e8f38UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x180000UL },
    { "sfz01",       0x080000UL, 0x0dd53e62UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sfz02",       0x080000UL, 0x94c31e3fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sfz03",       0x080000UL, 0x9584ac85UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sfz04",       0x080000UL, 0xb983624cUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sfz05",       0x080000UL, 0x2b47b645UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sfz06",       0x080000UL, 0x74fd9fb1UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sfz07",       0x080000UL, 0xbb2c734dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sfz08",       0x080000UL, 0x454f7868UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sfz10",       0x080000UL, 0x2a7d675eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sfz11",       0x080000UL, 0xe35546c8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sfz12",       0x080000UL, 0xf122693aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sfz13",       0x080000UL, 0x7cf942c8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sfz14",       0x080000UL, 0x09038c81UL, ZZC_RK_GFX_W,         0, 0, 0, 0x600000UL },
    { "sfz15",       0x080000UL, 0x1aa17391UL, ZZC_RK_GFX_W,         2, 0, 0, 0x600000UL },
    { "sfz16",       0x080000UL, 0x19a5abd6UL, ZZC_RK_GFX_W,         0, 0, 0, 0x600004UL },
    { "sfz17",       0x080000UL, 0x248b3b73UL, ZZC_RK_GFX_W,         2, 0, 0, 0x600004UL },
    { "sfz09",       0x010000UL, 0xc772628bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sfz18",       0x020000UL, 0x61022b2dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sfz19",       0x020000UL, 0x3b5886d5UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_t sfach_dips[] = {
};

/* ===========================================================================================
 * Street Fighter Zero (CPS Changer, Brazil 950727) - MAME / FB Alpha set "sfzbch".
 *   MAME cps1.cpp   : ROM_START( sfzbch ), cps1_12MHz, INPUT_PORTS_START( sfzch ), ROT0
 *   MAME cps1_v.cpp : {"sfzbch", CPS_B_21_DEF, mapper_RCM63B}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "sfzch" (init SfzchInit), CPS-B and mapper from MAME
 *   Mapper: mapper_SFZ63B (MAME) = mapper_RCM63B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t sfzbch_roms[] = {
    { "sfzbch23",    0x080000UL, 0x53699f68UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "sfza22",      0x080000UL, 0x8d9b2480UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "sfzch21",     0x080000UL, 0x5435225dUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "sfza20",      0x080000UL, 0x806e8f38UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x180000UL },
    { "sfz_01.3a",   0x080000UL, 0x0dd53e62UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "sfz_02.4a",   0x080000UL, 0x94c31e3fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "sfz_03.5a",   0x080000UL, 0x9584ac85UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "sfz_04.6a",   0x080000UL, 0xb983624cUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "sfz_05.7a",   0x080000UL, 0x2b47b645UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "sfz_06.8a",   0x080000UL, 0x74fd9fb1UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "sfz_07.9a",   0x080000UL, 0xbb2c734dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "sfz_08.10a",  0x080000UL, 0x454f7868UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "sfz_10.3c",   0x080000UL, 0x2a7d675eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "sfz_11.4c",   0x080000UL, 0xe35546c8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "sfz_12.5c",   0x080000UL, 0xf122693aUL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "sfz_13.6c",   0x080000UL, 0x7cf942c8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "sfz_14.7c",   0x080000UL, 0x09038c81UL, ZZC_RK_GFX_W,         0, 0, 0, 0x600000UL },
    { "sfz_15.8c",   0x080000UL, 0x1aa17391UL, ZZC_RK_GFX_W,         2, 0, 0, 0x600000UL },
    { "sfz_16.9c",   0x080000UL, 0x19a5abd6UL, ZZC_RK_GFX_W,         0, 0, 0, 0x600004UL },
    { "sfz_17.10c",  0x080000UL, 0x248b3b73UL, ZZC_RK_GFX_W,         2, 0, 0, 0x600004UL },
    { "sfz_09.12a",  0x010000UL, 0xc772628bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "sfz_18.11c",  0x020000UL, 0x61022b2dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "sfz_19.12c",  0x020000UL, 0x3b5886d5UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_t sfzbch_dips[] = {
};

/* ===========================================================================================
 * Quiz & Dragons: Capcom Quiz Game (USA 920701) - MAME / FB Alpha set "qad" (parent).
 *   MAME cps1.cpp   : ROM_START( qad ), cps1_12MHz, INPUT_PORTS_START( qad ), ROT0
 *   MAME cps1_v.cpp : {"qad", CPS_B_21_BT7, mapper_QD22B}
 *   FB Alpha 2012   : driver "qad" (same ROM set by CRC32), init QadInit, ConfigTable CPS_B_21_BT7/mapper_QD22B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t qad_roms[] = {
    { "qdu_36a.12f", 0x020000UL, 0xde9c24a0UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "qdu_42a.12h", 0x020000UL, 0xcfe36f0cUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "qdu_37a.13f", 0x020000UL, 0x10d22320UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "qdu_43a.13h", 0x020000UL, 0x15e6beb9UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "qd_09.4b",    0x020000UL, 0x8c3f9f44UL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "qd_01.4a",    0x020000UL, 0xf688cf8fUL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "qd_13.9b",    0x020000UL, 0xafbd551bUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "qd_05.9a",    0x020000UL, 0xc3db0910UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "qd_24.5e",    0x020000UL, 0x2f1bd0ecUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "qd_17.5c",    0x020000UL, 0xa812f9e2UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "qd_38.8h",    0x020000UL, 0xccdddd1fUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "qd_32.8f",    0x020000UL, 0xa8d295d3UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "qd_23.13b",   0x010000UL, 0xcfb5264bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "qdu_30.12c",  0x020000UL, 0xf190da84UL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "qdu_31.13c",  0x020000UL, 0xb7583f73UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t qad_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t qad_dip1[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t qad_dip2[] = { { 0x06, "Easiest" }, { 0x05, "Easy" }, { 0x04, "Normal" }, { 0x03, "Hard" }, { 0x02, "Hardest" } };
static const zzc_dip_choice_t qad_dip3[] = { { 0x18, "Easy" }, { 0x10, "Normal" }, { 0x08, "Hard" }, { 0x00, "Hardest" } };
static const zzc_dip_choice_t qad_dip4[] = { { 0x60, "1" }, { 0x80, "2" }, { 0xa0, "3" }, { 0xc0, "4" }, { 0xe0, "5" } };
static const zzc_dip_choice_t qad_dip5[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t qad_dip6[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t qad_dip7[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t qad_dip8[] = { { 0x00, "Off" }, { 0x20, "On" } };
static const zzc_dip_choice_t qad_dip9[] = { { 0x00, "No" }, { 0x40, "Yes" } };
static const zzc_dip_choice_t qad_dip10[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t qad_dips[] = {
    { "Coinage",                       0, 0x07, 8, qad_dip0 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, qad_dip1 },
    { "Difficulty",                    1, 0x07, 5, qad_dip2 },
    { "Wisdom (questions to win game)", 1, 0x18, 4, qad_dip3 },
    { "Lives",                         1, 0xe0, 5, qad_dip4 },
    { "Free Play",                     2, 0x04, 2, qad_dip5 },
    { "Freeze",                        2, 0x08, 2, qad_dip6 },
    { "Flip Screen",                   2, 0x10, 2, qad_dip7 },
    { "Demo Sounds",                   2, 0x20, 2, qad_dip8 },
    { "Allow Continue",                2, 0x40, 2, qad_dip9 },
    { "Game Mode",                     2, 0x80, 2, qad_dip10 }
};

/* ===========================================================================================
 * Quiz & Dragons: Capcom Quiz Game (Japan Resale Ver. 940921) - MAME / FB Alpha set "qadjr".
 *   MAME cps1.cpp   : ROM_START( qadjr ), cps1_12MHz, INPUT_PORTS_START( qadjr ), ROT0
 *   MAME cps1_v.cpp : {"qadjr", CPS_B_21_DEF, mapper_VA63B}
 *   FB Alpha 2012   : driver "qadjr" (same ROM set by CRC32), init QadInit, ConfigTable CPS_B_21_DEF/mapper_QD63B
 *   Mapper: mapper_QAD63B (MAME) = mapper_VA63B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t qadjr_roms[] = {
    { "qad_23a.8f",  0x080000UL, 0x4d3553deUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "qad_22a.7f",  0x080000UL, 0x3191ddd0UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "qad_01.3a",   0x080000UL, 0x9d853b57UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "qad_02.4a",   0x080000UL, 0xb35976c4UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "qad_03.5a",   0x080000UL, 0xcea4ca8cUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "qad_04.6a",   0x080000UL, 0x41b74d1bUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "qad_09.12a",  0x010000UL, 0x733161ccUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "qad_18.11c",  0x020000UL, 0x2bfe6f6aUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "qad_19.12c",  0x020000UL, 0x13d3236bUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t qadjr_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t qadjr_dip1[] = { { 0x40, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t qadjr_dip2[] = { { 0x07, "0" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3" }, { 0x03, "4" } };
static const zzc_dip_choice_t qadjr_dip3[] = { { 0xa0, "1" }, { 0xc0, "2" }, { 0xe0, "3" } };
static const zzc_dip_choice_t qadjr_dip4[] = { { 0x04, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t qadjr_dip5[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t qadjr_dip6[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t qadjr_dip7[] = { { 0x00, "No" }, { 0x40, "Yes" } };
static const zzc_dip_choice_t qadjr_dip8[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_choice_t qadjr_dip9[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_t qadjr_dips[] = {
    { "Coinage",                       0, 0x07, 8, qadjr_dip0 },
    { "2 Coins to Start, 1 to Continue", 0, 0x40, 2, qadjr_dip1 },
    { "Difficulty",                    1, 0x07, 5, qadjr_dip2 },
    { "Lives",                         1, 0xe0, 3, qadjr_dip3 },
    { "Free Play",                     2, 0x04, 2, qadjr_dip4 },
    { "Freeze",                        2, 0x08, 2, qadjr_dip5 },
    { "Flip Screen",                   2, 0x10, 2, qadjr_dip6 },
    { "Allow Continue",                2, 0x40, 2, qadjr_dip7 },
    { "Game Mode",                     2, 0x80, 2, qadjr_dip8 },
    { "Demo Sounds",                   2, 0x20, 2, qadjr_dip9 }
};

/* ===========================================================================================
 * Pnickies (Japan 940608) - MAME / FB Alpha set "pnickj" (parent).
 *   MAME cps1.cpp   : ROM_START( pnickj ), cps1_12MHz, INPUT_PORTS_START( pnickj ), ROT0
 *   MAME cps1_v.cpp : {"pnickj", CPS_B_21_DEF, mapper_PKB10B}
 *   FB Alpha 2012   : driver "pnickj" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_DEF/mapper_PKB10B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t pnickj_roms[] = {
    { "pnij_36.12f", 0x020000UL, 0x2d4ffb2bUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "pnij_42.12h", 0x020000UL, 0xc085dfafUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "pnij_09.4b",  0x020000UL, 0x48177b0aUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000000UL },
    { "pnij_01.4a",  0x020000UL, 0x01a0f311UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000000UL },
    { "pnij_13.9b",  0x020000UL, 0x406451b0UL, ZZC_RK_GFX_B,         2, 0, 0, 0x000000UL },
    { "pnij_05.9a",  0x020000UL, 0x8c515dc0UL, ZZC_RK_GFX_B,         3, 0, 0, 0x000000UL },
    { "pnij_26.5e",  0x020000UL, 0xe2af981eUL, ZZC_RK_GFX_B,         0, 0, 0, 0x000004UL },
    { "pnij_18.5c",  0x020000UL, 0xf17a0e56UL, ZZC_RK_GFX_B,         1, 0, 0, 0x000004UL },
    { "pnij_38.8h",  0x020000UL, 0xeb75bd8cUL, ZZC_RK_GFX_B,         2, 0, 0, 0x000004UL },
    { "pnij_32.8f",  0x020000UL, 0x84560befUL, ZZC_RK_GFX_B,         3, 0, 0, 0x000004UL },
    { "pnij_10.5b",  0x020000UL, 0xc2acc171UL, ZZC_RK_GFX_B,         0, 0, 0, 0x100000UL },
    { "pnij_02.5a",  0x020000UL, 0x0e21fc33UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100000UL },
    { "pnij_14.10b", 0x020000UL, 0x7fe59b19UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100000UL },
    { "pnij_06.10a", 0x020000UL, 0x79f4bfe3UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100000UL },
    { "pnij_27.7e",  0x020000UL, 0x83d5cb0eUL, ZZC_RK_GFX_B,         0, 0, 0, 0x100004UL },
    { "pnij_19.7c",  0x020000UL, 0xaf08b230UL, ZZC_RK_GFX_B,         1, 0, 0, 0x100004UL },
    { "pnij_39.9h",  0x020000UL, 0x70fbe579UL, ZZC_RK_GFX_B,         2, 0, 0, 0x100004UL },
    { "pnij_33.9f",  0x020000UL, 0x3ed2c680UL, ZZC_RK_GFX_B,         3, 0, 0, 0x100004UL },
    { "pnij_17.13b", 0x010000UL, 0xe86f787aUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "pnij_24.12c", 0x020000UL, 0x5092257dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "pnij_25.13c", 0x020000UL, 0x22109aaaUL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};
static const zzc_dip_choice_t pnickj_dip0[] = { { 0x00, "4 coins 1 credit" }, { 0x01, "3 coins 1 credit" }, { 0x02, "2 coins 1 credit" }, { 0x07, "1 coin 1 credit" }, { 0x06, "1 coin 2 credits" }, { 0x05, "1 coin 3 credits" }, { 0x04, "1 coin 4 credits" }, { 0x03, "1 coin 6 credits" } };
static const zzc_dip_choice_t pnickj_dip1[] = { { 0x08, "1" }, { 0x00, "2" } };
static const zzc_dip_choice_t pnickj_dip2[] = { { 0x07, "0 (Easiest)" }, { 0x06, "1" }, { 0x05, "2" }, { 0x04, "3 (Normal)" }, { 0x03, "4" }, { 0x02, "5" }, { 0x01, "6" }, { 0x00, "7 (Hardest)" } };
static const zzc_dip_choice_t pnickj_dip3[] = { { 0xc0, "1 Game Match" }, { 0x80, "3 Games Match" }, { 0x40, "5 Games Match" }, { 0x00, "7 Games Match" } };
static const zzc_dip_choice_t pnickj_dip4[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t pnickj_dip5[] = { { 0x10, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t pnickj_dip6[] = { { 0x20, "Off" }, { 0x00, "On" } };
static const zzc_dip_choice_t pnickj_dip7[] = { { 0x80, "Game" }, { 0x00, "Test" } };
static const zzc_dip_t pnickj_dips[] = {
    { "Coinage",                       0, 0x07, 8, pnickj_dip0 },
    { "Coin Slots",                    0, 0x08, 2, pnickj_dip1 },
    { "Difficulty",                    1, 0x07, 8, pnickj_dip2 },
    { "Vs Play Mode",                  1, 0xc0, 4, pnickj_dip3 },
    { "Freeze",                        2, 0x08, 2, pnickj_dip4 },
    { "Flip Screen",                   2, 0x10, 2, pnickj_dip5 },
    { "Demo Sounds",                   2, 0x20, 2, pnickj_dip6 },
    { "Game Mode",                     2, 0x80, 2, pnickj_dip7 }
};

/* ===================== A5: CPS-1 QSound games (MAME machine "qsound") ===================== */
/* ===========================================================================================
 * Warriors of Fate (World 921031) - MAME / FB Alpha set "wof" (parent).
 *   MAME cps1.cpp   : ROM_START( wof ), qsound, INPUT_PORTS_START( wof ), ROT0
 *   MAME cps1_v.cpp : {"wof", CPS_B_21_QS1, mapper_TK263B}
 *   FB Alpha 2012   : driver "wof" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_QS1/mapper_TK263B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t wof_roms[] = {
    { "tk2e_23c.8f", 0x080000UL, 0x0d708505UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "tk2e_22c.7f", 0x080000UL, 0x608c17e3UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "tk2-1m.3a",   0x080000UL, 0x0d9cb9bfUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "tk2-3m.5a",   0x080000UL, 0x45227027UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "tk2-2m.4a",   0x080000UL, 0xc5ca2460UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "tk2-4m.6a",   0x080000UL, 0xe349551cUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "tk2-5m.7a",   0x080000UL, 0x291f0f0bUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "tk2-7m.9a",   0x080000UL, 0x3edeb949UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "tk2-6m.8a",   0x080000UL, 0x1abd14d6UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "tk2-8m.10a",  0x080000UL, 0xb27948e3UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "tk2_qa.5k",   0x020000UL, 0xc9183a0dUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "tk2-q1.1k",   0x080000UL, 0x611268cfUL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "tk2-q2.2k",   0x080000UL, 0x20f55ca9UL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "tk2-q3.3k",   0x080000UL, 0xbfcf6f52UL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "tk2-q4.4k",   0x080000UL, 0x36642e88UL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL }
};
static const zzc_dip_choice_t wof_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t wof_dips[] = {
    { "Freeze",                        2, 0x08, 2, wof_dip0 }
};

/* ===========================================================================================
 * Warriors of Fate (World 921002) - MAME / FB Alpha set "wofr1".
 *   MAME cps1.cpp   : ROM_START( wofr1 ), qsound, INPUT_PORTS_START( wof ), ROT0
 *   MAME cps1_v.cpp : {"wofr1", CPS_B_21_DEF, mapper_TK263B}
 *   FB Alpha 2012   : driver "wofr1" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_DEF/mapper_TK263B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t wofr1_roms[] = {
    { "tk2e_23b.8f", 0x080000UL, 0x11fb2ed1UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "tk2e_22b.7f", 0x080000UL, 0x479b3f24UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "tk2-1m.3a",   0x080000UL, 0x0d9cb9bfUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "tk2-3m.5a",   0x080000UL, 0x45227027UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "tk2-2m.4a",   0x080000UL, 0xc5ca2460UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "tk2-4m.6a",   0x080000UL, 0xe349551cUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "tk2-5m.7a",   0x080000UL, 0x291f0f0bUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "tk2-7m.9a",   0x080000UL, 0x3edeb949UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "tk2-6m.8a",   0x080000UL, 0x1abd14d6UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "tk2-8m.10a",  0x080000UL, 0xb27948e3UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "tk2_qa.5k",   0x020000UL, 0xc9183a0dUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "tk2-q1.1k",   0x080000UL, 0x611268cfUL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "tk2-q2.2k",   0x080000UL, 0x20f55ca9UL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "tk2-q3.3k",   0x080000UL, 0xbfcf6f52UL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "tk2-q4.4k",   0x080000UL, 0x36642e88UL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL }
};
static const zzc_dip_choice_t wofr1_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t wofr1_dips[] = {
    { "Freeze",                        2, 0x08, 2, wofr1_dip0 }
};

/* ===========================================================================================
 * Warriors of Fate (USA 921031) - MAME / FB Alpha set "wofu".
 *   MAME cps1.cpp   : ROM_START( wofu ), qsound, INPUT_PORTS_START( wof ), ROT0
 *   MAME cps1_v.cpp : {"wofu", CPS_B_21_QS1, mapper_TK263B}
 *   FB Alpha 2012   : driver "wofu" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_QS1/mapper_TK263B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t wofu_roms[] = {
    { "tk2u_23c.8f", 0x080000UL, 0x29b89c12UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "tk2u_22c.7f", 0x080000UL, 0xf5af4774UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "tk2-1m.3a",   0x080000UL, 0x0d9cb9bfUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "tk2-3m.5a",   0x080000UL, 0x45227027UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "tk2-2m.4a",   0x080000UL, 0xc5ca2460UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "tk2-4m.6a",   0x080000UL, 0xe349551cUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "tk2-5m.7a",   0x080000UL, 0x291f0f0bUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "tk2-7m.9a",   0x080000UL, 0x3edeb949UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "tk2-6m.8a",   0x080000UL, 0x1abd14d6UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "tk2-8m.10a",  0x080000UL, 0xb27948e3UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "tk2_qa.5k",   0x020000UL, 0xc9183a0dUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "tk2-q1.1k",   0x080000UL, 0x611268cfUL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "tk2-q2.2k",   0x080000UL, 0x20f55ca9UL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "tk2-q3.3k",   0x080000UL, 0xbfcf6f52UL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "tk2-q4.4k",   0x080000UL, 0x36642e88UL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL }
};
static const zzc_dip_choice_t wofu_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t wofu_dips[] = {
    { "Freeze",                        2, 0x08, 2, wofu_dip0 }
};

/* ===========================================================================================
 * Sangokushi II (Asia 921005) - MAME / FB Alpha set "wofa".
 *   MAME cps1.cpp   : ROM_START( wofa ), qsound, INPUT_PORTS_START( wof ), ROT0
 *   MAME cps1_v.cpp : {"wofa", CPS_B_21_DEF, mapper_TK263B}
 *   FB Alpha 2012   : driver "wofa" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_DEF/mapper_TK263B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t wofa_roms[] = {
    { "tk2a_23c.8f", 0x080000UL, 0x2e024628UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "tk2a_22c.7f", 0x080000UL, 0x900ad4cdUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "tk2-1m.3a",   0x080000UL, 0x0d9cb9bfUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "tk2-3m.5a",   0x080000UL, 0x45227027UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "tk2-2m.4a",   0x080000UL, 0xc5ca2460UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "tk2-4m.6a",   0x080000UL, 0xe349551cUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "tk2-5m.7a",   0x080000UL, 0x291f0f0bUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "tk2-7m.9a",   0x080000UL, 0x3edeb949UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "tk2-6m.8a",   0x080000UL, 0x1abd14d6UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "tk2-8m.10a",  0x080000UL, 0xb27948e3UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "tk2_qa.5k",   0x020000UL, 0xc9183a0dUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "tk2-q1.1k",   0x080000UL, 0x611268cfUL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "tk2-q2.2k",   0x080000UL, 0x20f55ca9UL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "tk2-q3.3k",   0x080000UL, 0xbfcf6f52UL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "tk2-q4.4k",   0x080000UL, 0x36642e88UL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL }
};
static const zzc_dip_choice_t wofa_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t wofa_dips[] = {
    { "Freeze",                        2, 0x08, 2, wofa_dip0 }
};

/* ===========================================================================================
 * Tenchi wo Kurau II: Sekiheki no Tatakai (Japan 921031) - MAME / FB Alpha set "wofj".
 *   MAME cps1.cpp   : ROM_START( wofj ), qsound, INPUT_PORTS_START( wof ), ROT0
 *   MAME cps1_v.cpp : {"wofj", CPS_B_21_QS1, mapper_TK263B}
 *   FB Alpha 2012   : driver "wofj" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_QS1/mapper_TK263B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t wofj_roms[] = {
    { "tk2j_23c.8f", 0x080000UL, 0x9b215a68UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "tk2j_22c.7f", 0x080000UL, 0xb74b09acUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "tk2_01.3a",   0x080000UL, 0x0d9cb9bfUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "tk2_02.4a",   0x080000UL, 0x45227027UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "tk2_03.5a",   0x080000UL, 0xc5ca2460UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "tk2_04.6a",   0x080000UL, 0xe349551cUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "tk2_05.7a",   0x080000UL, 0xe4a44d53UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "tk2_06.8a",   0x080000UL, 0x58066ba8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "tk2_07.9a",   0x080000UL, 0xd706568eUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "tk2_08.10a",  0x080000UL, 0xd4a19a02UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "tk2_qa.5k",   0x020000UL, 0xc9183a0dUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "tk2-q1.1k",   0x080000UL, 0x611268cfUL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "tk2-q2.2k",   0x080000UL, 0x20f55ca9UL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "tk2-q3.3k",   0x080000UL, 0xbfcf6f52UL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "tk2-q4.4k",   0x080000UL, 0x36642e88UL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL }
};
static const zzc_dip_choice_t wofj_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t wofj_dips[] = {
    { "Freeze",                        2, 0x08, 2, wofj_dip0 }
};

/* ===========================================================================================
 * Cadillacs and Dinosaurs (World 930201) - MAME / FB Alpha set "dino" (parent).
 *   MAME cps1.cpp   : ROM_START( dino ), qsound, INPUT_PORTS_START( dino ), ROT0
 *   MAME cps1_v.cpp : {"dino", CPS_B_21_QS2, mapper_CD63B}
 *   FB Alpha 2012   : driver "dino" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_QS2/mapper_CD63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t dino_roms[] = {
    { "cde_23a.8f",  0x080000UL, 0x8f4e585eUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "cde_22a.7f",  0x080000UL, 0x9278aa12UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "cde_21a.6f",  0x080000UL, 0x66d23de2UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "cd-1m.3a",    0x080000UL, 0x8da4f917UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "cd-3m.5a",    0x080000UL, 0x6c40f603UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "cd-2m.4a",    0x080000UL, 0x09c8fc2dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "cd-4m.6a",    0x080000UL, 0x637ff38fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "cd-5m.7a",    0x080000UL, 0x470befeeUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "cd-7m.9a",    0x080000UL, 0x22bfb7a3UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "cd-6m.8a",    0x080000UL, 0xe7599ac4UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "cd-8m.10a",   0x080000UL, 0x211b4b15UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "cd_q.5k",     0x020000UL, 0x605fdb0bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "cd-q1.1k",    0x080000UL, 0x60927775UL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "cd-q2.2k",    0x080000UL, 0x770f4c47UL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "cd-q3.3k",    0x080000UL, 0x2f273ffcUL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "cd-q4.4k",    0x080000UL, 0x2c67821dUL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL }
};
static const zzc_dip_choice_t dino_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t dino_dips[] = {
    { "Freeze",                        2, 0x08, 2, dino_dip0 }
};

/* ===========================================================================================
 * Cadillacs and Dinosaurs (USA 930201) - MAME / FB Alpha set "dinou".
 *   MAME cps1.cpp   : ROM_START( dinou ), qsound, INPUT_PORTS_START( dino ), ROT0
 *   MAME cps1_v.cpp : {"dinou", CPS_B_21_QS2, mapper_CD63B}
 *   FB Alpha 2012   : driver "dinou" is another revision (other ROMs): driver "dinou", init TwelveMhzInit, ConfigTable CPS_B_21_QS2/mapper_CD63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t dinou_roms[] = {
    { "cdu_23a.8f",  0x080000UL, 0x7c2543cdUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "cdu_22a.7f",  0x080000UL, 0xd19f981eUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "cdu_21a.6f",  0x080000UL, 0x66d23de2UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "cd-1m.3a",    0x080000UL, 0x8da4f917UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "cd-3m.5a",    0x080000UL, 0x6c40f603UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "cd-2m.4a",    0x080000UL, 0x09c8fc2dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "cd-4m.6a",    0x080000UL, 0x637ff38fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "cd-5m.7a",    0x080000UL, 0x470befeeUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "cd-7m.9a",    0x080000UL, 0x22bfb7a3UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "cd-6m.8a",    0x080000UL, 0xe7599ac4UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "cd-8m.10a",   0x080000UL, 0x211b4b15UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "cd_q.5k",     0x020000UL, 0x605fdb0bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "cd-q1.1k",    0x080000UL, 0x60927775UL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "cd-q2.2k",    0x080000UL, 0x770f4c47UL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "cd-q3.3k",    0x080000UL, 0x2f273ffcUL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "cd-q4.4k",    0x080000UL, 0x2c67821dUL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL }
};
static const zzc_dip_choice_t dinou_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t dinou_dips[] = {
    { "Freeze",                        2, 0x08, 2, dinou_dip0 }
};

/* ===========================================================================================
 * Cadillacs and Dinosaurs (Asia TW 930223) - MAME / FB Alpha set "dinoa".
 *   MAME cps1.cpp   : ROM_START( dinoa ), qsound, INPUT_PORTS_START( dino ), ROT0
 *   MAME cps1_v.cpp : {"dinoa", CPS_B_21_QS2, mapper_CD63B}
 *   FB Alpha 2012   : no driver for this set; inputs of the parent "dino" (init TwelveMhzInit), CPS-B and mapper from MAME
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t dinoa_roms[] = {
    { "cdt_23.8f",   0x080000UL, 0xf477f7a0UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "cdt_22.7f",   0x080000UL, 0x1e534ca5UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "cdt_21.6f",   0x080000UL, 0x74b04329UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "cd-1m.3a",    0x080000UL, 0x8da4f917UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "cd-3m.5a",    0x080000UL, 0x6c40f603UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "cd-2m.4a",    0x080000UL, 0x09c8fc2dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "cd-4m.6a",    0x080000UL, 0x637ff38fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "cd-5m.7a",    0x080000UL, 0x470befeeUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "cd-7m.9a",    0x080000UL, 0x22bfb7a3UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "cd-6m.8a",    0x080000UL, 0xe7599ac4UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "cd-8m.10a",   0x080000UL, 0x211b4b15UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "cd_q.5k",     0x020000UL, 0x605fdb0bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "cd-q1.1k",    0x080000UL, 0x60927775UL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "cd-q2.2k",    0x080000UL, 0x770f4c47UL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "cd-q3.3k",    0x080000UL, 0x2f273ffcUL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "cd-q4.4k",    0x080000UL, 0x2c67821dUL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL }
};
static const zzc_dip_choice_t dinoa_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t dinoa_dips[] = {
    { "Freeze",                        2, 0x08, 2, dinoa_dip0 }
};

/* ===========================================================================================
 * Cadillacs: Kyouryuu Shin Seiki (Japan 930201) - MAME / FB Alpha set "dinoj".
 *   MAME cps1.cpp   : ROM_START( dinoj ), qsound, INPUT_PORTS_START( dino ), ROT0
 *   MAME cps1_v.cpp : {"dinoj", CPS_B_21_QS2, mapper_CD63B}
 *   FB Alpha 2012   : driver "dinoj" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_QS2/mapper_CD63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t dinoj_roms[] = {
    { "cdj_23a.8f",  0x080000UL, 0x5f3ece96UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "cdj_22a.7f",  0x080000UL, 0xa0d8de29UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "cdj_21a.6f",  0x080000UL, 0x66d23de2UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "cd_01.3a",    0x080000UL, 0x8da4f917UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "cd_02.4a",    0x080000UL, 0x6c40f603UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "cd_03.5a",    0x080000UL, 0x09c8fc2dUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "cd_04.6a",    0x080000UL, 0x637ff38fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "cd_05.7a",    0x080000UL, 0x470befeeUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "cd_06.8a",    0x080000UL, 0x22bfb7a3UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "cd_07.9a",    0x080000UL, 0xe7599ac4UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "cd_08.10a",   0x080000UL, 0x211b4b15UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "cd_q.5k",     0x020000UL, 0x605fdb0bUL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "cd-q1.1k",    0x080000UL, 0x60927775UL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "cd-q2.2k",    0x080000UL, 0x770f4c47UL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "cd-q3.3k",    0x080000UL, 0x2f273ffcUL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "cd-q4.4k",    0x080000UL, 0x2c67821dUL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL }
};
static const zzc_dip_choice_t dinoj_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t dinoj_dips[] = {
    { "Freeze",                        2, 0x08, 2, dinoj_dip0 }
};

/* ===========================================================================================
 * The Punisher (World 930422) - MAME / FB Alpha set "punisher" (parent).
 *   MAME cps1.cpp   : ROM_START( punisher ), qsound, INPUT_PORTS_START( punisher ), ROT0
 *   MAME cps1_v.cpp : {"punisher", CPS_B_21_QS3, mapper_PS63B}
 *   FB Alpha 2012   : driver "punisher" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_QS3/mapper_PS63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t punisher_roms[] = {
    { "pse_26.11e",  0x020000UL, 0x389a99d2UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "pse_30.11f",  0x020000UL, 0x68fb06acUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "pse_27.12e",  0x020000UL, 0x3eb181c3UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "pse_31.12f",  0x020000UL, 0x37108e7bUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "pse_24.9e",   0x020000UL, 0x0f434414UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "pse_28.9f",   0x020000UL, 0xb732345dUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "pse_25.10e",  0x020000UL, 0xb77102e2UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "pse_29.10f",  0x020000UL, 0xec037bceUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "ps_21.6f",    0x080000UL, 0x8affa5a9UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "ps-1m.3a",    0x080000UL, 0x77b7ccabUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ps-3m.5a",    0x080000UL, 0x0122720bUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ps-2m.4a",    0x080000UL, 0x64fa58d4UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ps-4m.6a",    0x080000UL, 0x60da42c8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ps-5m.7a",    0x080000UL, 0xc54ea839UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "ps-7m.9a",    0x080000UL, 0x04c5acbdUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "ps-6m.8a",    0x080000UL, 0xa544f4ccUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "ps-8m.10a",   0x080000UL, 0x8f02f436UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "ps_q.5k",     0x020000UL, 0x49ff4446UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ps-q1.1k",    0x080000UL, 0x31fd8726UL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "ps-q2.2k",    0x080000UL, 0x980a9eefUL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "ps-q3.3k",    0x080000UL, 0x0dd44491UL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "ps-q4.4k",    0x080000UL, 0xbed42f03UL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL }
};
static const zzc_dip_choice_t punisher_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t punisher_dips[] = {
    { "Freeze",                        2, 0x08, 2, punisher_dip0 }
};

/* ===========================================================================================
 * The Punisher (USA 930422) - MAME / FB Alpha set "punisheru".
 *   MAME cps1.cpp   : ROM_START( punisheru ), qsound, INPUT_PORTS_START( punisher ), ROT0
 *   MAME cps1_v.cpp : {"punisheru", CPS_B_21_QS3, mapper_PS63B}
 *   FB Alpha 2012   : driver "punisheru" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_QS3/mapper_PS63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t punisheru_roms[] = {
    { "psu_26.11e",  0x020000UL, 0x9236d121UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "psu_30.11f",  0x020000UL, 0x8320e501UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "psu_27.12e",  0x020000UL, 0x61c960a1UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "psu_31.12f",  0x020000UL, 0x78d4c298UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "psu_24.9e",   0x020000UL, 0x1cfecad7UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "psu_28.9f",   0x020000UL, 0xbdf921c1UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "psu_25.10e",  0x020000UL, 0xc51acc94UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "psu_29.10f",  0x020000UL, 0x52dce1caUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "ps_21.6f",    0x080000UL, 0x8affa5a9UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "ps-1m.3a",    0x080000UL, 0x77b7ccabUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ps-3m.5a",    0x080000UL, 0x0122720bUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ps-2m.4a",    0x080000UL, 0x64fa58d4UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ps-4m.6a",    0x080000UL, 0x60da42c8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ps-5m.7a",    0x080000UL, 0xc54ea839UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "ps-7m.9a",    0x080000UL, 0x04c5acbdUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "ps-6m.8a",    0x080000UL, 0xa544f4ccUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "ps-8m.10a",   0x080000UL, 0x8f02f436UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "ps_q.5k",     0x020000UL, 0x49ff4446UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ps-q1.1k",    0x080000UL, 0x31fd8726UL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "ps-q2.2k",    0x080000UL, 0x980a9eefUL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "ps-q3.3k",    0x080000UL, 0x0dd44491UL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "ps-q4.4k",    0x080000UL, 0xbed42f03UL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL }
};
static const zzc_dip_choice_t punisheru_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t punisheru_dips[] = {
    { "Freeze",                        2, 0x08, 2, punisheru_dip0 }
};

/* ===========================================================================================
 * The Punisher (Hispanic 930422) - MAME / FB Alpha set "punisherh".
 *   MAME cps1.cpp   : ROM_START( punisherh ), qsound, INPUT_PORTS_START( punisher ), ROT0
 *   MAME cps1_v.cpp : {"punisherh", CPS_B_21_QS3, mapper_PS63B}
 *   FB Alpha 2012   : driver "punisherh" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_QS3/mapper_PS63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t punisherh_roms[] = {
    { "psh_26.11e",  0x020000UL, 0x6ad2bb83UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "psh_30.11f",  0x020000UL, 0x058d3659UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "psh_27.12e",  0x020000UL, 0x579f4fd3UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "psh_31.12f",  0x020000UL, 0x2c9f70b5UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "psh_24.9e",   0x020000UL, 0xfaa14841UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "psh_28.9f",   0x020000UL, 0x5c5b1f20UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "psh_25.10e",  0x020000UL, 0x724fdfdaUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "psh_29.10f",  0x020000UL, 0x779cf901UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "ps_21.6f",    0x080000UL, 0x8affa5a9UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "ps-1m.3a",    0x080000UL, 0x77b7ccabUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ps-3m.5a",    0x080000UL, 0x0122720bUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ps-2m.4a",    0x080000UL, 0x64fa58d4UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ps-4m.6a",    0x080000UL, 0x60da42c8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ps-5m.7a",    0x080000UL, 0xc54ea839UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "ps-7m.9a",    0x080000UL, 0x04c5acbdUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "ps-6m.8a",    0x080000UL, 0xa544f4ccUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "ps-8m.10a",   0x080000UL, 0x8f02f436UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "ps_q.5k",     0x020000UL, 0x49ff4446UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ps-q1.1k",    0x080000UL, 0x31fd8726UL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "ps-q2.2k",    0x080000UL, 0x980a9eefUL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "ps-q3.3k",    0x080000UL, 0x0dd44491UL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "ps-q4.4k",    0x080000UL, 0xbed42f03UL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL }
};
static const zzc_dip_choice_t punisherh_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t punisherh_dips[] = {
    { "Freeze",                        2, 0x08, 2, punisherh_dip0 }
};

/* ===========================================================================================
 * The Punisher (Japan 930422) - MAME / FB Alpha set "punisherj".
 *   MAME cps1.cpp   : ROM_START( punisherj ), qsound, INPUT_PORTS_START( punisher ), ROT0
 *   MAME cps1_v.cpp : {"punisherj", CPS_B_21_QS3, mapper_PS63B}
 *   FB Alpha 2012   : driver "punisherj" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_QS3/mapper_PS63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t punisherj_roms[] = {
    { "psj_23.8f",   0x080000UL, 0x6b2fda52UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "psj_22.7f",   0x080000UL, 0xe01036bcUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "psj_21.6f",   0x080000UL, 0x8affa5a9UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "ps_01.3a",    0x080000UL, 0x77b7ccabUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "ps_02.4a",    0x080000UL, 0x0122720bUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "ps_03.5a",    0x080000UL, 0x64fa58d4UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "ps_04.6a",    0x080000UL, 0x60da42c8UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "ps_05.7a",    0x080000UL, 0xc54ea839UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "ps_06.8a",    0x080000UL, 0x04c5acbdUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "ps_07.9a",    0x080000UL, 0xa544f4ccUL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "ps_08.10a",   0x080000UL, 0x8f02f436UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "ps_q.5k",     0x020000UL, 0x49ff4446UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "ps-q1.1k",    0x080000UL, 0x31fd8726UL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "ps-q2.2k",    0x080000UL, 0x980a9eefUL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "ps-q3.3k",    0x080000UL, 0x0dd44491UL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "ps-q4.4k",    0x080000UL, 0xbed42f03UL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL }
};
static const zzc_dip_choice_t punisherj_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t punisherj_dips[] = {
    { "Freeze",                        2, 0x08, 2, punisherj_dip0 }
};

/* ===========================================================================================
 * Saturday Night Slam Masters (World 930713) - MAME / FB Alpha set "slammast" (parent).
 *   MAME cps1.cpp   : ROM_START( slammast ), qsound, INPUT_PORTS_START( slammast ), ROT0
 *   MAME cps1_v.cpp : {"slammast", CPS_B_21_QS4, mapper_MB63B}
 *   FB Alpha 2012   : driver "slammast" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_QS4/mapper_MB63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t slammast_roms[] = {
    { "mbe_23e.8f",  0x080000UL, 0x5394057aUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "mbe_24b.9e",  0x020000UL, 0x95d5e729UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "mbe_28b.9f",  0x020000UL, 0xb1c7cbcbUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "mbe_25b.10e", 0x020000UL, 0xa50d3fd4UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "mbe_29b.10f", 0x020000UL, 0x08e32e56UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "mbe_21a.6f",  0x080000UL, 0xd5007b05UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "mbe_20a.5f",  0x080000UL, 0xaeb557b0UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x180000UL },
    { "mb-1m.3a",    0x080000UL, 0x41468e06UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "mb-3m.5a",    0x080000UL, 0xf453aa9eUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "mb-2m.4a",    0x080000UL, 0x2ffbfea8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "mb-4m.6a",    0x080000UL, 0x1eb9841dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "mb-5m.7a",    0x080000UL, 0x506b9dc9UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "mb-7m.9a",    0x080000UL, 0xaff8c2fbUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "mb-6m.8a",    0x080000UL, 0xb76c70e9UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "mb-8m.10a",   0x080000UL, 0xe60c9556UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "mb-10m.3c",   0x080000UL, 0x97976ff5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "mb-12m.5c",   0x080000UL, 0xb350a840UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "mb-11m.4c",   0x080000UL, 0x8fb94743UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "mb-13m.6c",   0x080000UL, 0xda810d5fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "mb_qa.5k",    0x020000UL, 0xe21a03c4UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "mb-q1.1k",    0x080000UL, 0x0630c3ceUL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "mb-q2.2k",    0x080000UL, 0x354f9c21UL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "mb-q3.3k",    0x080000UL, 0x7838487cUL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "mb-q4.4k",    0x080000UL, 0xab66e087UL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL },
    { "mb-q5.1m",    0x080000UL, 0xc789fef2UL, ZZC_RK_QSOUND,        0, 0, 0, 0x200000UL },
    { "mb-q6.2m",    0x080000UL, 0xecb81b61UL, ZZC_RK_QSOUND,        0, 0, 0, 0x280000UL },
    { "mb-q7.3m",    0x080000UL, 0x041e49baUL, ZZC_RK_QSOUND,        0, 0, 0, 0x300000UL },
    { "mb-q8.4m",    0x080000UL, 0x59fe702aUL, ZZC_RK_QSOUND,        0, 0, 0, 0x380000UL }
};
static const zzc_dip_choice_t slammast_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t slammast_dips[] = {
    { "Freeze",                        2, 0x08, 2, slammast_dip0 }
};

/* ===========================================================================================
 * Saturday Night Slam Masters (USA 930713) - MAME / FB Alpha set "slammastu".
 *   MAME cps1.cpp   : ROM_START( slammastu ), qsound, INPUT_PORTS_START( slammast ), ROT0
 *   MAME cps1_v.cpp : {"slammastu", CPS_B_21_QS4, mapper_MB63B}
 *   FB Alpha 2012   : driver "slammastu" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_QS4/mapper_MB63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t slammastu_roms[] = {
    { "mbu_23e.8f",  0x080000UL, 0x224f0062UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "mbu_24b.9e",  0x020000UL, 0x95d5e729UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "mbu_28b.9f",  0x020000UL, 0xb1c7cbcbUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "mbu_25b.10e", 0x020000UL, 0xa50d3fd4UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "mbu_29b.10f", 0x020000UL, 0x08e32e56UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "mbu_21a.6f",  0x080000UL, 0xd5007b05UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "mbu_20a.5f",  0x080000UL, 0xfc848af5UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x180000UL },
    { "mb-1m.3a",    0x080000UL, 0x41468e06UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "mb-3m.5a",    0x080000UL, 0xf453aa9eUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "mb-2m.4a",    0x080000UL, 0x2ffbfea8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "mb-4m.6a",    0x080000UL, 0x1eb9841dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "mb-5m.7a",    0x080000UL, 0x506b9dc9UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "mb-7m.9a",    0x080000UL, 0xaff8c2fbUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "mb-6m.8a",    0x080000UL, 0xb76c70e9UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "mb-8m.10a",   0x080000UL, 0xe60c9556UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "mb-10m.3c",   0x080000UL, 0x97976ff5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "mb-12m.5c",   0x080000UL, 0xb350a840UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "mb-11m.4c",   0x080000UL, 0x8fb94743UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "mb-13m.6c",   0x080000UL, 0xda810d5fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "mb_qa.5k",    0x020000UL, 0xe21a03c4UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "mb-q1.1k",    0x080000UL, 0x0630c3ceUL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "mb-q2.2k",    0x080000UL, 0x354f9c21UL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "mb-q3.3k",    0x080000UL, 0x7838487cUL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "mb-q4.4k",    0x080000UL, 0xab66e087UL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL },
    { "mb-q5.1m",    0x080000UL, 0xc789fef2UL, ZZC_RK_QSOUND,        0, 0, 0, 0x200000UL },
    { "mb-q6.2m",    0x080000UL, 0xecb81b61UL, ZZC_RK_QSOUND,        0, 0, 0, 0x280000UL },
    { "mb-q7.3m",    0x080000UL, 0x041e49baUL, ZZC_RK_QSOUND,        0, 0, 0, 0x300000UL },
    { "mb-q8.4m",    0x080000UL, 0x59fe702aUL, ZZC_RK_QSOUND,        0, 0, 0, 0x380000UL }
};
static const zzc_dip_choice_t slammastu_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t slammastu_dips[] = {
    { "Freeze",                        2, 0x08, 2, slammastu_dip0 }
};

/* ===========================================================================================
 * Muscle Bomber: The Body Explosion (Japan 930713) - MAME / FB Alpha set "mbomberj".
 *   MAME cps1.cpp   : ROM_START( mbomberj ), qsound, INPUT_PORTS_START( slammast ), ROT0
 *   MAME cps1_v.cpp : {"mbomberj", CPS_B_21_QS4, mapper_MB63B}
 *   FB Alpha 2012   : driver "mbomberj" is another revision (other ROMs): driver "mbomberj", init TwelveMhzInit, ConfigTable CPS_B_21_QS4/mapper_MB63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t mbomberj_roms[] = {
    { "mbj_23e.8f",  0x080000UL, 0x0d06036aUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "mbj_22b.7f",  0x080000UL, 0xacd38478UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "mbj_21a.6f",  0x080000UL, 0xd5007b05UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "mbj_20a.5f",  0x080000UL, 0xaeb557b0UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x180000UL },
    { "mb_01.3a",    0x080000UL, 0xa53b1c81UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "mb_02.4a",    0x080000UL, 0x23fe10f6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "mb_03.5a",    0x080000UL, 0xcb866c2fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "mb_04.6a",    0x080000UL, 0xc9143e75UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "mb_05.7a",    0x080000UL, 0x506b9dc9UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "mb_06.8a",    0x080000UL, 0xaff8c2fbUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "mb_07.9a",    0x080000UL, 0xb76c70e9UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "mb_08.10a",   0x080000UL, 0xe60c9556UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "mb_10.3c",    0x080000UL, 0x97976ff5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "mb_11.4c",    0x080000UL, 0xb350a840UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "mb_12.5c",    0x080000UL, 0x8fb94743UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "mb_13.6c",    0x080000UL, 0xda810d5fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "mb_qa.5k",    0x020000UL, 0xe21a03c4UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "mb-q1.1k",    0x080000UL, 0x0630c3ceUL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "mb-q2.2k",    0x080000UL, 0x354f9c21UL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "mb-q3.3k",    0x080000UL, 0x7838487cUL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "mb-q4.4k",    0x080000UL, 0xab66e087UL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL },
    { "mb-q5.1m",    0x080000UL, 0xc789fef2UL, ZZC_RK_QSOUND,        0, 0, 0, 0x200000UL },
    { "mb-q6.2m",    0x080000UL, 0xecb81b61UL, ZZC_RK_QSOUND,        0, 0, 0, 0x280000UL },
    { "mb-q7.3m",    0x080000UL, 0x041e49baUL, ZZC_RK_QSOUND,        0, 0, 0, 0x300000UL },
    { "mb-q8.4m",    0x080000UL, 0x59fe702aUL, ZZC_RK_QSOUND,        0, 0, 0, 0x380000UL }
};
static const zzc_dip_choice_t mbomberj_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t mbomberj_dips[] = {
    { "Freeze",                        2, 0x08, 2, mbomberj_dip0 }
};

/* ===========================================================================================
 * Muscle Bomber Duo: Ultimate Team Battle (World 931206) - MAME / FB Alpha set "mbombrd" (parent).
 *   MAME cps1.cpp   : ROM_START( mbombrd ), qsound, INPUT_PORTS_START( slammast ), ROT0
 *   MAME cps1_v.cpp : {"mbombrd", CPS_B_21_QS5, mapper_MB63B}
 *   FB Alpha 2012   : driver "mbombrd" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_QS5/mapper_MB63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t mbombrd_roms[] = {
    { "mbde_26.11e", 0x020000UL, 0x72b7451cUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "mbde_30.11f", 0x020000UL, 0xa036dc16UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "mbde_27.12e", 0x020000UL, 0x4086f534UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "mbde_31.12f", 0x020000UL, 0x085f47f0UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "mbde_24.9e",  0x020000UL, 0xc20895a5UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "mbde_28.9f",  0x020000UL, 0x2618d5e1UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "mbde_25.10e", 0x020000UL, 0x9bdb6b11UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "mbde_29.10f", 0x020000UL, 0x3f52d5e5UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "mbde_21.6f",  0x080000UL, 0x690c026aUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "mbde_20.5f",  0x080000UL, 0xb8b2139bUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x180000UL },
    { "mb-1m.3a",    0x080000UL, 0x41468e06UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "mb-3m.5a",    0x080000UL, 0xf453aa9eUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "mb-2m.4a",    0x080000UL, 0x2ffbfea8UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "mb-4m.6a",    0x080000UL, 0x1eb9841dUL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "mb-5m.7a",    0x080000UL, 0x506b9dc9UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "mb-7m.9a",    0x080000UL, 0xaff8c2fbUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "mb-6m.8a",    0x080000UL, 0xb76c70e9UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "mb-8m.10a",   0x080000UL, 0xe60c9556UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "mb-10m.3c",   0x080000UL, 0x97976ff5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "mb-12m.5c",   0x080000UL, 0xb350a840UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "mb-11m.4c",   0x080000UL, 0x8fb94743UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "mb-13m.6c",   0x080000UL, 0xda810d5fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "mb_q.5k",     0x020000UL, 0xd6fa76d1UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "mb-q1.1k",    0x080000UL, 0x0630c3ceUL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "mb-q2.2k",    0x080000UL, 0x354f9c21UL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "mb-q3.3k",    0x080000UL, 0x7838487cUL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "mb-q4.4k",    0x080000UL, 0xab66e087UL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL },
    { "mb-q5.1m",    0x080000UL, 0xc789fef2UL, ZZC_RK_QSOUND,        0, 0, 0, 0x200000UL },
    { "mb-q6.2m",    0x080000UL, 0xecb81b61UL, ZZC_RK_QSOUND,        0, 0, 0, 0x280000UL },
    { "mb-q7.3m",    0x080000UL, 0x041e49baUL, ZZC_RK_QSOUND,        0, 0, 0, 0x300000UL },
    { "mb-q8.4m",    0x080000UL, 0x59fe702aUL, ZZC_RK_QSOUND,        0, 0, 0, 0x380000UL }
};
static const zzc_dip_choice_t mbombrd_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t mbombrd_dips[] = {
    { "Freeze",                        2, 0x08, 2, mbombrd_dip0 }
};

/* ===========================================================================================
 * Muscle Bomber Duo: Heat Up Warriors (Japan 931206) - MAME / FB Alpha set "mbombrdj".
 *   MAME cps1.cpp   : ROM_START( mbombrdj ), qsound, INPUT_PORTS_START( slammast ), ROT0
 *   MAME cps1_v.cpp : {"mbombrdj", CPS_B_21_QS5, mapper_MB63B}
 *   FB Alpha 2012   : driver "mbombrdj" (same ROM set by CRC32), init TwelveMhzInit, ConfigTable CPS_B_21_QS5/mapper_MB63B
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t mbombrdj_roms[] = {
    { "mbdj_26.11e", 0x020000UL, 0x72b7451cUL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x000000UL },
    { "mbdj_30.11f", 0x020000UL, 0xbeff31cfUL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x000000UL },
    { "mbdj_27.12e", 0x020000UL, 0x4086f534UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x040000UL },
    { "mbdj_31.12f", 0x020000UL, 0x085f47f0UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x040000UL },
    { "mbdj_24.9e",  0x020000UL, 0xc20895a5UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x080000UL },
    { "mbdj_28.9f",  0x020000UL, 0x2618d5e1UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x080000UL },
    { "mbdj_25.10e", 0x020000UL, 0x9bdb6b11UL, ZZC_RK_PRG_EVEN,      0, 0, 0, 0x0C0000UL },
    { "mbdj_29.10f", 0x020000UL, 0x3f52d5e5UL, ZZC_RK_PRG_ODD,       0, 0, 0, 0x0C0000UL },
    { "mbdj_21.6f",  0x080000UL, 0x690c026aUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x100000UL },
    { "mbdj_20.5f",  0x080000UL, 0xb8b2139bUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x180000UL },
    { "mb_01.3a",    0x080000UL, 0xa53b1c81UL, ZZC_RK_GFX_W,         0, 0, 0, 0x000000UL },
    { "mb_02.4a",    0x080000UL, 0x23fe10f6UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000000UL },
    { "mb_03.5a",    0x080000UL, 0xcb866c2fUL, ZZC_RK_GFX_W,         0, 0, 0, 0x000004UL },
    { "mb_04.6a",    0x080000UL, 0xc9143e75UL, ZZC_RK_GFX_W,         2, 0, 0, 0x000004UL },
    { "mb_05.7a",    0x080000UL, 0x506b9dc9UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200000UL },
    { "mb_06.8a",    0x080000UL, 0xaff8c2fbUL, ZZC_RK_GFX_W,         2, 0, 0, 0x200000UL },
    { "mb_07.9a",    0x080000UL, 0xb76c70e9UL, ZZC_RK_GFX_W,         0, 0, 0, 0x200004UL },
    { "mb_08.10a",   0x080000UL, 0xe60c9556UL, ZZC_RK_GFX_W,         2, 0, 0, 0x200004UL },
    { "mb_10.3c",    0x080000UL, 0x97976ff5UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400000UL },
    { "mb_11.4c",    0x080000UL, 0xb350a840UL, ZZC_RK_GFX_W,         2, 0, 0, 0x400000UL },
    { "mb_12.5c",    0x080000UL, 0x8fb94743UL, ZZC_RK_GFX_W,         0, 0, 0, 0x400004UL },
    { "mb_13.6c",    0x080000UL, 0xda810d5fUL, ZZC_RK_GFX_W,         2, 0, 0, 0x400004UL },
    { "mb_qa.5k",    0x020000UL, 0xe21a03c4UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "mb-q1.1k",    0x080000UL, 0x0630c3ceUL, ZZC_RK_QSOUND,        0, 0, 0, 0x000000UL },
    { "mb-q2.2k",    0x080000UL, 0x354f9c21UL, ZZC_RK_QSOUND,        0, 0, 0, 0x080000UL },
    { "mb-q3.3k",    0x080000UL, 0x7838487cUL, ZZC_RK_QSOUND,        0, 0, 0, 0x100000UL },
    { "mb-q4.4k",    0x080000UL, 0xab66e087UL, ZZC_RK_QSOUND,        0, 0, 0, 0x180000UL },
    { "mb-q5.1m",    0x080000UL, 0xc789fef2UL, ZZC_RK_QSOUND,        0, 0, 0, 0x200000UL },
    { "mb-q6.2m",    0x080000UL, 0xecb81b61UL, ZZC_RK_QSOUND,        0, 0, 0, 0x280000UL },
    { "mb-q7.3m",    0x080000UL, 0x041e49baUL, ZZC_RK_QSOUND,        0, 0, 0, 0x300000UL },
    { "mb-q8.4m",    0x080000UL, 0x59fe702aUL, ZZC_RK_QSOUND,        0, 0, 0, 0x380000UL }
};
static const zzc_dip_choice_t mbombrdj_dip0[] = { { 0x08, "Off" }, { 0x00, "On" } };
static const zzc_dip_t mbombrdj_dips[] = {
    { "Freeze",                        2, 0x08, 2, mbombrdj_dip0 }
};

/* ===================== A6: Pang! 3 (EEPROM, encrypted program) ===================== */
/* ===========================================================================================
 * Pang! 3 (Europe 950601) - MAME / FB Alpha set "pang3" (parent).
 *   MAME cps1.cpp   : ROM_START( pang3 ), pang3, INPUT_PORTS_START( pang3 ), ROT0
 *   MAME cps1_v.cpp : {"pang3", CPS_B_21_DEF, mapper_TK263B}
 *   FB Alpha 2012   : driver "pang3" (same ROM set by CRC32), init Pang3Init, ConfigTable CPS_B_21_DEF/mapper_pang3
 *   Mapper: mapper_CP1B1F (MAME) = mapper_TK263B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t pang3_roms[] = {
    { "pa3e_17a.11l", 0x080000UL, 0xa213fa80UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "pa3e_16a.10l", 0x080000UL, 0x7169ea67UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "pa3-01m.2c",  0x200000UL, 0x068a152cUL, ZZC_RK_GFX_W_SPLIT,   0, 0, 0, 0x000000UL },
    { "pa3-07m.2f",  0x200000UL, 0x3a4a619dUL, ZZC_RK_GFX_W_SPLIT,   2, 0, 0, 0x000000UL },
    { "pa3_11.11f",  0x020000UL, 0xcb1423a2UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "pa3_05.10d",  0x020000UL, 0x73a10d5dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "pa3_06.11d",  0x020000UL, 0xaffa4f82UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};

/* ===========================================================================================
 * Pang! 3 (Europe 950511) - MAME / FB Alpha set "pang3r1".
 *   MAME cps1.cpp   : ROM_START( pang3r1 ), pang3, INPUT_PORTS_START( pang3 ), ROT0
 *   MAME cps1_v.cpp : {"pang3r1", CPS_B_21_DEF, mapper_TK263B}
 *   FB Alpha 2012   : driver "pang3r1" (same ROM set by CRC32), init Pang3Init, ConfigTable CPS_B_21_DEF/mapper_pang3
 *   Mapper: mapper_CP1B1F (MAME) = mapper_TK263B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t pang3r1_roms[] = {
    { "pa3e_17.11l", 0x080000UL, 0xd7041d32UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "pa3e_16.10l", 0x080000UL, 0x1be9a483UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "pa3-01m.2c",  0x200000UL, 0x068a152cUL, ZZC_RK_GFX_W_SPLIT,   0, 0, 0, 0x000000UL },
    { "pa3-07m.2f",  0x200000UL, 0x3a4a619dUL, ZZC_RK_GFX_W_SPLIT,   2, 0, 0, 0x000000UL },
    { "pa3_11.11f",  0x020000UL, 0xcb1423a2UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "pa3_05.10d",  0x020000UL, 0x73a10d5dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "pa3_06.11d",  0x020000UL, 0xaffa4f82UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};

/* ===========================================================================================
 * Pang! 3: Kaitou Tachi no Karei na Gogo (Japan 950511) - MAME / FB Alpha set "pang3j".
 *   MAME cps1.cpp   : ROM_START( pang3j ), pang3, INPUT_PORTS_START( pang3 ), ROT0
 *   MAME cps1_v.cpp : {"pang3j", CPS_B_21_DEF, mapper_TK263B}
 *   FB Alpha 2012   : driver "pang3j" (same ROM set by CRC32), init Pang3Init, ConfigTable CPS_B_21_DEF/mapper_pang3
 *   Mapper: mapper_CP1B1F (MAME) = mapper_TK263B, same tile addresses.
 *   Catalog data generated with tools/cps1_catalog_gen.py.
 * =========================================================================================== */
static const zzc_rom_t pang3j_roms[] = {
    { "pa3j_17.11l", 0x080000UL, 0x21f6e51fUL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x000000UL },
    { "pa3j_16.10l", 0x080000UL, 0xca1d7897UL, ZZC_RK_PRG_WORDS,     0, 0, 0, 0x080000UL },
    { "pa3-01m.2c",  0x200000UL, 0x068a152cUL, ZZC_RK_GFX_W_SPLIT,   0, 0, 0, 0x000000UL },
    { "pa3-07m.2f",  0x200000UL, 0x3a4a619dUL, ZZC_RK_GFX_W_SPLIT,   2, 0, 0, 0x000000UL },
    { "pa3_11.11f",  0x020000UL, 0xcb1423a2UL, ZZC_RK_Z80,           0, 0, 0, 0x000000UL },
    { "pa3_05.10d",  0x020000UL, 0x73a10d5dUL, ZZC_RK_OKI,           0, 0, 0, 0x000000UL },
    { "pa3_06.11d",  0x020000UL, 0xaffa4f82UL, ZZC_RK_OKI,           0, 0, 0, 0x020000UL }
};

const zzc_game_t zzc_catalog[] = {
    {
        0x00000101UL, "strider", 0, "Strider", "1989", "Capcom", "USA",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_01, CAT_mapper_ST24M1, ZZC_Q_STARS,
        /* clocks: cps1_10MHz, all "verified on pcb" in MAME. 167 680 = 10 MHz x 134 144 / 8 MHz */
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        /* 8 MHz pixel clock, 512 x 262 total = 59.637 Hz, 384 x 224 visible, horizontal */
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        /* 2 players, 2 buttons used (attack, jump), 3 wired (cps1_3b) */
        2, 2, 3, { "Attack", "Jump", "Button 3", 0, 0, 0 },
        /* decoded regions: program 1 MiB, tiles 4 MiB (+ stars), Z80 64 KiB, samples 256 KiB */
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        /* DIPs: A = 1C/1C both slots, upright 1P; B = difficulty 2 (the manual's choice),
           bonus 30K & 60K only, life-loss default; C = 3 lives, demo sounds on, continue */
        { 0xFF, 0x8D, 0xFF }, 3,
        (zzc_cat_u8)(sizeof(strider_dips) / sizeof(strider_dips[0])), strider_dips,
        (zzc_cat_u8)(sizeof(strider_roms) / sizeof(strider_roms[0])), strider_roms
    },
    {
        0x00000102UL, "ghouls", 0, "Ghouls'n Ghosts", "1988", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_01, CAT_mapper_DM620, ZZC_Q_4WAY,
        /* cps1_10MHz: same crystals as Strider */
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        /* 2 players, 2 buttons (fire, jump), 2 wired (cps1_2b_4way) */
        2, 2, 2, { "Fire", "Jump", 0, 0, 0, 0 },
        /* program 1 MiB, tiles 3 MiB, Z80 64 KiB, MSM6295 256 KiB of 0xFF (no sample ROM) */
        0x00100000UL, 0x00300000UL, 0x00010000UL, 0x00040000UL, 0UL,
        /* DIPs (MAME defaults): A = 1C/1C, upright 1P; B = difficulty 2 (manual), bonus
           30K 60K every 70K, unused switches off; C = 3 lives, demo sounds, continue, game */
        { 0xFF, 0xFD, 0xFF }, 3,
        (zzc_cat_u8)(sizeof(ghouls_dips) / sizeof(ghouls_dips[0])), ghouls_dips,
        (zzc_cat_u8)(sizeof(ghouls_roms) / sizeof(ghouls_roms[0])), ghouls_roms
    },
    {
        0x00000103UL, "ffight", 0, "Final Fight", "1989", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_04, CAT_mapper_S224B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack", "Jump", "Special", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(ffight_dips) / sizeof(ffight_dips[0])), ffight_dips,
        (zzc_cat_u8)(sizeof(ffight_roms) / sizeof(ffight_roms[0])), ffight_roms
    },
    {
        0x00000104UL, "willow", 0, "Willow", "1989", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_03, CAT_mapper_WL24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Attack", "Jump", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFF, 0xFA }, 3,
        (zzc_cat_u8)(sizeof(willow_dips) / sizeof(willow_dips[0])), willow_dips,
        (zzc_cat_u8)(sizeof(willow_roms) / sizeof(willow_roms[0])), willow_roms
    },
    {
        0x00000105UL, "unsquad", 0, "U.N. Squadron", "1989", "Capcom", "USA",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_11, CAT_mapper_AR24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Shot", "Special", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(unsquad_dips) / sizeof(unsquad_dips[0])), unsquad_dips,
        (zzc_cat_u8)(sizeof(unsquad_roms) / sizeof(unsquad_roms[0])), unsquad_roms
    },
    {
        0x00000106UL, "msword", 0, "Magic Sword: Heroic Fantasy", "1990", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_13, CAT_mapper_MS24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Attack", "Jump", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xBC, 0x9F }, 4,
        (zzc_cat_u8)(sizeof(msword_dips) / sizeof(msword_dips[0])), msword_dips,
        (zzc_cat_u8)(sizeof(msword_roms) / sizeof(msword_roms[0])), msword_roms
    },
    {
        0x00000107UL, "nemo", 0, "Nemo", "1990", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_15, CAT_mapper_NM24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Attack", "Jump", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(nemo_dips) / sizeof(nemo_dips[0])), nemo_dips,
        (zzc_cat_u8)(sizeof(nemo_roms) / sizeof(nemo_roms[0])), nemo_roms
    },
    {
        0x00000108UL, "cawing", 0, "Carrier Air Wing", "1990", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_16, CAT_mapper_CA24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Shot", "Special", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(cawing_dips) / sizeof(cawing_dips[0])), cawing_dips,
        (zzc_cat_u8)(sizeof(cawing_roms) / sizeof(cawing_roms[0])), cawing_roms
    },
    {
        0x00000109UL, "mtwins", 0, "Mega Twins", "1990", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_14, CAT_mapper_CK24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack", "Jump", "Special", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xDC, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(mtwins_dips) / sizeof(mtwins_dips[0])), mtwins_dips,
        (zzc_cat_u8)(sizeof(mtwins_roms) / sizeof(mtwins_roms[0])), mtwins_roms
    },
    {
        0x0000010AUL, "dynwar", 0, "Dynasty Wars", "1989", "Capcom", "USA",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_02, CAT_mapper_TK22B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack Left", "Attack Right", "Special", 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFF, 0xFF }, 3,
        (zzc_cat_u8)(sizeof(dynwar_dips) / sizeof(dynwar_dips[0])), dynwar_dips,
        (zzc_cat_u8)(sizeof(dynwar_roms) / sizeof(dynwar_roms[0])), dynwar_roms
    },
    {
        0x0000010BUL, "3wonders", 0, "Three Wonders", "1991", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_21_BT1, CAT_mapper_RT24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Button 1", "Button 2", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0x9A, 0x99 }, 5,
        (zzc_cat_u8)(sizeof(threewonders_dips) / sizeof(threewonders_dips[0])), threewonders_dips,
        (zzc_cat_u8)(sizeof(threewonders_roms) / sizeof(threewonders_roms[0])), threewonders_roms
    },
    /* ---- A2b: vertical games ---- */
    {
        0x0000010CUL, "1941", 0, "1941: Counter Attack", "1990", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_05, CAT_mapper_YI24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_270,
        2, 2, 2, { "Shot", "Special", 0, 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(c1941_dips) / sizeof(c1941_dips[0])), c1941_dips,
        (zzc_cat_u8)(sizeof(c1941_roms) / sizeof(c1941_roms[0])), c1941_roms
    },
    {
        0x0000010DUL, "mercs", 0, "Mercs", "1990", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_3P, 0,
        CAT_CPS_B_12, CAT_mapper_O224B, ZZC_Q_NO_BGHI,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_270,
        3, 2, 2, { "Shot", "Special", 0, 0, 0, 0 },
        0x00100000UL, 0x00300000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(mercs_dips) / sizeof(mercs_dips[0])), mercs_dips,
        (zzc_cat_u8)(sizeof(mercs_roms) / sizeof(mercs_roms[0])), mercs_roms
    },
    /* ---- A2a.1: revisions (parent set in the third field) ---- */
{
        0x00010102UL, "ghoulsu", "ghouls", "Ghouls'n Ghosts", "1988", "Capcom", "USA",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_01, CAT_mapper_DM620, ZZC_Q_4WAY,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 2, { "Fire", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00300000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xCD, 0xFF }, 5,
        (zzc_cat_u8)(sizeof(ghoulsu_dips) / sizeof(ghoulsu_dips[0])), ghoulsu_dips,
        (zzc_cat_u8)(sizeof(ghoulsu_roms) / sizeof(ghoulsu_roms[0])), ghoulsu_roms
    },
    {
        0x00020102UL, "daimakai", "ghouls", "Daimakaimura", "1988", "Capcom", "Japan",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_01, CAT_mapper_DM22A, ZZC_Q_4WAY,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 2, { "Fire", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00300000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFD, 0xFF }, 3,
        (zzc_cat_u8)(sizeof(daimakai_dips) / sizeof(daimakai_dips[0])), daimakai_dips,
        (zzc_cat_u8)(sizeof(daimakai_roms) / sizeof(daimakai_roms[0])), daimakai_roms
    },
    {
        0x00010101UL, "striderua", "strider", "Strider", "1989", "Capcom", "USA, B-Board 89624B-3",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_01, CAT_mapper_ST24M1, ZZC_Q_STARS,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Attack", "Jump", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0x8D, 0xFF }, 3,
        (zzc_cat_u8)(sizeof(striderua_dips) / sizeof(striderua_dips[0])), striderua_dips,
        (zzc_cat_u8)(sizeof(striderua_roms) / sizeof(striderua_roms[0])), striderua_roms
    },
    {
        0x00020101UL, "striderj", "strider", "Strider Hiryu", "1989", "Capcom", "Japan",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_01, CAT_mapper_ST22B, ZZC_Q_STARS,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Attack", "Jump", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0x8D, 0xFF }, 3,
        (zzc_cat_u8)(sizeof(striderj_dips) / sizeof(striderj_dips[0])), striderj_dips,
        (zzc_cat_u8)(sizeof(striderj_roms) / sizeof(striderj_roms[0])), striderj_roms
    },
    {
        0x0001010AUL, "dynwara", "dynwar", "Dynasty Wars", "1989", "Capcom", "USA, B-Board 88622B-3",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_02, CAT_mapper_TK22B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack Left", "Attack Right", "Special", 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFF, 0xFF }, 3,
        (zzc_cat_u8)(sizeof(dynwara_dips) / sizeof(dynwara_dips[0])), dynwara_dips,
        (zzc_cat_u8)(sizeof(dynwara_roms) / sizeof(dynwara_roms[0])), dynwara_roms
    },
    {
        0x0002010AUL, "dynwarj", "dynwar", "Tenchi wo Kurau", "1989", "Capcom", "Japan",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_02, CAT_mapper_TK22B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack Left", "Attack Right", "Special", 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFF, 0xFF }, 3,
        (zzc_cat_u8)(sizeof(dynwarj_dips) / sizeof(dynwarj_dips[0])), dynwarj_dips,
        (zzc_cat_u8)(sizeof(dynwarj_roms) / sizeof(dynwarj_roms[0])), dynwarj_roms
    },
    {
        0x00010104UL, "willowu", "willow", "Willow", "1989", "Capcom", "USA",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_03, CAT_mapper_WL24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Attack", "Jump", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFF, 0xFA }, 3,
        (zzc_cat_u8)(sizeof(willowu_dips) / sizeof(willowu_dips[0])), willowu_dips,
        (zzc_cat_u8)(sizeof(willowu_roms) / sizeof(willowu_roms[0])), willowu_roms
    },
    {
        0x00020104UL, "willowuo", "willow", "Willow", "1989", "Capcom", "USA Old Ver.",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_03, CAT_mapper_WL24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Attack", "Jump", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFF, 0xFA }, 3,
        (zzc_cat_u8)(sizeof(willowuo_dips) / sizeof(willowuo_dips[0])), willowuo_dips,
        (zzc_cat_u8)(sizeof(willowuo_roms) / sizeof(willowuo_roms[0])), willowuo_roms
    },
    {
        0x00030104UL, "willowj", "willow", "Willow", "1989", "Capcom", "Japan",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_03, CAT_mapper_WL24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Attack", "Jump", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFF, 0xFA }, 3,
        (zzc_cat_u8)(sizeof(willowj_dips) / sizeof(willowj_dips[0])), willowj_dips,
        (zzc_cat_u8)(sizeof(willowj_roms) / sizeof(willowj_roms[0])), willowj_roms
    },
    {
        0x00010105UL, "area88", "unsquad", "Area 88", "1989", "Capcom", "Japan",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_11, CAT_mapper_AR22B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Shot", "Special", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(area88_dips) / sizeof(area88_dips[0])), area88_dips,
        (zzc_cat_u8)(sizeof(area88_roms) / sizeof(area88_roms[0])), area88_roms
    },
    {
        0x00010103UL, "ffighta", "ffight", "Final Fight", "1989", "Capcom", "World, set 2",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_04, CAT_mapper_S224B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack", "Jump", "Special", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(ffighta_dips) / sizeof(ffighta_dips[0])), ffighta_dips,
        (zzc_cat_u8)(sizeof(ffighta_roms) / sizeof(ffighta_roms[0])), ffighta_roms
    },
    {
        0x00020103UL, "ffightu", "ffight", "Final Fight", "1989", "Capcom", "USA, set 1",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_04, CAT_mapper_S224B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack", "Jump", "Special", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(ffightu_dips) / sizeof(ffightu_dips[0])), ffightu_dips,
        (zzc_cat_u8)(sizeof(ffightu_roms) / sizeof(ffightu_roms[0])), ffightu_roms
    },
    {
        0x00030103UL, "ffightu1", "ffight", "Final Fight", "1989", "Capcom", "USA, set 2",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_04, CAT_mapper_S224B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack", "Jump", "Special", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(ffightu1_dips) / sizeof(ffightu1_dips[0])), ffightu1_dips,
        (zzc_cat_u8)(sizeof(ffightu1_roms) / sizeof(ffightu1_roms[0])), ffightu1_roms
    },
    {
        0x00040103UL, "ffightua", "ffight", "Final Fight", "1989", "Capcom", "USA 900112",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_01, CAT_mapper_S224B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack", "Jump", "Special", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(ffightua_dips) / sizeof(ffightua_dips[0])), ffightua_dips,
        (zzc_cat_u8)(sizeof(ffightua_roms) / sizeof(ffightua_roms[0])), ffightua_roms
    },
    {
        0x00050103UL, "ffightub", "ffight", "Final Fight", "1989", "Capcom", "USA 900424",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_03, CAT_mapper_S224B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack", "Jump", "Special", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(ffightub_dips) / sizeof(ffightub_dips[0])), ffightub_dips,
        (zzc_cat_u8)(sizeof(ffightub_roms) / sizeof(ffightub_roms[0])), ffightub_roms
    },
    {
        0x00060103UL, "ffightuc", "ffight", "Final Fight", "1989", "Capcom", "USA 900613",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_05, CAT_mapper_S224B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack", "Jump", "Special", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(ffightuc_dips) / sizeof(ffightuc_dips[0])), ffightuc_dips,
        (zzc_cat_u8)(sizeof(ffightuc_roms) / sizeof(ffightuc_roms[0])), ffightuc_roms
    },
    {
        0x00070103UL, "ffightj", "ffight", "Final Fight", "1989", "Capcom", "Japan",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_04, CAT_mapper_S224B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack", "Jump", "Special", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(ffightj_dips) / sizeof(ffightj_dips[0])), ffightj_dips,
        (zzc_cat_u8)(sizeof(ffightj_roms) / sizeof(ffightj_roms[0])), ffightj_roms
    },
    {
        0x00080103UL, "ffightj1", "ffight", "Final Fight", "1989", "Capcom", "Japan 900112",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_01, CAT_mapper_S224B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack", "Jump", "Special", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(ffightj1_dips) / sizeof(ffightj1_dips[0])), ffightj1_dips,
        (zzc_cat_u8)(sizeof(ffightj1_roms) / sizeof(ffightj1_roms[0])), ffightj1_roms
    },
    {
        0x00090103UL, "ffightj2", "ffight", "Final Fight", "1989", "Capcom", "Japan 900305",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_02, CAT_mapper_S224B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack", "Jump", "Special", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(ffightj2_dips) / sizeof(ffightj2_dips[0])), ffightj2_dips,
        (zzc_cat_u8)(sizeof(ffightj2_roms) / sizeof(ffightj2_roms[0])), ffightj2_roms
    },
    {
        0x000A0103UL, "ffightj3", "ffight", "Final Fight", "1989", "Capcom", "Japan 900405",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_03, CAT_mapper_S224B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack", "Jump", "Special", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(ffightj3_dips) / sizeof(ffightj3_dips[0])), ffightj3_dips,
        (zzc_cat_u8)(sizeof(ffightj3_roms) / sizeof(ffightj3_roms[0])), ffightj3_roms
    },
    {
        0x000B0103UL, "ffightj4", "ffight", "Final Fight", "1989", "Capcom", "Japan 900613",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_05, CAT_mapper_S224B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack", "Jump", "Special", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(ffightj4_dips) / sizeof(ffightj4_dips[0])), ffightj4_dips,
        (zzc_cat_u8)(sizeof(ffightj4_roms) / sizeof(ffightj4_roms[0])), ffightj4_roms
    },
    {
        0x00010109UL, "chikij", "mtwins", "Chiki Chiki Boys", "1990", "Capcom", "Japan 900619",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_14, CAT_mapper_CK24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Attack", "Jump", "Special", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xDC, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(chikij_dips) / sizeof(chikij_dips[0])), chikij_dips,
        (zzc_cat_u8)(sizeof(chikij_roms) / sizeof(chikij_roms[0])), chikij_roms
    },
    {
        0x00010106UL, "mswordr1", "msword", "Magic Sword: Heroic Fantasy", "1990", "Capcom", "World 900623",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_13, CAT_mapper_MS24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Attack", "Jump", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xBC, 0x9F }, 4,
        (zzc_cat_u8)(sizeof(mswordr1_dips) / sizeof(mswordr1_dips[0])), mswordr1_dips,
        (zzc_cat_u8)(sizeof(mswordr1_roms) / sizeof(mswordr1_roms[0])), mswordr1_roms
    },
    {
        0x00020106UL, "mswordu", "msword", "Magic Sword: Heroic Fantasy", "1990", "Capcom", "USA 900725",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_13, CAT_mapper_MS24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Attack", "Jump", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xBC, 0x9F }, 4,
        (zzc_cat_u8)(sizeof(mswordu_dips) / sizeof(mswordu_dips[0])), mswordu_dips,
        (zzc_cat_u8)(sizeof(mswordu_roms) / sizeof(mswordu_roms[0])), mswordu_roms
    },
    {
        0x00030106UL, "mswordj", "msword", "Magic Sword: Heroic Fantasy", "1990", "Capcom", "Japan 900623",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_13, CAT_mapper_MS24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Attack", "Jump", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xBC, 0x9F }, 4,
        (zzc_cat_u8)(sizeof(mswordj_dips) / sizeof(mswordj_dips[0])), mswordj_dips,
        (zzc_cat_u8)(sizeof(mswordj_roms) / sizeof(mswordj_roms[0])), mswordj_roms
    },
    {
        0x00010108UL, "cawingr1", "cawing", "Carrier Air Wing", "1990", "Capcom", "World 901009",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_16, CAT_mapper_CA24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Shot", "Special", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(cawingr1_dips) / sizeof(cawingr1_dips[0])), cawingr1_dips,
        (zzc_cat_u8)(sizeof(cawingr1_roms) / sizeof(cawingr1_roms[0])), cawingr1_roms
    },
    {
        0x00020108UL, "cawingu", "cawing", "Carrier Air Wing", "1990", "Capcom", "USA 901130",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_05, CAT_mapper_CA22B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Shot", "Special", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(cawingu_dips) / sizeof(cawingu_dips[0])), cawingu_dips,
        (zzc_cat_u8)(sizeof(cawingu_roms) / sizeof(cawingu_roms[0])), cawingu_roms
    },
    {
        0x00030108UL, "cawingur1", "cawing", "Carrier Air Wing", "1990", "Capcom", "USA 901012",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_16, CAT_mapper_CA24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Shot", "Special", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(cawingur1_dips) / sizeof(cawingur1_dips[0])), cawingur1_dips,
        (zzc_cat_u8)(sizeof(cawingur1_roms) / sizeof(cawingur1_roms[0])), cawingur1_roms
    },
    {
        0x00040108UL, "cawingj", "cawing", "U.S. Navy", "1990", "Capcom", "Japan 901012",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_16, CAT_mapper_CA22B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Shot", "Special", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(cawingj_dips) / sizeof(cawingj_dips[0])), cawingj_dips,
        (zzc_cat_u8)(sizeof(cawingj_roms) / sizeof(cawingj_roms[0])), cawingj_roms
    },
    {
        0x00010107UL, "nemor1", "nemo", "Nemo", "1990", "Capcom", "World 901109",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_15, CAT_mapper_NM24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Attack", "Jump", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(nemor1_dips) / sizeof(nemor1_dips[0])), nemor1_dips,
        (zzc_cat_u8)(sizeof(nemor1_roms) / sizeof(nemor1_roms[0])), nemor1_roms
    },
    {
        0x00020107UL, "nemoj", "nemo", "Nemo", "1990", "Capcom", "Japan 901120, 88622B-3 ROM board",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_15, CAT_mapper_NM24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Attack", "Jump", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(nemoj_dips) / sizeof(nemoj_dips[0])), nemoj_dips,
        (zzc_cat_u8)(sizeof(nemoj_roms) / sizeof(nemoj_roms[0])), nemoj_roms
    },
    {
        0x00030107UL, "nemoja", "nemo", "Nemo", "1990", "Capcom", "Japan 901120, 89625B-1 ROM board",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_15, CAT_mapper_NM24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Attack", "Jump", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(nemoja_dips) / sizeof(nemoja_dips[0])), nemoja_dips,
        (zzc_cat_u8)(sizeof(nemoja_roms) / sizeof(nemoja_roms[0])), nemoja_roms
    },
    {
        0x0001010BUL, "3wondersr1", "3wonders", "Three Wonders", "1991", "Capcom", "World 910513",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_21_BT1, CAT_mapper_RT24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Button 1", "Button 2", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0x9A, 0x99 }, 5,
        (zzc_cat_u8)(sizeof(threewondersr1_dips) / sizeof(threewondersr1_dips[0])), threewondersr1_dips,
        (zzc_cat_u8)(sizeof(threewondersr1_roms) / sizeof(threewondersr1_roms[0])), threewondersr1_roms
    },
    {
        0x0002010BUL, "3wondersu", "3wonders", "Three Wonders", "1991", "Capcom", "USA 910520",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_21_BT1, CAT_mapper_RT24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Button 1", "Button 2", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0x9A, 0x99 }, 5,
        (zzc_cat_u8)(sizeof(threewondersu_dips) / sizeof(threewondersu_dips[0])), threewondersu_dips,
        (zzc_cat_u8)(sizeof(threewondersu_roms) / sizeof(threewondersu_roms[0])), threewondersu_roms
    },
    {
        0x0003010BUL, "wonder3", "3wonders", "Wonder 3", "1991", "Capcom", "Japan 910520",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_21_BT1, CAT_mapper_RT22B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Button 1", "Button 2", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0x9A, 0x99 }, 5,
        (zzc_cat_u8)(sizeof(wonder3_dips) / sizeof(wonder3_dips[0])), wonder3_dips,
        (zzc_cat_u8)(sizeof(wonder3_roms) / sizeof(wonder3_roms[0])), wonder3_roms
    },
    /* ---- A2b: revisions ---- */
    {
        0x0001010CUL, "1941r1", "1941", "1941: Counter Attack", "1990", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_05, CAT_mapper_YI24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_270,
        2, 2, 2, { "Shot", "Special", 0, 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(c1941r1_dips) / sizeof(c1941r1_dips[0])), c1941r1_dips,
        (zzc_cat_u8)(sizeof(c1941r1_roms) / sizeof(c1941r1_roms[0])), c1941r1_roms
    },
    {
        0x0002010CUL, "1941u", "1941", "1941: Counter Attack", "1990", "Capcom", "USA 900227",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_05, CAT_mapper_YI24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_270,
        2, 2, 2, { "Shot", "Special", 0, 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(c1941u_dips) / sizeof(c1941u_dips[0])), c1941u_dips,
        (zzc_cat_u8)(sizeof(c1941u_roms) / sizeof(c1941u_roms[0])), c1941u_roms
    },
    {
        0x0003010CUL, "1941j", "1941", "1941: Counter Attack", "1990", "Capcom", "Japan",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_05, CAT_mapper_YI24B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_270,
        2, 2, 2, { "Shot", "Special", 0, 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(c1941j_dips) / sizeof(c1941j_dips[0])), c1941j_dips,
        (zzc_cat_u8)(sizeof(c1941j_roms) / sizeof(c1941j_roms[0])), c1941j_roms
    },
    {
        0x0001010DUL, "mercsu", "mercs", "Mercs", "1990", "Capcom", "USA 900608",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_3P, 0,
        CAT_CPS_B_12, CAT_mapper_O224B, ZZC_Q_NO_BGHI,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_270,
        3, 2, 2, { "Shot", "Special", 0, 0, 0, 0 },
        0x00100000UL, 0x00300000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(mercsu_dips) / sizeof(mercsu_dips[0])), mercsu_dips,
        (zzc_cat_u8)(sizeof(mercsu_roms) / sizeof(mercsu_roms[0])), mercsu_roms
    },
    {
        0x0002010DUL, "mercsur1", "mercs", "Mercs", "1990", "Capcom", "USA 900302",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_3P, 0,
        CAT_CPS_B_12, CAT_mapper_O224B, ZZC_Q_NO_BGHI,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_270,
        3, 2, 2, { "Shot", "Special", 0, 0, 0, 0 },
        0x00100000UL, 0x00300000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(mercsur1_dips) / sizeof(mercsur1_dips[0])), mercsur1_dips,
        (zzc_cat_u8)(sizeof(mercsur1_roms) / sizeof(mercsur1_roms[0])), mercsur1_roms
    },
    {
        0x0003010DUL, "mercsj", "mercs", "Senjou no Ookami II", "1990", "Capcom", "Japan 900302",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_3P, 0,
        CAT_CPS_B_12, CAT_mapper_O224B, ZZC_Q_NO_BGHI,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_270,
        3, 2, 2, { "Shot", "Special", 0, 0, 0, 0 },
        0x00100000UL, 0x00300000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(mercsj_dips) / sizeof(mercsj_dips[0])), mercsj_dips,
        (zzc_cat_u8)(sizeof(mercsj_roms) / sizeof(mercsj_roms[0])), mercsj_roms
    },
    {
        0x0000010EUL, "kod", 0, "The King of Dragons", "1991", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_3P, 0,
        CAT_CPS_B_21_BT2, CAT_mapper_KD29B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 4,
        (zzc_cat_u8)(sizeof(kod_dips) / sizeof(kod_dips[0])), kod_dips,
        (zzc_cat_u8)(sizeof(kod_roms) / sizeof(kod_roms[0])), kod_roms
    },
    {
        0x0001010EUL, "kodr1", "kod", "The King of Dragons", "1991", "Capcom", "World 910711",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_3P, 0,
        CAT_CPS_B_21_BT2, CAT_mapper_KD29B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 4,
        (zzc_cat_u8)(sizeof(kodr1_dips) / sizeof(kodr1_dips[0])), kodr1_dips,
        (zzc_cat_u8)(sizeof(kodr1_roms) / sizeof(kodr1_roms[0])), kodr1_roms
    },
    {
        0x0002010EUL, "kodr2", "kod", "The King of Dragons", "1991", "Capcom", "World 910731",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_3P, 0,
        CAT_CPS_B_21_BT2, CAT_mapper_KD29B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 4,
        (zzc_cat_u8)(sizeof(kodr2_dips) / sizeof(kodr2_dips[0])), kodr2_dips,
        (zzc_cat_u8)(sizeof(kodr2_roms) / sizeof(kodr2_roms[0])), kodr2_roms
    },
    {
        0x0003010EUL, "kodu", "kod", "The King of Dragons", "1991", "Capcom", "USA 910910",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_3P, 0,
        CAT_CPS_B_21_BT2, CAT_mapper_KD29B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 4,
        (zzc_cat_u8)(sizeof(kodu_dips) / sizeof(kodu_dips[0])), kodu_dips,
        (zzc_cat_u8)(sizeof(kodu_roms) / sizeof(kodu_roms[0])), kodu_roms
    },
    {
        0x0004010EUL, "kodj", "kod", "The King of Dragons", "1991", "Capcom", "Japan 910805, B-Board 90629B-3",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_3P, 0,
        CAT_CPS_B_21_BT2, CAT_mapper_KD29B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 4,
        (zzc_cat_u8)(sizeof(kodj_dips) / sizeof(kodj_dips[0])), kodj_dips,
        (zzc_cat_u8)(sizeof(kodj_roms) / sizeof(kodj_roms[0])), kodj_roms
    },
    {
        0x0005010EUL, "kodja", "kod", "The King of Dragons", "1991", "Capcom", "Japan 910805, B-Board 89625B-1",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_3P, 0,
        CAT_CPS_B_21_BT2, CAT_mapper_KD29B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 4,
        (zzc_cat_u8)(sizeof(kodja_dips) / sizeof(kodja_dips[0])), kodja_dips,
        (zzc_cat_u8)(sizeof(kodja_roms) / sizeof(kodja_roms[0])), kodja_roms
    },
    {
        0x0000010FUL, "knights", 0, "Knights of the Round", "1991", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_3P, 0,
        CAT_CPS_B_21_BT4, CAT_mapper_KR63B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(knights_dips) / sizeof(knights_dips[0])), knights_dips,
        (zzc_cat_u8)(sizeof(knights_roms) / sizeof(knights_roms[0])), knights_roms
    },
    {
        0x0001010FUL, "knightsu", "knights", "Knights of the Round", "1991", "Capcom", "USA 911127",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_3P, 0,
        CAT_CPS_B_21_BT4, CAT_mapper_KR63B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(knightsu_dips) / sizeof(knightsu_dips[0])), knightsu_dips,
        (zzc_cat_u8)(sizeof(knightsu_roms) / sizeof(knightsu_roms[0])), knightsu_roms
    },
    {
        0x0002010FUL, "knightsj", "knights", "Knights of the Round", "1991", "Capcom", "Japan 911127, B-Board 91634B-2",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_3P, 0,
        CAT_CPS_B_21_BT4, CAT_mapper_KR63B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(knightsj_dips) / sizeof(knightsj_dips[0])), knightsj_dips,
        (zzc_cat_u8)(sizeof(knightsj_roms) / sizeof(knightsj_roms[0])), knightsj_roms
    },
    {
        0x0003010FUL, "knightsja", "knights", "Knights of the Round", "1991", "Capcom", "Japan 911127, B-Board 89625B-1",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_3P, 0,
        CAT_CPS_B_21_BT4, CAT_mapper_KR63B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(knightsja_dips) / sizeof(knightsja_dips[0])), knightsja_dips,
        (zzc_cat_u8)(sizeof(knightsja_roms) / sizeof(knightsja_roms[0])), knightsja_roms
    },
    {
        0x00000110UL, "captcomm", 0, "Captain Commando", "1991", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_4P, 0,
        CAT_CPS_B_21_BT3, CAT_mapper_CC63B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        4, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00140000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(captcomm_dips) / sizeof(captcomm_dips[0])), captcomm_dips,
        (zzc_cat_u8)(sizeof(captcomm_roms) / sizeof(captcomm_roms[0])), captcomm_roms
    },
    {
        0x00010110UL, "captcommr1", "captcomm", "Captain Commando", "1991", "Capcom", "World 911014",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_4P, 0,
        CAT_CPS_B_21_BT3, CAT_mapper_CC63B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        4, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00140000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(captcommr1_dips) / sizeof(captcommr1_dips[0])), captcommr1_dips,
        (zzc_cat_u8)(sizeof(captcommr1_roms) / sizeof(captcommr1_roms[0])), captcommr1_roms
    },
    {
        0x00020110UL, "captcommu", "captcomm", "Captain Commando", "1991", "Capcom", "USA 910928",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_4P, 0,
        CAT_CPS_B_21_BT3, CAT_mapper_CC63B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        4, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00140000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(captcommu_dips) / sizeof(captcommu_dips[0])), captcommu_dips,
        (zzc_cat_u8)(sizeof(captcommu_roms) / sizeof(captcommu_roms[0])), captcommu_roms
    },
    {
        0x00030110UL, "captcommj", "captcomm", "Captain Commando", "1991", "Capcom", "Japan 911202",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_4P, 0,
        CAT_CPS_B_21_BT3, CAT_mapper_CC63B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        4, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00140000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(captcommj_dips) / sizeof(captcommj_dips[0])), captcommj_dips,
        (zzc_cat_u8)(sizeof(captcommj_roms) / sizeof(captcommj_roms[0])), captcommj_roms
    },
    {
        0x00040110UL, "captcommjr1", "captcomm", "Captain Commando", "1991", "Capcom", "Japan 910928",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_4P, 0,
        CAT_CPS_B_21_BT3, CAT_mapper_CC63B, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        4, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00140000UL, 0x00400000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 2,
        (zzc_cat_u8)(sizeof(captcommjr1_dips) / sizeof(captcommjr1_dips[0])), captcommjr1_dips,
        (zzc_cat_u8)(sizeof(captcommjr1_roms) / sizeof(captcommjr1_roms[0])), captcommjr1_roms
    },
    {
        0x00000111UL, "sf2", 0, "Street Fighter II: The World Warrior", "1991", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_11, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2_dips) / sizeof(sf2_dips[0])), sf2_dips,
        (zzc_cat_u8)(sizeof(sf2_roms) / sizeof(sf2_roms[0])), sf2_roms
    },
    {
        0x00010111UL, "sf2ea", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "World 910204",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_17, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ea_dips) / sizeof(sf2ea_dips[0])), sf2ea_dips,
        (zzc_cat_u8)(sizeof(sf2ea_roms) / sizeof(sf2ea_roms[0])), sf2ea_roms
    },
    {
        0x00020111UL, "sf2eb", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "World 910214",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_17, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2eb_dips) / sizeof(sf2eb_dips[0])), sf2eb_dips,
        (zzc_cat_u8)(sizeof(sf2eb_roms) / sizeof(sf2eb_roms[0])), sf2eb_roms
    },
    {
        0x00030111UL, "sf2ed", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "World 910318",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_05, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ed_dips) / sizeof(sf2ed_dips[0])), sf2ed_dips,
        (zzc_cat_u8)(sizeof(sf2ed_roms) / sizeof(sf2ed_roms[0])), sf2ed_roms
    },
    {
        0x00040111UL, "sf2ee", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "World 910228",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B_1FD, 0,
        CAT_CPS_B_18, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ee_dips) / sizeof(sf2ee_dips[0])), sf2ee_dips,
        (zzc_cat_u8)(sizeof(sf2ee_roms) / sizeof(sf2ee_roms[0])), sf2ee_roms
    },
    {
        0x00050111UL, "sf2ef", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "World 910411",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_15, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ef_dips) / sizeof(sf2ef_dips[0])), sf2ef_dips,
        (zzc_cat_u8)(sizeof(sf2ef_roms) / sizeof(sf2ef_roms[0])), sf2ef_roms
    },
    {
        0x00060111UL, "sf2em", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "World 910129",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_17, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2em_dips) / sizeof(sf2em_dips[0])), sf2em_dips,
        (zzc_cat_u8)(sizeof(sf2em_roms) / sizeof(sf2em_roms[0])), sf2em_roms
    },
    {
        0x00070111UL, "sf2ua", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "USA 910206",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_17, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ua_dips) / sizeof(sf2ua_dips[0])), sf2ua_dips,
        (zzc_cat_u8)(sizeof(sf2ua_roms) / sizeof(sf2ua_roms[0])), sf2ua_roms
    },
    {
        0x00080111UL, "sf2ub", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "USA 910214",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_17, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ub_dips) / sizeof(sf2ub_dips[0])), sf2ub_dips,
        (zzc_cat_u8)(sizeof(sf2ub_roms) / sizeof(sf2ub_roms[0])), sf2ub_roms
    },
    {
        0x00090111UL, "sf2uc", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "USA 910306",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_12, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2uc_dips) / sizeof(sf2uc_dips[0])), sf2uc_dips,
        (zzc_cat_u8)(sizeof(sf2uc_roms) / sizeof(sf2uc_roms[0])), sf2uc_roms
    },
    {
        0x000A0111UL, "sf2ud", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "USA 910318",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_05, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ud_dips) / sizeof(sf2ud_dips[0])), sf2ud_dips,
        (zzc_cat_u8)(sizeof(sf2ud_roms) / sizeof(sf2ud_roms[0])), sf2ud_roms
    },
    {
        0x000B0111UL, "sf2ue", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "USA 910228",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B_1FD, 0,
        CAT_CPS_B_18, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ue_dips) / sizeof(sf2ue_dips[0])), sf2ue_dips,
        (zzc_cat_u8)(sizeof(sf2ue_roms) / sizeof(sf2ue_roms[0])), sf2ue_roms
    },
    {
        0x000C0111UL, "sf2uf", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "USA 910411",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_15, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2uf_dips) / sizeof(sf2uf_dips[0])), sf2uf_dips,
        (zzc_cat_u8)(sizeof(sf2uf_roms) / sizeof(sf2uf_roms[0])), sf2uf_roms
    },
    {
        0x000D0111UL, "sf2ug", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "USA 910522, Rev. G",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_11, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ug_dips) / sizeof(sf2ug_dips[0])), sf2ug_dips,
        (zzc_cat_u8)(sizeof(sf2ug_roms) / sizeof(sf2ug_roms[0])), sf2ug_roms
    },
    {
        0x000E0111UL, "sf2uh", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "USA 910522, Rev. H",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_13, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2uh_dips) / sizeof(sf2uh_dips[0])), sf2uh_dips,
        (zzc_cat_u8)(sizeof(sf2uh_roms) / sizeof(sf2uh_roms[0])), sf2uh_roms
    },
    {
        0x000F0111UL, "sf2ui", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "USA 910522, Rev. I",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_14, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ui_dips) / sizeof(sf2ui_dips[0])), sf2ui_dips,
        (zzc_cat_u8)(sizeof(sf2ui_roms) / sizeof(sf2ui_roms[0])), sf2ui_roms
    },
    {
        0x00100111UL, "sf2uk", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "USA 911101",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_17, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2uk_dips) / sizeof(sf2uk_dips[0])), sf2uk_dips,
        (zzc_cat_u8)(sizeof(sf2uk_roms) / sizeof(sf2uk_roms[0])), sf2uk_roms
    },
    {
        0x00110111UL, "sf2um", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "USA 920312",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_17, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2um_dips) / sizeof(sf2um_dips[0])), sf2um_dips,
        (zzc_cat_u8)(sizeof(sf2um_roms) / sizeof(sf2um_roms[0])), sf2um_roms
    },
    {
        0x00120111UL, "sf2j", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "Japan 911210, CPS-B-13",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_13, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2j_dips) / sizeof(sf2j_dips[0])), sf2j_dips,
        (zzc_cat_u8)(sizeof(sf2j_roms) / sizeof(sf2j_roms[0])), sf2j_roms
    },
    {
        0x00130111UL, "sf2j17", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "Japan 911210, CPS-B-17",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_17, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2j17_dips) / sizeof(sf2j17_dips[0])), sf2j17_dips,
        (zzc_cat_u8)(sizeof(sf2j17_roms) / sizeof(sf2j17_roms[0])), sf2j17_roms
    },
    {
        0x00140111UL, "sf2ja", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "Japan 910214",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_17, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ja_dips) / sizeof(sf2ja_dips[0])), sf2ja_dips,
        (zzc_cat_u8)(sizeof(sf2ja_roms) / sizeof(sf2ja_roms[0])), sf2ja_roms
    },
    {
        0x00150111UL, "sf2jc", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "Japan 910306",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_12, CAT_mapper_STF29, ZZC_Q_NO_BGHI,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2jc_dips) / sizeof(sf2jc_dips[0])), sf2jc_dips,
        (zzc_cat_u8)(sizeof(sf2jc_roms) / sizeof(sf2jc_roms[0])), sf2jc_roms
    },
    {
        0x00160111UL, "sf2jf", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "Japan 910411",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_15, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2jf_dips) / sizeof(sf2jf_dips[0])), sf2jf_dips,
        (zzc_cat_u8)(sizeof(sf2jf_roms) / sizeof(sf2jf_roms[0])), sf2jf_roms
    },
    {
        0x00170111UL, "sf2jh", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "Japan 910522",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_13, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2jh_dips) / sizeof(sf2jh_dips[0])), sf2jh_dips,
        (zzc_cat_u8)(sizeof(sf2jh_roms) / sizeof(sf2jh_roms[0])), sf2jh_roms
    },
    {
        0x00180111UL, "sf2jl", "sf2", "Street Fighter II: The World Warrior", "1991", "Capcom", "Japan 920312",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_17, CAT_mapper_STF29, 0UL,
        10000000UL, 167680UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00100000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2jl_dips) / sizeof(sf2jl_dips[0])), sf2jl_dips,
        (zzc_cat_u8)(sizeof(sf2jl_roms) / sizeof(sf2jl_roms[0])), sf2jl_roms
    },
    {
        0x00000112UL, "sf2ce", 0, "Street Fighter II': Champion Edition", "1992", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_S9263B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00180000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ce_dips) / sizeof(sf2ce_dips[0])), sf2ce_dips,
        (zzc_cat_u8)(sizeof(sf2ce_roms) / sizeof(sf2ce_roms[0])), sf2ce_roms
    },
    {
        0x00010112UL, "sf2ceea", "sf2ce", "Street Fighter II': Champion Edition", "1992", "Capcom", "World 920313",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_S9263B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00180000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ceea_dips) / sizeof(sf2ceea_dips[0])), sf2ceea_dips,
        (zzc_cat_u8)(sizeof(sf2ceea_roms) / sizeof(sf2ceea_roms[0])), sf2ceea_roms
    },
    {
        0x00020112UL, "sf2ceec", "sf2ce", "Street Fighter II': Champion Edition", "1992", "Capcom", "World 920803",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_S9263B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00180000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ceec_dips) / sizeof(sf2ceec_dips[0])), sf2ceec_dips,
        (zzc_cat_u8)(sizeof(sf2ceec_roms) / sizeof(sf2ceec_roms[0])), sf2ceec_roms
    },
    {
        0x00030112UL, "sf2ceua", "sf2ce", "Street Fighter II': Champion Edition", "1992", "Capcom", "USA 920313",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_S9263B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00180000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ceua_dips) / sizeof(sf2ceua_dips[0])), sf2ceua_dips,
        (zzc_cat_u8)(sizeof(sf2ceua_roms) / sizeof(sf2ceua_roms[0])), sf2ceua_roms
    },
    {
        0x00040112UL, "sf2ceub", "sf2ce", "Street Fighter II': Champion Edition", "1992", "Capcom", "USA 920513",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_S9263B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00180000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ceub_dips) / sizeof(sf2ceub_dips[0])), sf2ceub_dips,
        (zzc_cat_u8)(sizeof(sf2ceub_roms) / sizeof(sf2ceub_roms[0])), sf2ceub_roms
    },
    {
        0x00050112UL, "sf2ceuc", "sf2ce", "Street Fighter II': Champion Edition", "1992", "Capcom", "USA 920803",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_S9263B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00180000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ceuc_dips) / sizeof(sf2ceuc_dips[0])), sf2ceuc_dips,
        (zzc_cat_u8)(sizeof(sf2ceuc_roms) / sizeof(sf2ceuc_roms[0])), sf2ceuc_roms
    },
    {
        0x00060112UL, "sf2cet", "sf2ce", "Street Fighter II': Champion Edition", "1992", "Capcom", "Taiwan 920313",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_S9263B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00180000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2cet_dips) / sizeof(sf2cet_dips[0])), sf2cet_dips,
        (zzc_cat_u8)(sizeof(sf2cet_roms) / sizeof(sf2cet_roms[0])), sf2cet_roms
    },
    {
        0x00070112UL, "sf2ceja", "sf2ce", "Street Fighter II': Champion Edition", "1992", "Capcom", "Japan 920322",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_S9263B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00180000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2ceja_dips) / sizeof(sf2ceja_dips[0])), sf2ceja_dips,
        (zzc_cat_u8)(sizeof(sf2ceja_roms) / sizeof(sf2ceja_roms[0])), sf2ceja_roms
    },
    {
        0x00080112UL, "sf2cejb", "sf2ce", "Street Fighter II': Champion Edition", "1992", "Capcom", "Japan 920513",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_S9263B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00180000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2cejb_dips) / sizeof(sf2cejb_dips[0])), sf2cejb_dips,
        (zzc_cat_u8)(sizeof(sf2cejb_roms) / sizeof(sf2cejb_roms[0])), sf2cejb_roms
    },
    {
        0x00090112UL, "sf2cejc", "sf2ce", "Street Fighter II': Champion Edition", "1992", "Capcom", "Japan 920803",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_S9263B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00180000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2cejc_dips) / sizeof(sf2cejc_dips[0])), sf2cejc_dips,
        (zzc_cat_u8)(sizeof(sf2cejc_roms) / sizeof(sf2cejc_roms[0])), sf2cejc_roms
    },
    {
        0x00000113UL, "sf2hf", 0, "Street Fighter II': Hyper Fighting", "1992", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_S9263B, 0UL,
        8500000UL, 142528UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00180000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2hf_dips) / sizeof(sf2hf_dips[0])), sf2hf_dips,
        (zzc_cat_u8)(sizeof(sf2hf_roms) / sizeof(sf2hf_roms[0])), sf2hf_roms
    },
    {
        0x00010113UL, "sf2hfu", "sf2hf", "Street Fighter II': Hyper Fighting", "1992", "Capcom", "USA 921209",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_S9263B, 0UL,
        8500000UL, 142528UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00180000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2hfu_dips) / sizeof(sf2hfu_dips[0])), sf2hfu_dips,
        (zzc_cat_u8)(sizeof(sf2hfu_roms) / sizeof(sf2hfu_roms[0])), sf2hfu_roms
    },
    {
        0x00020113UL, "sf2hfj", "sf2hf", "Street Fighter II' Turbo: Hyper Fighting", "1992", "Capcom", "Japan 921209",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_6B, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_S9263B, 0UL,
        8500000UL, 142528UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00180000UL, 0x00600000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(sf2hfj_dips) / sizeof(sf2hfj_dips[0])), sf2hfj_dips,
        (zzc_cat_u8)(sizeof(sf2hfj_roms) / sizeof(sf2hfj_roms[0])), sf2hfj_roms
    },
    {
        0x00000114UL, "varth", 0, "Varth: Operation Thunderstorm", "1992", "Capcom", "World",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_04, CAT_mapper_VA63B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_270,
        2, 2, 3, { "Shot", "Bomb", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(varth_dips) / sizeof(varth_dips[0])), varth_dips,
        (zzc_cat_u8)(sizeof(varth_roms) / sizeof(varth_roms[0])), varth_roms
    },
    {
        0x00010114UL, "varthr1", "varth", "Varth: Operation Thunderstorm", "1992", "Capcom", "World 920612",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_04, CAT_mapper_VA63B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_270,
        2, 2, 3, { "Shot", "Bomb", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(varthr1_dips) / sizeof(varthr1_dips[0])), varthr1_dips,
        (zzc_cat_u8)(sizeof(varthr1_roms) / sizeof(varthr1_roms[0])), varthr1_roms
    },
    {
        0x00020114UL, "varthu", "varth", "Varth: Operation Thunderstorm", "1992", "Capcom (Romstar license)", "USA 920612",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_04, CAT_mapper_VA63B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_270,
        2, 2, 3, { "Shot", "Bomb", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(varthu_dips) / sizeof(varthu_dips[0])), varthu_dips,
        (zzc_cat_u8)(sizeof(varthu_roms) / sizeof(varthu_roms[0])), varthu_roms
    },
    {
        0x00030114UL, "varthj", "varth", "Varth: Operation Thunderstorm", "1992", "Capcom", "Japan 920714",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_21_BT5, CAT_mapper_VA22B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_270,
        2, 2, 3, { "Shot", "Bomb", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(varthj_dips) / sizeof(varthj_dips[0])), varthj_dips,
        (zzc_cat_u8)(sizeof(varthj_roms) / sizeof(varthj_roms[0])), varthj_roms
    },
    {
        0x00040114UL, "varthjr", "varth", "Varth: Operation Thunderstorm", "1992", "Capcom", "Japan Resale Ver. 920714",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_21_BT5, CAT_mapper_VA63B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_270,
        2, 2, 3, { "Shot", "Bomb", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0x9F }, 3,
        (zzc_cat_u8)(sizeof(varthjr_dips) / sizeof(varthjr_dips[0])), varthjr_dips,
        (zzc_cat_u8)(sizeof(varthjr_roms) / sizeof(varthjr_roms[0])), varthjr_roms
    },
    {
        0x00000115UL, "megaman", 0, "Mega Man: The Power Battle", "1995", "Capcom", "USA",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_RCM63B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Fire", "Jump", "Select", 0, 0, 0 },
        0x00180000UL, 0x00800000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFE, 0xFF }, 2,
        (zzc_cat_u8)(sizeof(megaman_dips) / sizeof(megaman_dips[0])), megaman_dips,
        (zzc_cat_u8)(sizeof(megaman_roms) / sizeof(megaman_roms[0])), megaman_roms
    },
    {
        0x00010115UL, "megamana", "megaman", "Mega Man: The Power Battle", "1995", "Capcom", "Asia 951006",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_RCM63B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Fire", "Jump", "Select", 0, 0, 0 },
        0x00180000UL, 0x00800000UL, 0x00020000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFE, 0xFF }, 2,
        (zzc_cat_u8)(sizeof(megamana_dips) / sizeof(megamana_dips[0])), megamana_dips,
        (zzc_cat_u8)(sizeof(megamana_roms) / sizeof(megamana_roms[0])), megamana_roms
    },
    {
        0x00020115UL, "rockmanj", "megaman", "Rockman: The Power Battle", "1995", "Capcom", "Japan 950922",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_RCM63B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 3, 3, { "Fire", "Jump", "Select", 0, 0, 0 },
        0x00180000UL, 0x00800000UL, 0x00020000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFE, 0xFF }, 2,
        (zzc_cat_u8)(sizeof(rockmanj_dips) / sizeof(rockmanj_dips[0])), rockmanj_dips,
        (zzc_cat_u8)(sizeof(rockmanj_roms) / sizeof(rockmanj_roms[0])), rockmanj_roms
    },
    {
        0x00000116UL, "sfzch", 0, "Street Fighter Zero", "1995", "Capcom", "Japan",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CHANGER, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_RCM63B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00200000UL, 0x00800000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(sfzch_dips) / sizeof(sfzch_dips[0])), sfzch_dips,
        (zzc_cat_u8)(sizeof(sfzch_roms) / sizeof(sfzch_roms[0])), sfzch_roms
    },
    {
        0x00010116UL, "sfach", "sfzch", "Street Fighter Alpha: Warriors' Dreams", "1995", "Capcom", "CPS Changer, Publicity USA 950727",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CHANGER, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_RCM63B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00200000UL, 0x00800000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(sfach_dips) / sizeof(sfach_dips[0])), sfach_dips,
        (zzc_cat_u8)(sizeof(sfach_roms) / sizeof(sfach_roms[0])), sfach_roms
    },
    {
        0x00020116UL, "sfzbch", "sfzch", "Street Fighter Zero", "1995", "Capcom", "CPS Changer, Brazil 950727",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CHANGER, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_RCM63B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 6, 6, { "Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick" },
        0x00200000UL, 0x00800000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(sfzbch_dips) / sizeof(sfzbch_dips[0])), sfzbch_dips,
        (zzc_cat_u8)(sizeof(sfzbch_roms) / sizeof(sfzbch_roms[0])), sfzbch_roms
    },
    {
        0x00000117UL, "qad", 0, "Quiz & Dragons: Capcom Quiz Game", "1992", "Capcom", "USA",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_4B, 0,
        CAT_CPS_B_21_BT7, CAT_mapper_QD22B, ZZC_Q_NO_BGHI,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 4, 4, { "Answer 1", "Answer 2", "Answer 3", "Answer 4", 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xF4, 0xFF }, 2,
        (zzc_cat_u8)(sizeof(qad_dips) / sizeof(qad_dips[0])), qad_dips,
        (zzc_cat_u8)(sizeof(qad_roms) / sizeof(qad_roms[0])), qad_roms
    },
    {
        0x00010117UL, "qadjr", "qad", "Quiz & Dragons: Capcom Quiz Game", "1994", "Capcom", "Japan Resale Ver. 940921",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_4B, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_VA63B, ZZC_Q_NO_BGHI,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 4, 4, { "Answer 1", "Answer 2", "Answer 3", "Answer 4", 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFD, 0xDF }, 2,
        (zzc_cat_u8)(sizeof(qadjr_dips) / sizeof(qadjr_dips[0])), qadjr_dips,
        (zzc_cat_u8)(sizeof(qadjr_roms) / sizeof(qadjr_roms[0])), qadjr_roms
    },
    {
        0x0000011AUL, "pnickj", 0, "Pnickies", "1994", "Capcom", "Japan",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 0,
        CAT_CPS_B_21_DEF, CAT_mapper_PKB10B, 0UL,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 3, { "Turn 1", "Turn 2", "Button 3", 0, 0, 0 },
        0x00100000UL, 0x00200000UL, 0x00010000UL, 0x00040000UL, 0UL,
        { 0xFF, 0xFC, 0xDF }, 2,
        (zzc_cat_u8)(sizeof(pnickj_dips) / sizeof(pnickj_dips[0])), pnickj_dips,
        (zzc_cat_u8)(sizeof(pnickj_roms) / sizeof(pnickj_roms[0])), pnickj_roms
    },
    {
        0x0000011BUL, "wof", 0, "Warriors of Fate", "1992", "Capcom", "World",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_QS1, CAT_mapper_TK263B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(1),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00020000UL, 0x00000000UL, 0x00200000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(wof_dips) / sizeof(wof_dips[0])), wof_dips,
        (zzc_cat_u8)(sizeof(wof_roms) / sizeof(wof_roms[0])), wof_roms
    },
    {
        0x0001011BUL, "wofr1", "wof", "Warriors of Fate", "1992", "Capcom", "World 921002",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_DEF, CAT_mapper_TK263B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(1),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00020000UL, 0x00000000UL, 0x00200000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(wofr1_dips) / sizeof(wofr1_dips[0])), wofr1_dips,
        (zzc_cat_u8)(sizeof(wofr1_roms) / sizeof(wofr1_roms[0])), wofr1_roms
    },
    {
        0x0002011BUL, "wofu", "wof", "Warriors of Fate", "1992", "Capcom", "USA 921031",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_QS1, CAT_mapper_TK263B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(1),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00020000UL, 0x00000000UL, 0x00200000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(wofu_dips) / sizeof(wofu_dips[0])), wofu_dips,
        (zzc_cat_u8)(sizeof(wofu_roms) / sizeof(wofu_roms[0])), wofu_roms
    },
    {
        0x0003011BUL, "wofa", "wof", "Sangokushi II", "1992", "Capcom", "Asia 921005",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_DEF, CAT_mapper_TK263B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(1),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00020000UL, 0x00000000UL, 0x00200000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(wofa_dips) / sizeof(wofa_dips[0])), wofa_dips,
        (zzc_cat_u8)(sizeof(wofa_roms) / sizeof(wofa_roms[0])), wofa_roms
    },
    {
        0x0004011BUL, "wofj", "wof", "Tenchi wo Kurau II: Sekiheki no Tatakai", "1992", "Capcom", "Japan 921031",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_QS1, CAT_mapper_TK263B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(1),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00100000UL, 0x00400000UL, 0x00020000UL, 0x00000000UL, 0x00200000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(wofj_dips) / sizeof(wofj_dips[0])), wofj_dips,
        (zzc_cat_u8)(sizeof(wofj_roms) / sizeof(wofj_roms[0])), wofj_roms
    },
    {
        0x0000011CUL, "dino", 0, "Cadillacs and Dinosaurs", "1993", "Capcom", "World",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_QS2, CAT_mapper_CD63B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(2),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00180000UL, 0x00400000UL, 0x00020000UL, 0x00000000UL, 0x00200000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(dino_dips) / sizeof(dino_dips[0])), dino_dips,
        (zzc_cat_u8)(sizeof(dino_roms) / sizeof(dino_roms[0])), dino_roms
    },
    {
        0x0001011CUL, "dinou", "dino", "Cadillacs and Dinosaurs", "1993", "Capcom", "USA 930201",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_QS2, CAT_mapper_CD63B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(2),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00180000UL, 0x00400000UL, 0x00020000UL, 0x00000000UL, 0x00200000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(dinou_dips) / sizeof(dinou_dips[0])), dinou_dips,
        (zzc_cat_u8)(sizeof(dinou_roms) / sizeof(dinou_roms[0])), dinou_roms
    },
    {
        0x0002011CUL, "dinoa", "dino", "Cadillacs and Dinosaurs", "1993", "Capcom", "Asia TW 930223",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_QS2, CAT_mapper_CD63B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(2),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00180000UL, 0x00400000UL, 0x00020000UL, 0x00000000UL, 0x00200000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(dinoa_dips) / sizeof(dinoa_dips[0])), dinoa_dips,
        (zzc_cat_u8)(sizeof(dinoa_roms) / sizeof(dinoa_roms[0])), dinoa_roms
    },
    {
        0x0003011CUL, "dinoj", "dino", "Cadillacs: Kyouryuu Shin Seiki", "1993", "Capcom", "Japan 930201",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_QS2, CAT_mapper_CD63B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(2),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        3, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00180000UL, 0x00400000UL, 0x00020000UL, 0x00000000UL, 0x00200000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(dinoj_dips) / sizeof(dinoj_dips[0])), dinoj_dips,
        (zzc_cat_u8)(sizeof(dinoj_roms) / sizeof(dinoj_roms[0])), dinoj_roms
    },
    {
        0x0000011DUL, "punisher", 0, "The Punisher", "1993", "Capcom", "World",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_QS3, CAT_mapper_PS63B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(3),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00180000UL, 0x00400000UL, 0x00020000UL, 0x00000000UL, 0x00200000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(punisher_dips) / sizeof(punisher_dips[0])), punisher_dips,
        (zzc_cat_u8)(sizeof(punisher_roms) / sizeof(punisher_roms[0])), punisher_roms
    },
    {
        0x0001011DUL, "punisheru", "punisher", "The Punisher", "1993", "Capcom", "USA 930422",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_QS3, CAT_mapper_PS63B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(3),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00180000UL, 0x00400000UL, 0x00020000UL, 0x00000000UL, 0x00200000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(punisheru_dips) / sizeof(punisheru_dips[0])), punisheru_dips,
        (zzc_cat_u8)(sizeof(punisheru_roms) / sizeof(punisheru_roms[0])), punisheru_roms
    },
    {
        0x0002011DUL, "punisherh", "punisher", "The Punisher", "1993", "Capcom", "Hispanic 930422",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_QS3, CAT_mapper_PS63B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(3),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00180000UL, 0x00400000UL, 0x00020000UL, 0x00000000UL, 0x00200000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(punisherh_dips) / sizeof(punisherh_dips[0])), punisherh_dips,
        (zzc_cat_u8)(sizeof(punisherh_roms) / sizeof(punisherh_roms[0])), punisherh_roms
    },
    {
        0x0003011DUL, "punisherj", "punisher", "The Punisher", "1993", "Capcom", "Japan 930422",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_QS3, CAT_mapper_PS63B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(3),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 2, 2, { "Attack", "Jump", 0, 0, 0, 0 },
        0x00180000UL, 0x00400000UL, 0x00020000UL, 0x00000000UL, 0x00200000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(punisherj_dips) / sizeof(punisherj_dips[0])), punisherj_dips,
        (zzc_cat_u8)(sizeof(punisherj_roms) / sizeof(punisherj_roms[0])), punisherj_roms
    },
    {
        0x0000011EUL, "slammast", 0, "Saturday Night Slam Masters", "1993", "Capcom", "World",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_QS4, CAT_mapper_MB63B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(4),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        4, 3, 3, { "Attack", "Jump", "Pin", 0, 0, 0 },
        0x00200000UL, 0x00600000UL, 0x00020000UL, 0x00000000UL, 0x00400000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(slammast_dips) / sizeof(slammast_dips[0])), slammast_dips,
        (zzc_cat_u8)(sizeof(slammast_roms) / sizeof(slammast_roms[0])), slammast_roms
    },
    {
        0x0001011EUL, "slammastu", "slammast", "Saturday Night Slam Masters", "1993", "Capcom", "USA 930713",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_QS4, CAT_mapper_MB63B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(4),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        4, 3, 3, { "Attack", "Jump", "Pin", 0, 0, 0 },
        0x00200000UL, 0x00600000UL, 0x00020000UL, 0x00000000UL, 0x00400000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(slammastu_dips) / sizeof(slammastu_dips[0])), slammastu_dips,
        (zzc_cat_u8)(sizeof(slammastu_roms) / sizeof(slammastu_roms[0])), slammastu_roms
    },
    {
        0x0002011EUL, "mbomberj", "slammast", "Muscle Bomber: The Body Explosion", "1993", "Capcom", "Japan 930713",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_QS4, CAT_mapper_MB63B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(4),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        4, 3, 3, { "Attack", "Jump", "Pin", 0, 0, 0 },
        0x00200000UL, 0x00600000UL, 0x00020000UL, 0x00000000UL, 0x00400000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(mbomberj_dips) / sizeof(mbomberj_dips[0])), mbomberj_dips,
        (zzc_cat_u8)(sizeof(mbomberj_roms) / sizeof(mbomberj_roms[0])), mbomberj_roms
    },
    {
        0x0000011FUL, "mbombrd", 0, "Muscle Bomber Duo: Ultimate Team Battle", "1993", "Capcom", "World",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_QS5, CAT_mapper_MB63B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(4),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        4, 3, 3, { "Attack", "Jump", "Pin", 0, 0, 0 },
        0x00200000UL, 0x00600000UL, 0x00020000UL, 0x00000000UL, 0x00400000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(mbombrd_dips) / sizeof(mbombrd_dips[0])), mbombrd_dips,
        (zzc_cat_u8)(sizeof(mbombrd_roms) / sizeof(mbombrd_roms[0])), mbombrd_roms
    },
    {
        0x0001011FUL, "mbombrdj", "mbombrd", "Muscle Bomber Duo: Heat Up Warriors", "1993", "Capcom", "Japan 931206",
        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, ZZC_PORTS_QSOUND, 64,
        CAT_CPS_B_21_QS5, CAT_mapper_MB63B, ZZC_Q_KABUKI | ZZC_Q_EEPROM | ZZC_Q_KABUKI_KEY(4),
        12000000UL, 201216UL, 8000000UL, 0UL, 0UL, 0,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        4, 3, 3, { "Attack", "Jump", "Pin", 0, 0, 0 },
        0x00200000UL, 0x00600000UL, 0x00020000UL, 0x00000000UL, 0x00400000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        (zzc_cat_u8)(sizeof(mbombrdj_dips) / sizeof(mbombrdj_dips[0])), mbombrdj_dips,
        (zzc_cat_u8)(sizeof(mbombrdj_roms) / sizeof(mbombrdj_roms[0])), mbombrdj_roms
    },
    {
        0x00000120UL, "pang3", 0, "Pang! 3", "1995", "Mitchell", "Europe",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 64,
        CAT_CPS_B_21_DEF, CAT_mapper_TK263B, ZZC_Q_4WAY | ZZC_Q_EEPROM | ZZC_Q_PRG_ENCRYPTED,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 1, 1, { "Shot", 0, 0, 0, 0, 0 },        /* MAME: "Push 2 is not used" */
        0x00100000UL, 0x00400000UL, 0x00020000UL, 0x00040000UL, 0x00000000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        0, 0,                      /* no DIP switch (settings in the EEPROM) */
        (zzc_cat_u8)(sizeof(pang3_roms) / sizeof(pang3_roms[0])), pang3_roms
    },
    {
        0x00010120UL, "pang3r1", "pang3", "Pang! 3", "1995", "Mitchell", "Europe 950511",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 64,
        CAT_CPS_B_21_DEF, CAT_mapper_TK263B, ZZC_Q_4WAY | ZZC_Q_EEPROM | ZZC_Q_PRG_ENCRYPTED,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 1, 1, { "Shot", 0, 0, 0, 0, 0 },        /* MAME: "Push 2 is not used" */
        0x00100000UL, 0x00400000UL, 0x00020000UL, 0x00040000UL, 0x00000000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        0, 0,                      /* no DIP switch (settings in the EEPROM) */
        (zzc_cat_u8)(sizeof(pang3r1_roms) / sizeof(pang3r1_roms[0])), pang3r1_roms
    },
    {
        0x00020120UL, "pang3j", "pang3", "Pang! 3: Kaitou Tachi no Karei na Gogo", "1995", "Mitchell", "Japan 950511",
        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, ZZC_PORTS_CPS1_2P, 64,
        CAT_CPS_B_21_DEF, CAT_mapper_TK263B, ZZC_Q_4WAY | ZZC_Q_EEPROM | ZZC_Q_PRG_ENCRYPTED,
        12000000UL, 201216UL, 3579545UL, 3579545UL, 1000000UL, 1,
        8000000UL, 512, 262, 384, 224, ZZC_ROT_0,
        2, 1, 1, { "Shot", 0, 0, 0, 0, 0 },        /* MAME: "Push 2 is not used" */
        0x00100000UL, 0x00400000UL, 0x00020000UL, 0x00040000UL, 0x00000000UL,
        { 0xFF, 0xFF, 0xFF }, -1,
        0, 0,                      /* no DIP switch (settings in the EEPROM) */
        (zzc_cat_u8)(sizeof(pang3j_roms) / sizeof(pang3j_roms[0])), pang3j_roms
    }
};
const int zzc_catalog_count = (int)(sizeof(zzc_catalog) / sizeof(zzc_catalog[0]));

/* ------------------------------------------------------------------------------------------ */
const zzc_game_t *zzc_game_by_id(zzc_cat_u32 id)
{
    int i;
    for (i = 0; i < zzc_catalog_count; i++)
        if (zzc_catalog[i].id == id)
            return &zzc_catalog[i];
    return 0;
}

static int cat_streq(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

const zzc_game_t *zzc_game_by_set(const char *set)
{
    int i;
    for (i = 0; i < zzc_catalog_count; i++)
        if (cat_streq(zzc_catalog[i].set, set))
            return &zzc_catalog[i];
    return 0;
}

/* small bitwise CRC32: the catalog is hashed once per run */
static zzc_cat_u32 fp_byte(zzc_cat_u32 c, zzc_cat_u32 b)
{
    int k;
    c ^= (b & 0xFFUL);
    for (k = 0; k < 8; k++)
        c = (c & 1UL) ? (0xEDB88320UL ^ (c >> 1)) : (c >> 1);
    return c;
}

static zzc_cat_u32 fp_u32(zzc_cat_u32 c, zzc_cat_u32 v)
{
    c = fp_byte(c, v >> 24); c = fp_byte(c, v >> 16);
    c = fp_byte(c, v >> 8);  return fp_byte(c, v);
}

zzc_cat_u32 zzc_game_fingerprint(const zzc_game_t *g)
{
    zzc_cat_u32 c = 0xFFFFFFFFUL;
    int i;
    c = fp_u32(c, g->id);
    c = fp_u32(c, ((zzc_cat_u32)g->board << 24) | ((zzc_cat_u32)g->sound << 16) |
                  ((zzc_cat_u32)g->ports << 8) | (zzc_cat_u32)g->eeprom);
    c = fp_u32(c, (zzc_cat_u32)g->cps_b_id); c = fp_u32(c, (zzc_cat_u32)g->mapper);
    c = fp_u32(c, g->quirks);
    c = fp_u32(c, g->m68k_hz); c = fp_u32(c, g->m68k_cycles_frame); c = fp_u32(c, g->z80_hz);
    c = fp_u32(c, g->ym_hz); c = fp_u32(c, g->oki_hz); c = fp_u32(c, g->oki_pin7);
    c = fp_u32(c, g->pixel_hz);
    c = fp_u32(c, ((zzc_cat_u32)g->htotal << 16) | g->vtotal);
    c = fp_u32(c, ((zzc_cat_u32)g->vis_w << 16) | g->vis_h);
    c = fp_u32(c, g->rotation);
    c = fp_u32(c, ((zzc_cat_u32)g->players << 16) | ((zzc_cat_u32)g->buttons << 8) | g->buttons_wired);
    c = fp_u32(c, g->prg_size); c = fp_u32(c, g->gfx_size); c = fp_u32(c, g->z80_size);
    c = fp_u32(c, g->oki_size); c = fp_u32(c, g->qs_size);
    c = fp_u32(c, ((zzc_cat_u32)g->dip_default[0] << 16) | ((zzc_cat_u32)g->dip_default[1] << 8) |
                  g->dip_default[2]);
    c = fp_u32(c, g->nroms);
    for (i = 0; i < g->nroms; i++) {
        const zzc_rom_t *r = &g->roms[i];
        c = fp_u32(c, r->size); c = fp_u32(c, r->crc);
        c = fp_u32(c, ((zzc_cat_u32)r->kind << 16) | ((zzc_cat_u32)r->shift << 8) | r->star);
        c = fp_u32(c, r->base);
    }
    return c ^ 0xFFFFFFFFUL;
}

zzc_cat_u32 zzc_game_rom_bytes(const zzc_game_t *g)
{
    zzc_cat_u32 n = 0;
    int i;
    for (i = 0; i < g->nroms; i++)
        n += g->roms[i].size;
    return n;
}
