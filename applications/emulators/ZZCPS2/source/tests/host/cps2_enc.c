/*
 * cps2_enc.c - host helper of the ZZCPS-2 regression test (tests only): encrypts a SYNTHETIC
 * 68000 program image with a TEST key, using arm/zzc_cps2crypt.c built with
 * ZZC_CPS2CRYPT_ENCRYPT (the inverse of the MAME network the blob uses to decrypt).
 * usage: cps2_enc <plain LE words> <output> <key0 hex> <key1 hex> <from hex> <to hex>
 * Only the words from "from" (included) to "to" (excluded) are encrypted, the rest is copied.
 * ASCII only.
 */
#include <stdio.h>
#include <stdlib.h>
#include "../../arm/zzc_cps2crypt.h"

int main(int argc, char **argv)
{
    FILE *f;
    long n;
    unsigned short *p, *e;
    unsigned int key[2], from, to, i;
    if (argc != 7) { fprintf(stderr, "usage: cps2_enc plain out key0 key1 from to\n"); return 2; }
    f = fopen(argv[1], "rb");
    if (!f) return 2;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    p = malloc((size_t)n); e = malloc((size_t)n);
    if (!p || !e || fread(p, 1, (size_t)n, f) != (size_t)n) return 2;
    fclose(f);
    key[0] = (unsigned int)strtoul(argv[3], 0, 16);
    key[1] = (unsigned int)strtoul(argv[4], 0, 16);
    from = (unsigned int)strtoul(argv[5], 0, 16);
    to = (unsigned int)strtoul(argv[6], 0, 16);
    zzc_cps2_encrypt(p, e, (unsigned int)n, key);
    for (i = 0; i < (unsigned int)n / 2u; i++)
        if (i * 2u < from || i * 2u >= to) e[i] = p[i];
    f = fopen(argv[2], "wb");
    if (!f || fwrite(e, 1, (size_t)n, f) != (size_t)n) return 2;
    fclose(f);
    return 0;
}
