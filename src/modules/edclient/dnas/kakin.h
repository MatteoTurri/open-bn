/*
 * The encryption of the saved ID ("kakin": billing), a part of DNAS2, with the key that __cfd_symbol4 (cfd/cfd.h)
 * returns.
 */

#ifndef KAKIN_H
#define KAKIN_H

/* The sizes of the data, in clear and encrypted, and of the buffer of the key. */
#define SCE_DNAS2_KAKIN_DATA_SIZE 768
#define SCE_DNAS2_KAKIN_CIPHER_SIZE 1024
#define SCE_DNAS2_KAKIN_KEY_SIZE 32 /* __cfd_symbol4 writes 24 bytes */

#ifdef __cplusplus
extern "C" {
#endif

/* The errors of sceDNAS2KakinDecrypt: the part that does not have the expected value. */
#define SCE_DNAS2_KAKIN_ERR_VERSION (-101)
#define SCE_DNAS2_KAKIN_ERR_HEAD (-102)
#define SCE_DNAS2_KAKIN_ERR_BODY (-103)

int sceDNAS2KakinEncrypt(const unsigned char *key, const void *data, void *cipher);
int sceDNAS2KakinDecrypt(const unsigned char *key, const void *cipher, void *data);

#ifdef __cplusplus
}
#endif

#endif
