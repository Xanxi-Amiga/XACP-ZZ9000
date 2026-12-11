#ifndef ZZC_CPS2CRYPT_H
#define ZZC_CPS2CRYPT_H
/* zzc_cps2crypt.h - ZZCPS-2 CPS-2 opcode decryption (zzc_cps2crypt.c, from MAME, BSD-3-Clause).
 * ASCII only. */
#ifdef __cplusplus
extern "C" {
#endif

#ifndef ZZC_H
typedef unsigned char  zzc_u8;
typedef unsigned short zzc_u16;
typedef unsigned int   zzc_u32;
#endif

void zzc_cps2_decrypt(const zzc_u16 *rom, zzc_u16 *dec, zzc_u32 length, const zzc_u32 *master_key,
                      zzc_u32 lower_limit, zzc_u32 upper_limit);
void zzc_cps2_key_decode(const zzc_u8 *keyfile, zzc_u32 *key, zzc_u32 *lower, zzc_u32 *upper,
                         zzc_u16 *decoded_out);
#ifdef ZZC_CPS2CRYPT_ENCRYPT
void zzc_cps2_encrypt(const zzc_u16 *plain, zzc_u16 *enc, zzc_u32 length, const zzc_u32 *master_key);
#endif

#ifdef __cplusplus
}
#endif
#endif
