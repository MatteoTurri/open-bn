/*
 * DNAS2 auth module (11): DES (ECB, CBC, EDE) through BSAFE; the twin of content/des.c
 * with its own keys.
 */

#ifndef DNAS2_AUTH_DES_H
#define DNAS2_AUTH_DES_H

#include "dnas/dnas2_names.h"

int dnas2_auth_des_cbc_encrypt(void *in, void *key, void *out, void *iv, unsigned int count);
/* Block cipher wrappers: (in, key, out, n) transforms n blocks of `in` into `out`; 0 or -1. */
int dnas2_auth_des_ecb_decrypt(void *in, void *key, void *out, int n);
int dnas2_auth_des_ecb_encrypt(void *in, void *key, void *out, int n);
int dnas2_auth_tdes_cbc_decrypt2(void *in, void *key1, void *key2, void *key3, void *out, void *iv, unsigned int count);
int dnas2_auth_tdes_cbc_encrypt(void *in, void *key1, void *key2, void *key3, void *out, void *iv, unsigned int count);
int dnas2_auth_tdes_cbc_decrypt_init(void *key1, void *key2, void *key3, void *ivData, void **objOut);
int dnas2_auth_tdes_cbc_encrypt_init(void *key1, void *key2, void *key3, void *ivData, void **objOut);

#endif
