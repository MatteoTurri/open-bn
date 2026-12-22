/*
 * DNAS2 content module (12) RSA decryption (BSAFE): decrypts a 1024-bit block with a BER-encoded public
 * key.
 */

#ifndef DNAS2_CONTENT_RSA_H
#define DNAS2_CONTENT_RSA_H

#include "dnas/dnas2_names.h"

int dnas2_content_rsa_public_decrypt(unsigned char *in, unsigned int inLen, unsigned char *keyData, unsigned int keyLen,
    unsigned char *out, unsigned int maxOut, unsigned int *outLen);

#endif
