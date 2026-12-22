/* DNAS2 content module (12): protected two-pass block transforms with derived key groups. */
#define SCE_DNAS2_SHIM dnas2_content_shim
#include "dnas/dnas_prot.h"
#include "des.h"
#include "twopass.h"
#include "rand.h"

/*
 * Derives two groups of four 8-byte blocks (outerKeys, innerKeys) and transforms src into out:
 * the tail of src (last 32 bytes) yields innerKeys, the remaining (n - 32) / 8 blocks
 * go to out. Stores the output length in *lenp; returns 0, or -1 on any
 * failure. Both key groups are overwritten with random bytes before return.
 */
int dnas2_content_twopass_decrypt_tail_keys(unsigned char *out, int cap, unsigned int *lenp, unsigned char *src,
    unsigned int n, void *wrappedKeys, void *wrapKey)
{
	int r;
	unsigned char outerKeys[4][8];
	unsigned char innerKeys[4][8];
	int j;
	unsigned char *wipe1, *wipe2;

	SCE_DNAS_PROT_BEGIN();
	if ((n & 7) != 0 || n < 32 || dnas2_content_des_ecb_encrypt(wrappedKeys, wrapKey, outerKeys[0], 4) < 0) {
		r = -1;
	} else if (dnas2_content_tdes_cbc_decrypt2(src + (n - 32), outerKeys[0], outerKeys[1], outerKeys[2],
	               innerKeys[0], outerKeys[3], 4)
	        < 0
	    || dnas2_content_tdes_cbc_decrypt2(src, innerKeys[0], innerKeys[1], innerKeys[2], out, innerKeys[3],
	           (n - 32) >> 3)
	        < 0) {
		r = -1;
	} else {
		*lenp = n - 32;
		r = 0;
	}
	wipe1 = outerKeys[0];
	for (j = 0; j < 32; j++)
		wipe1[j] = (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
	wipe2 = innerKeys[0];
	for (j = 0; j < 32; j++)
		wipe2[j] = (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/*
 * As dnas2_content_twopass_decrypt_tail_keys, but the first 32 bytes of src yield innerKeys,
 * and the rest is decrypted with the innerKeys blocks in reverse order.
 */
int dnas2_content_twopass_decrypt_head_keys(unsigned char *out, int cap, unsigned int *lenp, unsigned char *src,
    unsigned int n, void *wrappedKeys, void *wrapKey)
{
	int r;
	unsigned char outerKeys[4][8];
	unsigned char innerKeys[4][8];
	int j;
	unsigned char *wipe1, *wipe2;

	SCE_DNAS_PROT_BEGIN();
	if ((n & 7) != 0 || n < 32 || dnas2_content_des_ecb_encrypt(wrappedKeys, wrapKey, outerKeys[0], 4) < 0) {
		r = -1;
	} else if (dnas2_content_tdes_cbc_decrypt2(src, outerKeys[0], outerKeys[1], outerKeys[2], innerKeys[0],
	               outerKeys[3], 4)
	        < 0
	    || dnas2_content_tdes_cbc_decrypt2(src + 32, innerKeys[3], innerKeys[2], innerKeys[1], out, innerKeys[0],
	           (n - 32) >> 3)
	        < 0) {
		r = -1;
	} else {
		*lenp = n - 32;
		r = 0;
	}
	wipe1 = outerKeys[0];
	for (j = 0; j < 32; j++)
		wipe1[j] = (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
	wipe2 = innerKeys[0];
	for (j = 0; j < 32; j++)
		wipe2[j] = (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}
