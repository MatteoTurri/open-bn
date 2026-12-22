/*
 * DNAS2 archive module (65) RC6 wrappers: in-place or two-buffer variant, by 16-byte blocks.
 */

#ifndef DNAS2_ARCHIVE_RC6_H
#define DNAS2_ARCHIVE_RC6_H

#include "dnas/dnas2_names.h"

int dnas2_archive_rc6_cbc_decrypt(void *keyIv, unsigned int byteLen, void *in, void *out);
int dnas2_archive_rc6_cbc_encrypt(void *keyIv, unsigned int byteLen, void *in, void *out);

#endif
