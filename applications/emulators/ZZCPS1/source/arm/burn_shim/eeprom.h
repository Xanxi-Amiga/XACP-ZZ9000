#ifndef ZZC_EEPROM_SHIM_H
#define ZZC_EEPROM_SHIM_H
/* eeprom.h - A5: the serial 93C46 of the CPS-1 QSound boards (arm/zzc_eeprom.c, derived from
 * FB Alpha 2012 devices/eeprom.cpp). Same interface as FB Alpha's, without the .nv files: the
 * cells start erased (0xFF) at every machine init. Pang! 3 (PangEEP) is not in the catalog.
 * ASCII only. */
#ifdef __cplusplus
extern "C" {
#endif

typedef struct _eeprom_interface eeprom_interface;
struct _eeprom_interface
{
	INT32 address_bits;	/* EEPROM has 2^address_bits cells */
	INT32 data_bits;	/* every cell has this many bits (8 or 16) */
	const char *cmd_read;	/*   read command string, e.g. "0110" */
	const char *cmd_write;	/*  write command string, e.g. "0111" */
	const char *cmd_erase;	/*  erase command string, or 0 if n/a */
	const char *cmd_lock;	/*   lock command string, or 0 if n/a */
	const char *cmd_unlock;	/* unlock command string, or 0 if n/a */
	INT32 enable_multi_read;	/* 1: several values can be read with one read command */
	INT32 reset_delay;	/* reads that return 0 after a reset before returning 1 */
};

#define EEPROM_CLEAR_LINE	0
#define EEPROM_ASSERT_LINE	1
#define EEPROM_PULSE_LINE	2

void  EEPROMInit(const eeprom_interface *interface);
void  EEPROMReset(void);
INT32 EEPROMRead(void);
void  EEPROMWriteBit(INT32 bit);
void  EEPROMSetCSLine(INT32 state);
void  EEPROMSetClockLine(INT32 state);
void  EEPROMScan(INT32 nAction, INT32 *pnMin);	/* no save states in ZZCPS-1: does nothing */

/* ZZCPS-1 diagnostics */
UINT32 zzc_eeprom_stat(int i);	/* 0 reads, 1 cells written, 2 commands, 3 clock edges */

/* Or all at once (FB Alpha): cps_rw.cpp EEPROMWrite(d & 0x40, d & 0x80, d & 0x01) */
#define EEPROMWrite(clock, cs, bit)		\
	EEPROMWriteBit(bit);		\
	EEPROMSetCSLine(cs ? EEPROM_CLEAR_LINE : EEPROM_ASSERT_LINE);	\
	EEPROMSetClockLine(clock ? EEPROM_ASSERT_LINE : EEPROM_CLEAR_LINE)

#ifdef __cplusplus
}
#endif
#endif
