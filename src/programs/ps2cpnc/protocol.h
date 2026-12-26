/*
 * What ps2cpnc and ps2netcfg agree on: the directory of the settings on Linux and the memory that gives the password.
 */

#ifndef PS2CPNC_PROTOCOL_H
#define PS2CPNC_PROTOCOL_H

/* The RAM disk that ps2netcfg makes, and the directory in it where ps2cpnc puts the settings. */
#define RAMDISK_MOUNT "/var/ps2/network"
#define LINUX_SETTINGS RAMDISK_MOUNT "/hdd"

/* The shared memory of the password: ps2netcfg creates it, ps2cpnc -p writes the password, pppd reads it and removes
   the memory. */
#define PASSWORD_SHM_KEY 0x74191063
#define PASSWORD_SHM_SIZE 256

#endif
