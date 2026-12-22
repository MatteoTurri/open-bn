/*
 * DNAS2 archive module (65): thin wrappers around the whole-message
 * cipher calls of content/des.c, with the key fields of *keys as arguments.
 */

#ifndef DNAS2_ARCHIVE_DES_H
#define DNAS2_ARCHIVE_DES_H

#include "dnas/dnas2_names.h"

int dnas2_archive_des_cbc_decrypt(unsigned char *keys, unsigned int byteLen, void *in, void *out);
int dnas2_archive_des_cbc_encrypt(unsigned char *keys, unsigned int byteLen, void *in, void *out);
int dnas2_archive_tdes_cbc_decrypt(unsigned char *keys, unsigned int byteLen, void *in, void *out);

#endif
