/* license:BSD-3-Clause
 * copyright-holders:Paul Leaman, Andreas Naive, Nicola Salmoria,Charles MacDonald
 *
 * zzc_cps2crypt.c - ZZCPS-2: the CPS-2 68000 opcode decryption, ported to C from MAME
 * src/mame/capcom/cps2crypt.cpp (mamedev/mame 89185ed286c7830b4e6daa647d843a929077ecd2, BSD-3-Clause)
 * and the key-file decoding of cps2_state::init_cps2crypt() in src/mame/capcom/cps2.cpp (same
 * commit, BSD-3-Clause). The s-box tables, the key expansions and the Feistel networks are
 * MAME's, unchanged; only the C++ helpers (bitswap<>, BIT, the s-box classes, the UI progress
 * text) are rewritten in plain C. ZZCPS-2 additions: zzc_cps2_encrypt(), the inverse
 * network, used only by the host regression test to build an encrypted synthetic program.
 *
 * ASCII only.
 */
/******************************************************************************

 * CPS-2 Encryption
 *
 * All credit goes to Andreas Naive for breaking the encryption algorithm.
 * Code by Nicola Salmoria.
 * Thanks to Charles MacDonald and Razoola for extracting the data from the hardware.
 *
 *
 * The encryption only affects opcodes, not data.
 *
 * It consists of two 4-round Feistel networks (FN) and involves both
 * the 16-bit opcode and the low 16 bits of the address.
 *
 * Let be:
 *
 * E = 16-bit ciphertext
 * A = 16-bit address
 * K = 64-bit key
 * D = 16-bit plaintext
 * y = FN1(x,k) = function describing the first Feistel network (x,y = 16 bit, k = 64 bit)
 * y = FN2(x,k) = function describing the second Feistel network (x,y = 16 bit, k = 64 bit)
 * y = EX(x) = fixed function that expands the 16-bit x to the 64-bit y
 *
 * Then the cipher can be described as:
 *
 * D = FN2( E, K XOR EX( FN1(A, K ) ) )
 *
 *
 * Each round of the Feistel networks consists of four substitution boxes. The boxes
 * have 6 inputs and 2 outputs. Usually the input is the XOR of a data bit and a key
 * bit, however in some cases only the key is used.
 *
 * (TODO-notes about accuracy of s-boxes)
 *
 * The s-boxes were chosen in order to use an empty key (all FF) for the dead board.
 *
 *
 * Also, the hardware has different watchdog opcodes and address range (see below)
 * which are stored in the battery backed RAM. There doesn't appear to be any relation
 * between those and the 64-bit encryption key, so they probably use an additional
 * 64 bits of battery-backed RAM.
 *
 *
 *
 * First FN:
 *
 *  B(0 1 3 5 8 9 11 12)        A(10 4 6 7 2 13 15 14)
 *          L0                             R0
 *          |                              |
 *         XOR<-----------[F1]<------------|
 *          |                              |
 *          R1                             L1
 *          |                              |
 *          |------------>[F2]----------->XOR
 *          |                              |
 *          L2                             R2
 *          |                              |
 *         XOR<-----------[F3]<------------|
 *          |                              |
 *          R3                             L3
 *          |                              |
 *          |------------>[F4]----------->XOR
 *          |                              |
 *          L4                             R4
 *   (10 4 6 7 2 13 15 14)       (0 1 3 5 8 9 11 12)
 *
 *
 * Second FN:
 *
 *  B(3 5 9 10 8 15 12 11)      A(6 0 2 13 1 4 14 7)
 *          L0                             R0
 *          |                              |
 *         XOR<-----------[F1]<------------|
 *          |                              |
 *          R1                             L1
 *          |                              |
 *          |------------>[F2]----------->XOR
 *          |                              |
 *          L2                             R2
 *          |                              |
 *         XOR<-----------[F3]<------------|
 *          |                              |
 *          R3                             L3
 *          |                              |
 *          |------------>[F4]----------->XOR
 *          |                              |
 *          L4                             R4
 *   (6 0 2 13 1 4 14 7)         (3 5 9 10 8 15 12 11)
 *
 * ******************************************************************************
 *
 * Some Encryption notes.
 * ----------------------
 *
 * Address range.
 *
 * The encryption does _not_ cover the entire address space. The range covered
 * differs per game.
 *
 *
 * Encryption Watchdog.
 *
 * The CPS2 system has a watchdog system that will disable the decryption
 * of data if the watchdog isn't triggered at least once every few seconds.
 * The trigger varies from game to game (some games do use the same) and is
 * basically a 68000 opcode/s instruction. The instruction is the same for
 * all regions of the game. The watchdog instructions are listed alongside
 * the decryption keys.
 *
 *
 ******************************************************************************/
#include "zzc_cps2crypt.h"

#define BIT(x, n) (((x) >> (n)) & 1u)

static const int fn1_groupA[8] = { 10, 4, 6, 7, 2, 13, 15, 14 };
static const int fn1_groupB[8] = {  0, 1, 3, 5, 8,  9, 11, 12 };

static const int fn2_groupA[8] = { 6, 0, 2, 13, 1,  4, 14,  7 };
static const int fn2_groupB[8] = { 3, 5, 9, 10, 8, 15, 12, 11 };

/* The order of the input and output bits in the s-boxes is arbitrary.
   Each s-box can be XORed with an arbitrary vale in range 0-3 (but the same value
   must be used for the corresponding output bits in f1 and f3 or in f2 and f4) */
typedef struct zzc_sbox_s {
    unsigned char table[64];
    int inputs[6];          /* positions of the inputs bits, -1 means no input except from key */
    int outputs[2];         /* positions of the output bits */
} zzc_sbox;

/* MAME's optimised_sbox */
typedef struct zzc_osbox_s {
    unsigned char input_lookup[256];
    unsigned char output[64];
} zzc_osbox;

static const zzc_sbox fn1_r1_boxes[4] =
{
	{   // subkey bits  0- 5
		{
			0,2,2,0,1,0,1,1,3,2,0,3,0,3,1,2,1,1,1,2,1,3,2,2,2,3,3,2,1,1,1,2,
			2,2,0,0,3,1,3,1,1,1,3,0,0,1,0,0,1,2,2,1,2,3,2,2,2,3,1,3,2,0,1,3,
		},
		{ 3, 4, 5, 6, -1, -1 },
		{ 3, 6 }
	},
	{   // subkey bits  6-11
		{
			3,0,2,2,2,1,1,1,1,2,1,0,0,0,2,3,2,3,1,3,0,0,0,2,1,2,2,3,0,3,3,3,
			0,1,3,2,3,3,3,1,1,1,1,2,0,1,2,1,3,2,3,1,1,3,2,2,2,3,1,3,2,3,0,0,
		},
		{ 0, 1, 2, 4, 7, -1 },
		{ 2, 7 }
	},
	{   // subkey bits 12-17
		{
			3,0,3,1,1,0,2,2,3,1,2,0,3,3,2,3,0,1,0,1,2,3,0,2,0,2,0,1,0,0,1,0,
			2,3,1,2,1,0,2,0,2,1,0,1,0,2,1,0,3,1,2,3,1,3,1,1,1,2,0,2,2,0,0,0,
		},
		{ 0, 1, 2, 3, 6, 7 },
		{ 0, 1 }
	},
	{   // subkey bits 18-23
		{
			3,2,0,3,0,2,2,1,1,2,3,2,1,3,2,1,2,2,1,3,3,2,1,0,1,0,1,3,0,0,0,2,
			2,1,0,1,0,1,0,1,3,1,1,2,2,3,2,0,3,3,2,0,2,1,3,3,0,0,3,0,1,1,3,3,
		},
		{ 0, 1, 3, 5, 6, 7 },
		{ 4, 5 }
	},
};

static const zzc_sbox fn1_r2_boxes[4] =
{
	{   // subkey bits 24-29
		{
			3,3,2,0,3,0,3,1,0,3,0,1,0,2,1,3,1,3,0,3,3,1,3,3,3,2,3,2,2,3,1,2,
			0,2,2,1,0,1,2,0,3,3,0,1,3,2,1,2,3,0,1,3,0,1,2,2,1,2,1,2,0,1,3,0,
		},
		{ 0, 1, 2, 3, 6, -1 },
		{ 1, 6 }
	},
	{   // subkey bits 30-35
		{
			1,2,3,2,1,3,0,1,1,0,2,0,0,2,3,2,3,3,0,1,2,2,1,0,1,0,1,2,3,2,1,3,
			2,2,2,0,1,0,2,3,2,1,2,1,2,1,0,3,0,1,2,3,1,2,1,3,2,0,3,2,3,0,2,0,
		},
		{ 2, 4, 5, 6, 7, -1 },
		{ 5, 7 }
	},
	{   // subkey bits 36-41
		{
			0,1,0,2,1,1,0,1,0,2,2,2,1,3,0,0,1,1,3,1,2,2,2,3,1,0,3,3,3,2,2,2,
			1,1,3,0,3,1,3,0,1,3,3,2,1,1,0,0,1,2,2,2,1,1,1,2,2,0,0,3,2,3,1,3,
		},
		{ 1, 2, 3, 4, 5, 7 },
		{ 0, 3 }
	},
	{   // subkey bits 42-47
		{
			2,1,0,3,3,3,2,0,1,2,1,1,1,0,3,1,1,3,3,0,1,2,1,0,0,0,3,0,3,0,3,0,
			1,3,3,3,0,3,2,0,2,1,2,2,2,1,1,3,0,1,0,1,0,1,1,1,1,3,1,0,1,2,3,3,
		},
		{ 0, 1, 3, 4, 6, 7 },
		{ 2, 4 }
	},
};

static const zzc_sbox fn1_r3_boxes[4] =
{
	{   // subkey bits 48-53
		{
			0,0,0,3,3,1,1,0,2,0,2,0,0,0,3,2,0,1,2,3,2,2,1,0,3,0,0,0,0,0,2,3,
			3,0,0,1,1,2,3,3,0,1,3,2,0,1,3,3,2,0,0,1,0,2,0,0,0,3,1,3,3,3,3,3,
		},
		{ 0, 1, 5, 6, 7, -1 },
		{ 0, 5 }
	},
	{   // subkey bits 54-59
		{
			2,3,2,3,0,2,3,0,2,2,3,0,3,2,0,2,1,0,2,3,1,1,1,0,0,1,0,2,1,2,2,1,
			3,0,2,1,2,3,3,0,3,2,3,1,0,2,1,0,1,2,2,3,0,2,1,3,1,3,0,2,1,1,1,3,
		},
		{ 2, 3, 4, 6, 7, -1 },
		{ 6, 7 }
	},
	{   // subkey bits 60-65
		{
			3,0,2,1,1,3,1,2,2,1,2,2,2,0,0,1,2,3,1,0,2,0,0,2,3,1,2,0,0,0,3,0,
			2,1,1,2,0,0,1,2,3,1,1,2,0,1,3,0,3,1,1,0,0,2,3,0,0,0,0,3,2,0,0,0,
		},
		{ 0, 2, 3, 4, 5, 6 },
		{ 1, 4 }
	},
	{   // subkey bits 66-71
		{
			0,1,0,0,2,1,3,2,3,3,2,1,0,1,1,1,1,1,0,3,3,1,1,0,0,2,2,1,0,3,3,2,
			1,3,3,0,3,0,2,1,1,2,3,2,2,2,1,0,0,3,3,3,2,2,3,1,0,2,3,0,3,1,1,0,
		},
		{ 0, 1, 2, 3, 5, 7 },
		{ 2, 3 }
	},
};

static const zzc_sbox fn1_r4_boxes[4] =
{
	{   // subkey bits 72-77
		{
			1,1,1,1,1,0,1,3,3,2,3,0,1,2,0,2,3,3,0,1,2,1,2,3,0,3,2,3,2,0,1,2,
			0,1,0,3,2,1,3,2,3,1,2,3,2,0,1,2,2,0,0,0,2,1,3,0,3,1,3,0,1,3,3,0,
		},
		{ 1, 2, 3, 4, 5, 7 },
		{ 0, 4 }
	},
	{   // subkey bits 78-83
		{
			3,0,0,0,0,1,0,2,3,3,1,3,0,3,1,2,2,2,3,1,0,0,2,0,1,0,2,2,3,3,0,0,
			1,1,3,0,2,3,0,3,0,3,0,2,0,2,0,1,0,3,0,1,3,1,1,0,0,1,3,3,2,2,1,0,
		},
		{ 0, 1, 2, 3, 5, 6 },
		{ 1, 3 }
	},
	{   // subkey bits 84-89
		{
			0,1,1,2,0,1,3,1,2,0,3,2,0,0,3,0,3,0,1,2,2,3,3,2,3,2,0,1,0,0,1,0,
			3,0,2,3,0,2,2,2,1,1,0,2,2,0,0,1,2,1,1,1,2,3,0,3,1,2,3,3,1,1,3,0,
		},
		{ 0, 2, 4, 5, 6, 7 },
		{ 2, 6 }
	},
	{   // subkey bits 90-95
		{
			0,1,2,2,0,1,0,3,2,2,1,1,3,2,0,2,0,1,3,3,0,2,2,3,3,2,0,0,2,1,3,3,
			1,1,1,3,1,2,1,1,0,3,3,2,3,2,3,0,3,1,0,0,3,0,0,0,2,2,2,1,2,3,0,0,
		},
		{ 0, 1, 3, 4, 6, 7 },
		{ 5, 7 }
	},
};

/******************************************************************************/

static const zzc_sbox fn2_r1_boxes[4] =
{
	{   // subkey bits  0- 5
		{
			2,0,2,0,3,0,0,3,1,1,0,1,3,2,0,1,2,0,1,2,0,2,0,2,2,2,3,0,2,1,3,0,
			0,1,0,1,2,2,3,3,0,3,0,2,3,0,1,2,1,1,0,2,0,3,1,1,2,2,1,3,1,1,3,1,
		},
		{ 0, 3, 4, 5, 7, -1 },
		{ 6, 7 }
	},
	{   // subkey bits  6-11
		{
			1,1,0,3,0,2,0,1,3,0,2,0,1,1,0,0,1,3,2,2,0,2,2,2,2,0,1,3,3,3,1,1,
			1,3,1,3,2,2,2,2,2,2,0,1,0,1,1,2,3,1,1,2,0,3,3,3,2,2,3,1,1,1,3,0,
		},
		{ 1, 2, 3, 4, 6, -1 },
		{ 3, 5 }
	},
	{   // subkey bits 12-17
		{
			1,0,2,2,3,3,3,3,1,2,2,1,0,1,2,1,1,2,3,1,2,0,0,1,2,3,1,2,0,0,0,2,
			2,0,1,1,0,0,2,0,0,0,2,3,2,3,0,1,3,0,0,0,2,3,2,0,1,3,2,1,3,1,1,3,
		},
		{ 1, 2, 4, 5, 6, 7 },
		{ 1, 4 }
	},
	{   // subkey bits 18-23
		{
			1,3,3,0,3,2,3,1,3,2,1,1,3,3,2,1,2,3,0,3,1,0,0,2,3,0,0,0,3,3,0,1,
			2,3,0,0,0,1,2,1,3,0,0,1,0,2,2,2,3,3,1,2,1,3,0,0,0,3,0,1,3,2,2,0,
		},
		{ 0, 2, 3, 5, 6, 7 },
		{ 0, 2 }
	},
};

static const zzc_sbox fn2_r2_boxes[4] =
{
	{   // subkey bits 24-29
		{
			3,1,3,0,3,0,3,1,3,0,0,1,1,3,0,3,1,1,0,1,2,3,2,3,3,1,2,2,2,0,2,3,
			2,2,2,1,1,3,3,0,3,1,2,1,1,1,0,2,0,3,3,0,0,2,0,0,1,1,2,1,2,1,1,0,
		},
		{ 0, 2, 4, 6, -1, -1 },
		{ 4, 6 }
	},
	{   // subkey bits 30-35
		{
			0,3,0,3,3,2,1,2,3,1,1,1,2,0,2,3,0,3,1,2,2,1,3,3,3,2,1,2,2,0,1,0,
			2,3,0,1,2,0,1,1,2,0,2,1,2,0,2,3,3,1,0,2,3,3,0,3,1,1,3,0,0,1,2,0,
		},
		{ 1, 3, 4, 5, 6, 7 },
		{ 0, 3 }
	},
	{   // subkey bits 36-41
		{
			0,0,2,1,3,2,1,0,1,2,2,2,1,1,0,3,1,2,2,3,2,1,1,0,3,0,0,1,1,2,3,1,
			3,3,2,2,1,0,1,1,1,2,0,1,2,3,0,3,3,0,3,2,2,0,2,2,1,2,3,2,1,0,2,1,
		},
		{ 0, 1, 3, 4, 5, 7 },
		{ 1, 7 }
	},
	{   // subkey bits 42-47
		{
			0,2,1,2,0,2,2,0,1,3,2,0,3,2,3,0,3,3,2,3,1,2,3,1,2,2,0,0,2,2,1,2,
			2,3,3,3,1,1,0,0,0,3,2,0,3,2,3,1,1,1,1,0,1,0,1,3,0,0,1,2,2,3,2,0,
		},
		{ 1, 2, 3, 5, 6, 7 },
		{ 2, 5 }
	},
};

static const zzc_sbox fn2_r3_boxes[4] =
{
	{   // subkey bits 48-53
		{
			2,1,2,1,2,3,1,3,2,2,1,3,3,0,0,1,0,2,0,3,3,1,0,0,1,1,0,2,3,2,1,2,
			1,1,2,1,1,3,2,2,0,2,2,3,3,3,2,0,0,0,0,0,3,3,3,0,1,2,1,0,2,3,3,1,
		},
		{ 2, 3, 4, 6, -1, -1 },
		{ 3, 5 }
	},
	{   // subkey bits 54-59
		{
			3,2,3,3,1,0,3,0,2,0,1,1,1,0,3,0,3,1,3,1,0,1,2,3,2,2,3,2,0,1,1,2,
			3,0,0,2,1,0,0,2,2,0,1,0,0,2,0,0,1,3,1,3,2,0,3,3,1,0,2,2,2,3,0,0,
		},
		{ 0, 1, 3, 5, 7, -1 },
		{ 0, 2 }
	},
	{   // subkey bits 60-65
		{
			2,2,1,0,2,3,3,0,0,0,1,3,1,2,3,2,2,3,1,3,0,3,0,3,3,2,2,1,0,0,0,2,
			1,2,2,2,0,0,1,2,0,1,3,0,2,3,2,1,3,2,2,2,3,1,3,0,2,0,2,1,0,3,3,1,
		},
		{ 0, 1, 2, 3, 5, 7 },
		{ 1, 6 }
	},
	{   // subkey bits 66-71
		{
			1,2,3,2,0,2,1,3,3,1,0,1,1,2,2,0,0,1,1,1,2,1,1,2,0,1,3,3,1,1,1,2,
			3,3,1,0,2,1,1,1,2,1,0,0,2,2,3,2,3,2,2,0,2,2,3,3,0,2,3,0,2,2,1,1,
		},
		{ 0, 2, 4, 5, 6, 7 },
		{ 4, 7 }
	},
};

static const zzc_sbox fn2_r4_boxes[4] =
{
	{   // subkey bits 72-77
		{
			2,0,1,1,2,1,3,3,1,1,1,2,0,1,0,2,0,1,2,0,2,3,0,2,3,3,2,2,3,2,0,1,
			3,0,2,0,2,3,1,3,2,0,0,1,1,2,3,1,1,1,0,1,2,0,3,3,1,1,1,3,3,1,1,0,
		},
		{ 0, 1, 3, 6, 7, -1 },
		{ 0, 3 }
	},
	{   // subkey bits 78-83
		{
			1,2,2,1,0,3,3,1,0,2,2,2,1,0,1,0,1,1,0,1,0,2,1,0,2,1,0,2,3,2,3,3,
			2,2,1,2,2,3,1,3,3,3,0,1,0,1,3,0,0,0,1,2,0,3,3,2,3,2,1,3,2,1,0,2,
		},
		{ 0, 1, 2, 4, 5, 6 },
		{ 4, 7 }
	},
	{   // subkey bits 84-89
		{
			2,3,2,1,3,2,3,0,0,2,1,1,0,0,3,2,3,1,0,1,2,2,2,1,3,2,2,1,0,2,1,2,
			0,3,1,0,0,3,1,1,3,3,2,0,1,0,1,3,0,0,1,2,1,2,3,2,1,0,0,3,2,1,1,3,
		},
		{ 0, 2, 3, 4, 5, 7 },
		{ 1, 2 }
	},
	{   // subkey bits 90-95
		{
			2,0,0,3,2,2,2,1,3,3,1,1,2,0,0,3,1,0,3,2,1,0,2,0,3,2,2,3,2,0,3,0,
			1,3,0,2,2,1,3,3,0,1,0,3,1,1,3,2,0,3,0,2,3,2,1,3,2,3,0,0,1,3,2,1,
		},
		{ 2, 3, 4, 5, 6, 7 },
		{ 5, 6 }
	},
};


static int extract_inputs(const zzc_sbox *s, unsigned int val)
{
    int res = 0, i;
    for (i = 0; i < 6; ++i)
        if (s->inputs[i] >= 0)
            res |= (int)BIT(val, (unsigned)s->inputs[i]) << i;
    return res;
}

static void optimise(zzc_osbox *out, const zzc_sbox *in)
{
    int i;
    for (i = 0; i < 256; ++i)       /* precalculate the input lookup */
        out->input_lookup[i] = (unsigned char)extract_inputs(in, (unsigned)i);
    for (i = 0; i < 64; ++i) {      /* precalculate the output masks */
        int o = in->table[i];
        out->output[i] = 0;
        if (o & 1) out->output[i] |= (unsigned char)(1 << in->outputs[0]);
        if (o & 2) out->output[i] |= (unsigned char)(1 << in->outputs[1]);
    }
}

static void optimise_sboxes(zzc_osbox *out, const zzc_sbox *in)
{
    int box;
    for (box = 0; box < 4; ++box)
        optimise(&out[box], &in[box]);
}

static unsigned char osbox_fn(const zzc_osbox *s, unsigned char in, zzc_u32 key)
{
    return s->output[s->input_lookup[in] ^ (key & 0x3fu)];
}

static unsigned char fn(unsigned char in, const zzc_osbox *sboxes, zzc_u32 key)
{
    return (unsigned char)(osbox_fn(&sboxes[0], in, key >>  0) |
                           osbox_fn(&sboxes[1], in, key >>  6) |
                           osbox_fn(&sboxes[2], in, key >> 12) |
                           osbox_fn(&sboxes[3], in, key >> 18));
}

/* srckey is the 64-bit master key (2x32 bits)
   dstkey will contain the 96-bit key for the 1st FN (4x24 bits) */
static void expand_1st_key(zzc_u32 *dstkey, const zzc_u32 *srckey)
{
    static const int bits[96] =
    {
        33, 58, 49, 36,  0, 31,
        22, 30,  3, 16,  5, 53,
        10, 41, 23, 19, 27, 39,
        43,  6, 34, 12, 61, 21,
        48, 13, 32, 35,  6, 42,
        43, 14, 21, 41, 52, 25,
        18, 47, 46, 37, 57, 53,
        20,  8, 55, 54, 59, 60,
        27, 33, 35, 18,  8, 15,
        63,  1, 50, 44, 16, 46,
         5,  4, 45, 51, 38, 25,
        13, 11, 62, 29, 48,  2,
        59, 61, 62, 56, 51, 57,
        54,  9, 24, 63, 22,  7,
        26, 42, 45, 40, 23, 14,
         2, 31, 52, 28, 44, 17,
    };
    int i;
    dstkey[0] = dstkey[1] = dstkey[2] = dstkey[3] = 0;
    for (i = 0; i < 96; ++i)
        dstkey[i / 24] |= BIT(srckey[bits[i] / 32], (unsigned)(bits[i] % 32)) << (i % 24);
}

/* srckey is the 64-bit master key (2x32 bits) XORed with the subkey
   dstkey will contain the 96-bit key for the 2nd FN (4x24 bits) */
static void expand_2nd_key(zzc_u32 *dstkey, const zzc_u32 *srckey)
{
    static const int bits[96] =
    {
        34,  9, 32, 24, 44, 54,
        38, 61, 47, 13, 28,  7,
        29, 58, 18,  1, 20, 60,
        15,  6, 11, 43, 39, 19,
        63, 23, 16, 62, 54, 40,
        31,  3, 56, 61, 17, 25,
        47, 38, 55, 57,  5,  4,
        15, 42, 22,  7,  2, 19,
        46, 37, 29, 39, 12, 30,
        49, 57, 31, 41, 26, 27,
        24, 36, 11, 63, 33, 16,
        56, 62, 48, 60, 59, 32,
        12, 30, 53, 48, 10,  0,
        50, 35,  3, 59, 14, 49,
        51, 45, 44,  2, 21, 33,
        55, 52, 23, 28,  8, 26,
    };
    int i;
    dstkey[0] = dstkey[1] = dstkey[2] = dstkey[3] = 0;
    for (i = 0; i < 96; ++i)
        dstkey[i / 24] |= BIT(srckey[bits[i] / 32], (unsigned)(bits[i] % 32)) << (i % 24);
}

/* seed is the 16-bit seed generated by the first FN
   subkey will contain the 64-bit key to be XORed with the master key
   for the 2nd FN (2x32 bits) */
static void expand_subkey(zzc_u32 *subkey, zzc_u32 seed)
{
    /* Note that each row of the table is a permutation of the seed bits. */
    static const int bits[64] =
    {
         5, 10, 14,  9,  4,  0, 15,  6,  1,  8,  3,  2, 12,  7, 13, 11,
         5, 12,  7,  2, 13, 11,  9, 14,  4,  1,  6, 10,  8,  0, 15,  3,
         4, 10,  2,  0,  6,  9, 12,  1, 11,  7, 15,  8, 13,  5, 14,  3,
        14, 11, 12,  7,  4,  5,  2, 10,  1, 15,  0,  9,  8,  6, 13,  3,
    };
    int i;
    subkey[0] = subkey[1] = 0;
    for (i = 0; i < 64; ++i)
        subkey[i / 32] |= BIT(seed, (unsigned)bits[i]) << (i % 32);
}

static unsigned char gather8(zzc_u32 val, const int *bits)  /* MAME bitswap<8>(val, b7 .. b0) */
{
    unsigned char r = 0;
    int i;
    for (i = 0; i < 8; i++)
        r |= (unsigned char)(BIT(val, (unsigned)bits[i]) << i);
    return r;
}

static zzc_u32 scatter8(unsigned char l, unsigned char r, const int *bitsA, const int *bitsB)
{
    zzc_u32 v = 0;
    int i;
    for (i = 0; i < 8; i++)
        v |= (BIT(l, (unsigned)i) << bitsA[i]) | (BIT(r, (unsigned)i) << bitsB[i]);
    return v;
}

static zzc_u32 feistel(zzc_u32 val, const int *bitsA, const int *bitsB,
        const zzc_osbox *boxes1, const zzc_osbox *boxes2, const zzc_osbox *boxes3, const zzc_osbox *boxes4,
        zzc_u32 key1, zzc_u32 key2, zzc_u32 key3, zzc_u32 key4)
{
    unsigned char l = gather8(val, bitsB);
    unsigned char r = gather8(val, bitsA);

    l ^= fn(r, boxes1, key1);
    r ^= fn(l, boxes2, key2);
    l ^= fn(r, boxes3, key3);
    r ^= fn(l, boxes4, key4);

    return scatter8(l, r, bitsA, bitsB);
}

#ifdef ZZC_CPS2CRYPT_ENCRYPT
/* ZZCPS-2, host test only: the inverse of feistel() with the same keys */
static zzc_u32 feistel_inverse(zzc_u32 val, const int *bitsA, const int *bitsB,
        const zzc_osbox *boxes1, const zzc_osbox *boxes2, const zzc_osbox *boxes3, const zzc_osbox *boxes4,
        zzc_u32 key1, zzc_u32 key2, zzc_u32 key3, zzc_u32 key4)
{
    unsigned char l = gather8(val, bitsA);
    unsigned char r = gather8(val, bitsB);

    r ^= fn(l, boxes4, key4);
    l ^= fn(r, boxes3, key3);
    r ^= fn(l, boxes2, key2);
    l ^= fn(r, boxes1, key1);

    return scatter8(l, r, bitsB, bitsA);
}
#endif

/* The s-boxes once optimised (MAME rebuilds them at every decryption: 4 KiB on the stack). */
static zzc_osbox g_sboxes1[4 * 4];
static zzc_osbox g_sboxes2[4 * 4];
static int g_ready;

static void sboxes_init(void)
{
    if (g_ready)
        return;
    optimise_sboxes(&g_sboxes1[0 * 4], fn1_r1_boxes);
    optimise_sboxes(&g_sboxes1[1 * 4], fn1_r2_boxes);
    optimise_sboxes(&g_sboxes1[2 * 4], fn1_r3_boxes);
    optimise_sboxes(&g_sboxes1[3 * 4], fn1_r4_boxes);
    optimise_sboxes(&g_sboxes2[0 * 4], fn2_r1_boxes);
    optimise_sboxes(&g_sboxes2[1 * 4], fn2_r2_boxes);
    optimise_sboxes(&g_sboxes2[2 * 4], fn2_r3_boxes);
    optimise_sboxes(&g_sboxes2[3 * 4], fn2_r4_boxes);
    g_ready = 1;
}

/* MAME: expand master key to 1st FN 96-bit key, add extra bits for s-boxes with less than 6
   inputs */
static void make_key1(zzc_u32 *key1, const zzc_u32 *master_key)
{
    expand_1st_key(key1, master_key);
    key1[0] ^= BIT(key1[0], 1) <<  4;
    key1[0] ^= BIT(key1[0], 2) <<  5;
    key1[0] ^= BIT(key1[0], 8) << 11;
    key1[1] ^= BIT(key1[1], 0) <<  5;
    key1[1] ^= BIT(key1[1], 8) << 11;
    key1[2] ^= BIT(key1[2], 1) <<  5;
    key1[2] ^= BIT(key1[2], 8) << 11;
}

/* MAME: the 2nd FN key for the address class i (low 16 bits of the word address) */
static void make_key2(zzc_u32 *key2, const zzc_u32 *key1, const zzc_u32 *master_key, zzc_u32 i)
{
    zzc_u32 subkey[2];
    /* pass the address through FN1 */
    zzc_u32 seed = feistel(i, fn1_groupA, fn1_groupB,
            &g_sboxes1[0 * 4], &g_sboxes1[1 * 4], &g_sboxes1[2 * 4], &g_sboxes1[3 * 4],
            key1[0], key1[1], key1[2], key1[3]);
    /* expand the result to 64-bit */
    expand_subkey(subkey, seed);
    /* XOR with the master key */
    subkey[0] ^= master_key[0];
    subkey[1] ^= master_key[1];
    /* expand key to 2nd FN 96-bit key */
    expand_2nd_key(key2, subkey);
    /* add extra bits for s-boxes with less than 6 inputs */
    key2[0] ^= BIT(key2[0], 0) <<  5;
    key2[0] ^= BIT(key2[0], 6) << 11;
    key2[1] ^= BIT(key2[1], 0) <<  5;
    key2[1] ^= BIT(key2[1], 1) <<  4;
    key2[2] ^= BIT(key2[2], 2) <<  5;
    key2[2] ^= BIT(key2[2], 3) <<  4;
    key2[2] ^= BIT(key2[2], 7) << 11;
    key2[3] ^= BIT(key2[3], 1) <<  5;
}

/* MAME cps2_decrypt(): rom and dec hold `length` bytes of 68000 words in HOST order (the
   ZZCPS-2 store keeps the 68000 word at A as a little-endian u16 at A, exactly like MAME's
   uint16_t view of its region on a little-endian host). Words whose index is in
   [lower_limit, upper_limit] are decrypted, the others copied. */
void zzc_cps2_decrypt(const zzc_u16 *rom, zzc_u16 *dec, zzc_u32 length, const zzc_u32 *master_key,
                      zzc_u32 lower_limit, zzc_u32 upper_limit)
{
    zzc_u32 key1[4], i;

    sboxes_init();
    make_key1(key1, master_key);
    for (i = 0; i < 0x10000u; ++i) {
        zzc_u32 key2[4], a;
        make_key2(key2, key1, master_key, i);
        /* decrypt the opcodes */
        for (a = i; a < length / 2u; a += 0x10000u) {
            if (a >= lower_limit && a <= upper_limit)
                dec[a] = (zzc_u16)feistel(rom[a], fn2_groupA, fn2_groupB,
                        &g_sboxes2[0 * 4], &g_sboxes2[1 * 4], &g_sboxes2[2 * 4], &g_sboxes2[3 * 4],
                        key2[0], key2[1], key2[2], key2[3]);
            else
                dec[a] = rom[a];
        }
    }
}

#ifdef ZZC_CPS2CRYPT_ENCRYPT
/* ZZCPS-2, host test only: encrypt `length` bytes (the inverse of zzc_cps2_decrypt over the
   whole range). */
void zzc_cps2_encrypt(const zzc_u16 *plain, zzc_u16 *enc, zzc_u32 length, const zzc_u32 *master_key)
{
    zzc_u32 key1[4], i;

    sboxes_init();
    make_key1(key1, master_key);
    for (i = 0; i < 0x10000u; ++i) {
        zzc_u32 key2[4], a;
        if (i >= length / 2u)
            break;
        make_key2(key2, key1, master_key, i);
        for (a = i; a < length / 2u; a += 0x10000u)
            enc[a] = (zzc_u16)feistel_inverse(plain[a], fn2_groupA, fn2_groupB,
                    &g_sboxes2[0 * 4], &g_sboxes2[1 * 4], &g_sboxes2[2 * 4], &g_sboxes2[3 * 4],
                    key2[0], key2[1], key2[2], key2[3]);
    }
}
#endif

/* MAME cps2_state::init_cps2crypt(): the 20-byte key file (the image of what is programmed into
   the B-board) -> 64-bit master key and the decrypted address range in BYTES, lower included, upper excluded. */
void zzc_cps2_key_decode(const zzc_u8 *keyfile, zzc_u32 *key, zzc_u32 *lower, zzc_u32 *upper,
                         zzc_u16 *decoded_out)
{
    zzc_u16 decoded[10];
    int b;

    for (b = 0; b < 10; b++)
        decoded[b] = 0;
    for (b = 0; b < 10 * 16; b++) {
        int bit = (317 - b) % 160;
        if ((keyfile[bit / 8] >> ((bit ^ 7) % 8)) & 1)
            decoded[b / 16] |= (zzc_u16)(0x8000u >> (b % 16));
    }
    key[0] = ((zzc_u32)decoded[0] << 16) | decoded[1];
    key[1] = ((zzc_u32)decoded[2] << 16) | decoded[3];
    /* decoded[4] == watchdog instruction third word
       decoded[5] == watchdog instruction second word
       decoded[6] == watchdog instruction first word
       decoded[7] == 0x4000 (bits 8 to 23 of CPS2 object output address)
       decoded[8] == 0x0900 */
    if (decoded[9] == 0xffffu) {
        /* On a dead board, the only encrypted range is actually FF0000-FFFFFF.
           It doesn't start from 0, and it's the upper half of a 128kB bank. */
        *upper = 0xffffffu;
        *lower = 0xff0000u;
    } else {
        *upper = ((((zzc_u32)~decoded[9] & 0x3ffu) << 14) | 0x3fffu) + 1u;
        *lower = 0;
    }
    if (decoded_out)
        for (b = 0; b < 10; b++)
            decoded_out[b] = decoded[b];
}
