/*
 * zzc_eeprom.cpp - serial EEPROM (93C46 organised as 128 x 8 bits) of the CPS-1 QSound boards,
 * kept from ZZCPS-1. The 68000 drives it bit by bit at 0xF1C007 (data in = bit 0, clock = bit 6,
 * chip select = bit 7) and reads data out on bit 0 of the same address (cps_rw.cpp).
 *
 * Derived from FB Alpha 2012 devices/eeprom.cpp (itself from MAME's eeprom.c): command matching,
 * serial shifting, read / write / erase / lock. Removed: the .nv file load and save (there is no
 * file system on Core1) - the cells start erased (0xFF) at every machine init, which is what a
 * new board shows; the games then write their factory settings. Keeping them between sessions
 * would need the launcher to save the cells, which it does not do.
 *
 * ASCII only.
 */
#include "burnint.h"
#include "eeprom.h"

#define SERIAL_BUFFER_LENGTH 40
#define MEMORY_SIZE 1024

static const eeprom_interface *intf;

static INT32 serial_count;
static UINT8 serial_buffer[SERIAL_BUFFER_LENGTH];
static UINT8 eeprom_data[MEMORY_SIZE];
static INT32 eeprom_data_bits;
static INT32 eeprom_read_address;
static INT32 eeprom_clock_count;
static INT32 latch, reset_line, clock_line, sending;
static INT32 locked;
static INT32 reset_delay;
static UINT32 g_stat_reads, g_stat_writes, g_stat_cmds, g_stat_clocks;

static INT32 str_len(const UINT8 *s)
{
	INT32 n = 0;
	while (s[n]) n++;
	return n;
}

static INT32 eeprom_command_match(const char *buf, const char *cmd, INT32 len)
{
	if (cmd == 0) return 0;
	if (len == 0) return 0;

	for (; len > 0;)
	{
		char b = *buf;
		char c = *cmd;

		if ((b == 0) || (c == 0))
			return (b == c);

		switch (c)
		{
			case '0':
			case '1':
				if (b != c) return 0;
				/* fall through */
			case 'X':
			case 'x':
				buf++;
				len--;
				cmd++;
				break;

			case '*':
				c = cmd[1];
				switch (c)
				{
					case '0':
					case '1':
						if (b == c) { cmd++; }
						else        { buf++; len--; }
						break;
					default: return 0;
				}
				break;

			default:
				return 0;
		}
	}
	return (*cmd == 0);
}

extern "C" void EEPROMInit(const eeprom_interface *interface)
{
	INT32 i, n;

	intf = interface;
	n = (1 << intf->address_bits) * intf->data_bits / 8;
	for (i = 0; i < n && i < MEMORY_SIZE; i++)
		eeprom_data[i] = 0xff;
	serial_count = 0;
	serial_buffer[0] = 0;
	latch = 0;
	reset_line = EEPROM_ASSERT_LINE;
	clock_line = EEPROM_ASSERT_LINE;
	eeprom_read_address = 0;
	eeprom_data_bits = 0;
	eeprom_clock_count = 0;
	sending = 0;
	locked = intf->cmd_unlock ? 1 : 0;
	reset_delay = 0;
	g_stat_reads = g_stat_writes = g_stat_cmds = g_stat_clocks = 0;
}

static INT32 address_from(INT32 first, INT32 count)
{
	INT32 i, address = 0;
	for (i = first; i < first + count; i++) {
		address <<= 1;
		if (serial_buffer[i] == '1') address |= 1;
	}
	return address;
}

static void eeprom_write(INT32 bit)
{
	if (serial_count >= SERIAL_BUFFER_LENGTH - 1)
		return;

	serial_buffer[serial_count++] = (bit ? '1' : '0');
	serial_buffer[serial_count] = 0;

	if ((serial_count > intf->address_bits) &&
	    eeprom_command_match((char *)serial_buffer, intf->cmd_read, str_len(serial_buffer) - intf->address_bits))
	{
		INT32 address = address_from(serial_count - intf->address_bits, intf->address_bits);
		if (intf->data_bits == 16)
			eeprom_data_bits = (eeprom_data[2 * address + 0] << 8) + eeprom_data[2 * address + 1];
		else
			eeprom_data_bits = eeprom_data[address];
		eeprom_read_address = address;
		eeprom_clock_count = 0;
		sending = 1;
		serial_count = 0;
		g_stat_cmds++;
	}
	else if ((serial_count > intf->address_bits) &&
	         eeprom_command_match((char *)serial_buffer, intf->cmd_erase, str_len(serial_buffer) - intf->address_bits))
	{
		INT32 address = address_from(serial_count - intf->address_bits, intf->address_bits);
		g_stat_cmds++;
		if (locked == 0)
		{
			if (intf->data_bits == 16)
			{
				eeprom_data[2 * address + 0] = 0xff;
				eeprom_data[2 * address + 1] = 0xff;
			}
			else
				eeprom_data[address] = 0xff;
		}
		else
			serial_count = 0;
	}
	else if ((serial_count > (intf->address_bits + intf->data_bits)) &&
	         eeprom_command_match((char *)serial_buffer, intf->cmd_write,
	                              str_len(serial_buffer) - (intf->address_bits + intf->data_bits)))
	{
		INT32 address = address_from(serial_count - intf->data_bits - intf->address_bits, intf->address_bits);
		INT32 data = address_from(serial_count - intf->data_bits, intf->data_bits);
		g_stat_cmds++;
		if (locked == 0)
		{
			if (intf->data_bits == 16)
			{
				eeprom_data[2 * address + 0] = (UINT8)(data >> 8);
				eeprom_data[2 * address + 1] = (UINT8)(data & 0xff);
			}
			else
				eeprom_data[address] = (UINT8)data;
			g_stat_writes++;
		}
		else
			serial_count = 0;
	}
	else if (eeprom_command_match((char *)serial_buffer, intf->cmd_lock, str_len(serial_buffer)))
	{
		locked = 1;
		serial_count = 0;
	}
	else if (eeprom_command_match((char *)serial_buffer, intf->cmd_unlock, str_len(serial_buffer)))
	{
		locked = 0;
		serial_count = 0;
	}
}

extern "C" void EEPROMReset(void)
{
	serial_count = 0;
	sending = 0;
	reset_delay = intf ? intf->reset_delay : 0;
}

extern "C" void EEPROMWriteBit(INT32 bit)
{
	latch = bit;
}

extern "C" INT32 EEPROMRead(void)
{
	INT32 res;

	if (!intf)
		return 1;
	g_stat_reads++;
	if (sending)
		res = (eeprom_data_bits >> intf->data_bits) & 1;
	else
	{
		if (reset_delay > 0)
		{
			reset_delay--;
			res = 0;
		}
		else
			res = 1;
	}
	return res;
}

extern "C" void EEPROMSetCSLine(INT32 state)
{
	reset_line = state;

	if (reset_line != EEPROM_CLEAR_LINE)
		EEPROMReset();
}

extern "C" void EEPROMSetClockLine(INT32 state)
{
	if (!intf)
		return;
	if (state == EEPROM_PULSE_LINE || (clock_line == EEPROM_CLEAR_LINE && state != EEPROM_CLEAR_LINE))
	{
		g_stat_clocks++;
		if (reset_line == EEPROM_CLEAR_LINE)
		{
			if (sending)
			{
				if (eeprom_clock_count == intf->data_bits && intf->enable_multi_read)
				{
					eeprom_read_address = (eeprom_read_address + 1) & ((1 << intf->address_bits) - 1);
					if (intf->data_bits == 16)
						eeprom_data_bits = (eeprom_data[2 * eeprom_read_address + 0] << 8) + eeprom_data[2 * eeprom_read_address + 1];
					else
						eeprom_data_bits = eeprom_data[eeprom_read_address];
					eeprom_clock_count = 0;
				}
				eeprom_data_bits = (eeprom_data_bits << 1) | 1;
				eeprom_clock_count++;
			}
			else
				eeprom_write(latch);
		}
	}

	clock_line = state;
}

extern "C" void EEPROMScan(INT32 nAction, INT32 *pnMin)
{
	(void)nAction; (void)pnMin;
}

extern "C" UINT32 zzc_eeprom_stat(int i)
{
	return (i == 0) ? g_stat_reads : (i == 1) ? g_stat_writes : (i == 2) ? g_stat_cmds : g_stat_clocks;
}
