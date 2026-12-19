/*
 * catalog_check.cpp - host test (qemu-arm): every entry of arm/zzc_catalog.c against what the
 * compiled FBNeo Neo Geo driver itself reports (its driver entry and its GetRomInfo /
 * GetRomName for every ROM number the entry lists, and that no other ROM number of the set is
 * a file). Prints CATALOG CHECK: PASS or the differences. ASCII only.
 */
#include "burnint.h"
extern "C" {
#include "zzc_catalog.h"
}
#include "zzn_drivers.h"

int main()
{
	int bad = 0, sets = 0, files = 0;
	for (int g = 0; g < zzc_catalog_count; g++) {
		const zzc_game_t *c = &zzc_catalog[g];
		struct BurnDriver *d = NULL;
		for (unsigned k = 0; k < sizeof(zzn_driver_table) / sizeof(zzn_driver_table[0]); k++)
			if (!strcmp(zzn_driver_table[k]->szShortName, c->engine)) d = zzn_driver_table[k];
		sets++;
		if (!d) { printf("%s: no driver\n", c->set); bad++; continue; }
		if ((c->parent == 0) != (d->szParent == NULL) || (c->parent && strcmp(c->parent, d->szParent))) { printf("%s: parent\n", c->set); bad++; }
		if (c->vis_w != d->nWidth || c->vis_h != d->nHeight) { printf("%s: size %dx%d\n", c->set, d->nWidth, d->nHeight); bad++; }
		/* every catalog file: same size, CRC and name as the driver's ROM number */
		unsigned char listed[256] = { 0 };
		for (int i = 0; i < c->nroms; i++) {
			const zzc_rom_t *r = &c->roms[i];
			struct BurnRomInfo ri; char *nm = NULL;
			memset(&ri, 0, sizeof ri);
			listed[r->fba_index] = 1;
			files++;
			if (d->GetRomInfo(&ri, r->fba_index) || ri.nLen != r->size || ri.nCrc != r->crc) {
				printf("%s: rom %02X size %X/%X crc %08X/%08X\n", c->set, r->fba_index, ri.nLen, (unsigned)r->size, ri.nCrc, (unsigned)r->crc); bad++;
			}
			d->GetRomName(&nm, r->fba_index, 0);
			if (!nm || strcmp(nm, r->name)) { printf("%s: rom %02X name %s/%s\n", c->set, r->fba_index, nm ? nm : "-", r->name); bad++; }
		}
		/* and no game file of the driver is missing from the catalog */
		for (int i = 0; i < 0x80; i++) {
			struct BurnRomInfo ri; char *nm = NULL;
			memset(&ri, 0, sizeof ri);
			if (d->GetRomInfo(&ri, i)) break;
			d->GetRomName(&nm, i, 0);
			if (ri.nLen && nm && nm[0] && !(ri.nType & BRF_NODUMP) && !listed[i]) { printf("%s: driver rom %d (%s) not in the catalog\n", c->set, i, nm); bad++; }
		}
	}
	printf("%d sets, %d files checked, %d differences\n", sets, files, bad);
	printf("CATALOG CHECK: %s\n", bad ? "FAIL" : "PASS");
	return bad != 0;
}
