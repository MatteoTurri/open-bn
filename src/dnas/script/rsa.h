/*
 * DNAS2 script module (60) RSA outer wrapper: decrypts a 128-byte block into out, then fills both
 * local buffers with random bytes.
 */

#ifndef DNAS2_SCRIPT_RSA_H
#define DNAS2_SCRIPT_RSA_H

#include "dnas/dnas2_key.h"
#include "dnas/dnas2_names.h"

int dnas2_script_rsa_public_decrypt(unsigned char *in, unsigned int inLen, struct DnasKey *key, unsigned char *out);

#endif
