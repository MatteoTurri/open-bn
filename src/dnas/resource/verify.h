/*
 * DNAS2 resource module (61): the verifier of the other files, the same as
 * dnas2_script_verify_and_decrypt in script/verify.c, with different public keys.
 */

#ifndef DNAS2_RESOURCE_VERIFY_H
#define DNAS2_RESOURCE_VERIFY_H

#include "dnas/dnas2_names.h"

#ifdef __cplusplus
extern "C" {
#endif

int dnas2_resource_verify_and_decrypt(unsigned int total, unsigned char *buf, unsigned int siglen,
    const unsigned char *sig, unsigned int *outLen);

#ifdef __cplusplus
}
#endif

#endif
