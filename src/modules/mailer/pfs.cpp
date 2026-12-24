/*
 * The mounted partition of the mail data: conversion of "pfs:/partition/path" to a path of the mounted device,
 * creation of directories, synchronization and free space.
 */

#include "pfs.h"
#include <stdio.h>
#include "fs/bbmount.h"
#include "lib/scepfsd.h"

#define DEVICE_FORMAT "pfs%d:"
#define DEVICE_SIZE   64

/* The number of the device ("pfs0:"), or -1 while no partition is mounted. */
static int s_iMountedUnit = -1;
static string s_mountedPartition;
static char s_szMountedPrefix[8]; /* "pfs0:" */

/* Formats the device of a mounted partition ("pfs0:"). */
struct DeviceFormatter {
	typedef char Name[48];
	~DeviceFormatter() {}
	void operator()(Name &device, const char *format, int unit) const { sprintf(device, format, unit); }
};

/*
 * Returns the path of a URI: "pfs:/partition/path" gives "pfsN:/path", mounting the partition if none is mounted yet,
 * or "" if there is no path or the mount fails; "file:path" gives path; anything else is returned as it is. *mounted
 * is set to whether the URI has a partition and a path.
 */
string PfsConvUri(string uri, BOOL *mounted)
{
	*mounted = FALSE;
	if (uri.substr(0, 5) == "pfs:/") {
		string result;
		string partition;
		string path;

		uri = uri.substr(5);

		int sep = uri.find_first_of("/");

		if (sep != -1) {
			partition = uri.substr(0, sep);
			path = uri.substr(sep);
			if (s_iMountedUnit < 0) {
				s_iMountedUnit = BBpfsMounter(partition);
				if (s_iMountedUnit >= 0) {
					s_mountedPartition = partition;
					sprintf(s_szMountedPrefix, DEVICE_FORMAT, s_iMountedUnit);
				}
			}
			*mounted = TRUE;
			if (s_iMountedUnit >= 0) {
				DeviceFormatter::Name device;
				DeviceFormatter format_device;

				format_device(device, DEVICE_FORMAT, s_iMountedUnit);
				result = string(device) + path;
			}
		}
		return result;
	} else if (uri.substr(0, 5) == "file:") {
		uri = uri.substr(5);
	}
	return uri;
}

void PfsUnMount()
{
	if (s_iMountedUnit >= 0) {
		if (BBpfsUnMounter(s_mountedPartition) >= 0)
			s_iMountedUnit = -1;
	}
}

void PfsMakeDir(const char *uri, int mode)
{
	string path(uri);
	string result;
	BOOL mounted;

	result = PfsConvUri(path, &mounted);
	scepfsMkdir(result.c_str(), mode);
}

/* Writes the cached data of the partition to the disk. Returns -1 if none is mounted. */
int PfsSync()
{
	int ret;

	if (s_iMountedUnit < 0) {
		ret = -1;
	} else {
		char device[DEVICE_SIZE];

		sprintf(device, DEVICE_FORMAT, s_iMountedUnit);
		ret = scepfsSync(device, 0);
	}
	return ret;
}

/* Returns the free space of the partition in bytes, or -1 if none is mounted. */
long long PfsGetFreeByte()
{
	long long size;

	if (s_iMountedUnit < 0) {
		size = -1;
	} else {
		char device[DEVICE_SIZE];

		sprintf(device, DEVICE_FORMAT, s_iMountedUnit);

		int zone_size = scepfsDevctl(device, PDIOC_ZONESZ, 0, 0, 0, 0);
		unsigned int free_zones = scepfsDevctl(device, PDIOC_ZONEFREE, 0, 0, 0, 0);

		size = (long long)zone_size * free_zones;
	}
	return size;
}

/* Returns the device of the mounted partition ("pfs0:"), or NULL. */
const char *PfsGetPrefix()
{
	if (s_iMountedUnit >= 0)
		return s_szMountedPrefix;
	return NULL;
}
