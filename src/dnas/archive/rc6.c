/* DNAS2 archive module (65) RC6 wrappers: in-place or two-buffer variant, by 16-byte blocks. */

#include "dnas/content/rc6.h"
#include "rc6.h"

/* RC6-CBC encryption of byteLen bytes from in to out (in place when they are
 * equal); 16-byte key at keyIv, IV at keyIv + 16. */
int dnas2_archive_rc6_cbc_encrypt(void *keyIv, unsigned int byteLen, void *in, void *out)
{
	if (in == out)
		dnas2_content_rc6_128_cbc_encrypt_inplace(in, keyIv, (char *)keyIv + 16, byteLen >> 4);
	else
		dnas2_content_rc6_128_cbc_encrypt(in, keyIv, out, (char *)keyIv + 16, byteLen >> 4);
	return 0;
}

/* RC6-CBC decryption of byteLen bytes from in to out (in place when they are
 * equal); 16-byte key at keyIv, IV at keyIv + 16. */
int dnas2_archive_rc6_cbc_decrypt(void *keyIv, unsigned int byteLen, void *in, void *out)
{
	if (in == out)
		dnas2_content_rc6_128_cbc_decrypt_inplace(in, keyIv, (char *)keyIv + 16, byteLen >> 4);
	else
		dnas2_content_rc6_128_cbc_decrypt(in, keyIv, out, (char *)keyIv + 16, byteLen >> 4);
	return 0;
}
