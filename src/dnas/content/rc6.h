/*
 * DNAS2 content module (12): RC6 in CBC mode through BSAFE, with whole-message encrypt and
 * decrypt calls.
 */

#ifndef DNAS2_CONTENT_RC6_H
#define DNAS2_CONTENT_RC6_H

#include "dnas/dnas2_names.h"

int dnas2_content_rc6_128_cbc_decrypt(void *in, void *key, void *out, void *iv, unsigned int count);
int dnas2_content_rc6_128_cbc_decrypt_inplace(void *buf, void *key, void *iv, unsigned int count);
int dnas2_content_rc6_128_cbc_encrypt(void *in, void *key, void *out, void *iv, unsigned int count);
int dnas2_content_rc6_128_cbc_encrypt_inplace(void *buf, void *key, void *iv, unsigned int count);
int dnas2_content_rc6_128_cbc_decrypt_init(void *key, void *iv, void *objOut);
int dnas2_content_rc6_128_cbc_encrypt_init(void *key, void *iv, void *objOut);
int dnas2_content_rc6_decrypt_update(void *obj, void *in, void *out, unsigned int count);
int dnas2_content_rc6_encrypt_update(void *obj, void *in, void *out, unsigned int count);
int dnas2_content_rc6_decrypt_final(void *obj);
int dnas2_content_rc6_encrypt_final(void *obj);

#endif
