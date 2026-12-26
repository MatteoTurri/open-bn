/*
 * Copies the settings between the disk of the console and the RAM disk, with ps2cpnc.
 */

#include "ps2netcfg.h"

/* Copies the settings from the disk to the RAM disk. Unused. */
static int load_settings(void)
{
	if (can_use_netcfg() != 0)
		goto error;
	if (system_ex(PS2CPNC " -l >/dev/null 2>&1") != 0)
		goto error;
	return 0;

error:
	return -1;
}

/* Copies the settings from the RAM disk to the disk. Unused. */
static int save_settings(void)
{
	if (can_use_netcfg() != 0)
		goto error;
	if (system_ex(PS2CPNC " -s >/dev/null 2>&1") != 0)
		goto error;
	return 0;

error:
	return -1;
}
