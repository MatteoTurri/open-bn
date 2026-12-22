/*
 * DNAS2 script module (60): thin wrappers around the whole-message
 * cipher calls of content/des.c, with the key fields of *keys as arguments.
 */

#ifndef DNAS2_SCRIPT_DES_H
#define DNAS2_SCRIPT_DES_H

#include "dnas/dnas2_names.h"

int dnas2_script_des_cbc_decrypt(unsigned char *keys, unsigned int byteLen, void *in, void *out);
int dnas2_script_tdes_cbc_decrypt(unsigned char *keys, unsigned int byteLen, void *in, void *out);

#endif
