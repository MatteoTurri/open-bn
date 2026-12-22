/*
 * DNAS2 script module (60): the verifier of the compiled scripts. Decrypts two RSA headers with two
 * public keys, checks ASCII markers and the SHA-1 of the payload, decrypts the payload and
 * compacts the result.
 */

#ifndef DNAS2_SCRIPT_VERIFY_H
#define DNAS2_SCRIPT_VERIFY_H

#include "dnas/dnas2_names.h"

#ifdef __cplusplus
extern "C" {
#endif

int dnas2_script_verify_and_decrypt(unsigned int total, unsigned char *buf, unsigned int siglen,
    const unsigned char *sig, unsigned int *outLen);

#ifdef __cplusplus
}
#endif

#endif
