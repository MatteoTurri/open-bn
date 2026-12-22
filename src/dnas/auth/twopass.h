/*
 * DNAS2 auth module (11): protected two-pass block transforms with derived key groups.
 */

#ifndef DNAS2_AUTH_TWOPASS_H
#define DNAS2_AUTH_TWOPASS_H

#include "dnas/dnas2_names.h"

int dnas2_auth_twopass_decrypt_tail_keys(unsigned char *out, int cap, unsigned int *lenp, unsigned char *src,
    unsigned int n, void *wrappedKeys, void *wrapKey);
int dnas2_auth_twopass_decrypt_head_keys(unsigned char *out, int cap, unsigned int *lenp, unsigned char *src,
    unsigned int n, void *wrappedKeys, void *wrapKey);

#endif
