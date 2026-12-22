/*
 * DNAS2 resource module (61): thin wrappers around the whole-message
 * cipher calls of content/des.c, with the key fields of *keys as arguments.
 */

#ifndef DNAS2_RESOURCE_DES_H
#define DNAS2_RESOURCE_DES_H

#include "dnas/dnas2_names.h"

int dnas2_resource_des_cbc_decrypt(unsigned char *keys, unsigned int byteLen, void *in, void *out);
int dnas2_resource_tdes_cbc_decrypt(unsigned char *keys, unsigned int byteLen, void *in, void *out);

#endif
