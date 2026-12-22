/*
 * DNAS2 resource module (61): thin wrappers around the whole-message
 * cipher calls of content/des.c, with the key fields of *keys as arguments.
 */

#include "dnas/content/des.h"
#include "des.h"

/* Triple-DES-CBC encryption of byteLen bytes from in to out; *keys holds the
 * three keys and the IV (+24). */
int dnas2_resource_tdes_cbc_encrypt(unsigned char *keys, unsigned int byteLen, void *in, void *out)
{
	dnas2_content_tdes_cbc_encrypt(in, keys, keys + 8, keys + 16, out, keys + 24, byteLen >> 3);
	return 0;
}

/* Triple-DES-CBC decryption of byteLen bytes from in to out; *keys holds the
 * three keys and the IV (+24). */
int dnas2_resource_tdes_cbc_decrypt(unsigned char *keys, unsigned int byteLen, void *in, void *out)
{
	dnas2_content_tdes_cbc_decrypt2(in, keys, keys + 8, keys + 16, out, keys + 24, byteLen >> 3);
	return 0;
}

/* DES-CBC encryption of byteLen bytes from in to out; key at keys, IV at keys + 24. */
int dnas2_resource_des_cbc_encrypt(unsigned char *keys, unsigned int byteLen, void *in, void *out)
{
	dnas2_content_des_cbc_encrypt(in, keys, out, keys + 24, byteLen >> 3);
	return 0;
}

/* DES-CBC decryption of byteLen bytes from in to out; key at keys, IV at keys + 24. */
int dnas2_resource_des_cbc_decrypt(unsigned char *keys, unsigned int byteLen, void *in, void *out)
{
	dnas2_content_des_cbc_decrypt2(in, keys, out, keys + 24, byteLen >> 3);
	return 0;
}
