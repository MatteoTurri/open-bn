/*
 * DNAS2 content module (12): DES (ECB, CBC, EDE) through BSAFE, and SHA-1.
 */

#ifndef DNAS2_CONTENT_DES_H
#define DNAS2_CONTENT_DES_H

#include "dnas/dnas2_names.h"

int dnas2_content_des_cbc_decrypt2(void *in, void *key, void *out, void *iv, unsigned int count);
int dnas2_content_des_cbc_encrypt(void *in, void *key, void *out, void *iv, unsigned int count);
/* Block cipher wrappers: (in, key, out, n) transforms n blocks of `in` into `out`; 0 or -1. */
int dnas2_content_des_ecb_decrypt(void *in, void *key, void *out, int n);
int dnas2_content_des_ecb_encrypt(void *in, void *key, void *out, int n);
int dnas2_content_tdes_cbc_decrypt2(void *in, void *key1, void *key2, void *key3, void *out, void *iv,
    unsigned int count);
int dnas2_content_tdes_cbc_encrypt(void *in, void *key1, void *key2, void *key3, void *out, void *iv,
    unsigned int count);
int dnas2_content_des_cbc_decrypt(void *in, void *key, void *out, void *iv, unsigned int count);
int dnas2_content_des_cbc_decrypt_init(void *key, void *iv, void *objOut);
int dnas2_content_des_cbc_encrypt_init(void *key, void *iv, void *objOut);
int dnas2_content_des_decrypt_update_inplace(void *obj, void *buf, unsigned int count);
int dnas2_content_tdes_cbc_decrypt_init(void *key1, void *key2, void *key3, void *ivData, void **objOut);
int dnas2_content_tdes_cbc_encrypt_init(void *key1, void *key2, void *key3, void *ivData, void **objOut);
void dnas2_content_sha1(unsigned char *data, int len, unsigned char *out);
void dnas2_content_sha1_part(unsigned char *data, int len, unsigned char *digest, int nbytes, int flags);

#endif
