/*
 * DNAS2 resource module (61) RSA outer wrapper: decrypts a 128-byte block into out, then fills both
 * local buffers with random bytes.
 */

#ifndef DNAS2_RESOURCE_RSA_H
#define DNAS2_RESOURCE_RSA_H

#include "dnas/dnas2_key.h"
#include "dnas/dnas2_names.h"

int dnas2_resource_rsa_public_decrypt(unsigned char *in, unsigned int inLen, struct DnasKey *key, unsigned char *out);

#endif
