/*
 * The PFS partition of the mail data: the module mounts one partition, the one of the first path it converts, and
 * keeps it until PfsUnMount.
 */

#ifndef MAILER_PFS_H
#define MAILER_PFS_H

#include <string>
#include "bool.h"

/* The partition of the mail data and the home directory in it, which is also the one of libscemail. */
#define PARTITION     "__contents"
#define PARTITION_URI "pfs:/" PARTITION
#define HOME_DIR      "/contents/mailer/bn"
#define HOME_URI      PARTITION_URI HOME_DIR

#define PATH_SIZE 256 /* of a path in HOME_DIR, with its device */

extern "C" {
string PfsConvUri(string uri, BOOL *mounted);
void PfsUnMount();
void PfsMakeDir(const char *uri, int mode);
int PfsSync();
long long PfsGetFreeByte();
const char *PfsGetPrefix();
}

#endif
