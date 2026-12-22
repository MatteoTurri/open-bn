/*
 * DNAS2 kakin module (70) SHA-1.
 */

#ifndef DNAS2_KAKIN_SHA1_H
#define DNAS2_KAKIN_SHA1_H

#include "dnas/dnas2_names.h"

#define SHA1_DIGEST_SIZE 20

/* The flags of dnas2_kakin_sha1_part. */
#define SHA1_FIRST 1 /* start from the initial state, not from digest */
#define SHA1_WHOLE_BLOCKS 2 /* do nothing if len is not a multiple of the 64 bytes of a block */
#define SHA1_LAST 4 /* end the message, which is total bytes long */

void dnas2_kakin_sha1(unsigned char *data, int len, unsigned char *digest);
void dnas2_kakin_sha1_part(unsigned char *data, int len, unsigned char *digest, int total, int flags);

#endif
