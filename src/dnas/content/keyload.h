/*
 * DNAS2 content module (12): RSA decryption of a 128-byte block with one of the 100 built-in keys.
 */

#ifndef DNAS2_CONTENT_KEYLOAD_H
#define DNAS2_CONTENT_KEYLOAD_H

#include "dnas/dnas2_names.h"

int dnas2_content_rsa_decrypt_with_slot(unsigned char *in, unsigned int idx, unsigned int *outLen, unsigned char *out);

#endif
