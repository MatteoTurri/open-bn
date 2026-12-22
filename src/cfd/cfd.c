/*
 * __cfd_symbol*: single and triple-DES drivers in ECB and CBC modes (the cipher
 * is in des_block.h), used to make a key from data in the IOP memory (cfd2.c).
 * The PRNG is in cfd_rand.c.
 */

#include "cfd.h"
#include "des_block.h"

/* Loads the 8-byte big-endian key at `src` and builds its key schedule in `dst`. */
void __cfd_symbol16(unsigned char *src, void *dst)
{
	unsigned long long v = 0;
	int i;

	for (i = 0; i < 8; i++) {
		v <<= 8;
		v |= src[i];
	}
	des_key_schedule(v, dst);
}

/* DES-encrypts one block with a key schedule: (in, schedule, out). */
void __cfd_symbol15(unsigned char *src, void *ks, unsigned char *dst)
{
	unsigned long long v = 0;
	unsigned long long state;
	int i;

	for (i = 0; i < 8; i++) {
		v <<= 8;
		v |= src[i];
	}
	des_encrypt_block(v, &state, ks);

	for (i = 0; i < 8; i++) {
		dst[7 - i] = (unsigned char)state;
		state >>= 8;
	}
}

/* DES-decrypts one block with a key schedule: (in, schedule, out). */
void __cfd_symbol12(unsigned char *src, void *ks, unsigned char *dst)
{
	unsigned long long v = 0;
	unsigned long long state;
	int i;

	for (i = 0; i < 8; i++) {
		v <<= 8;
		v |= src[i];
	}
	des_decrypt_block(v, &state, ks);

	for (i = 0; i < 8; i++) {
		dst[7 - i] = (unsigned char)state;
		state >>= 8;
	}
}

/* DES-ECB encryption of `count` blocks: (in, key, out, count). */
void __cfd_symbol1(unsigned char *src, unsigned char *key, unsigned char *dst, unsigned int count)
{
	unsigned int ks[32];
	unsigned int i;

	__cfd_symbol16(key, ks);
	for (i = 0; i < count; i++)
		__cfd_symbol15(src + i * 8, ks, dst + i * 8);
}

/* --- Drivers: key schedule via __cfd_symbol16, then one call per block ---- */

/* DES-ECB decryption of `count` blocks: (in, key, out, count). */
void __cfd_symbol0(unsigned char *src, unsigned char *key, unsigned char *dst, unsigned int count)
{
	unsigned int ks[32];
	unsigned int i;

	__cfd_symbol16(key, ks);
	for (i = 0; i < count; i++)
		__cfd_symbol12(src + i * 8, ks, dst + i * 8);
}

/* DES-CBC encryption: (in, key, out, iv, count). */
void __cfd_symbol11(unsigned char *src, unsigned char *key, unsigned char *dst, unsigned char *iv, unsigned int count)
{
	unsigned char block[16];
	unsigned int ks[32];
	unsigned int i;
	unsigned int j;

	__cfd_symbol16(key, ks);

	j = 0;
	do {
		block[j] = src[j] ^ iv[j];
		j++;
	} while (j < 8);
	__cfd_symbol15(block, ks, dst);

	i = 1;
	while (i < count) {
		j = 0;
		do {
			block[j] = src[i * 8 + j] ^ dst[(i - 1) * 8 + j];
			j++;
		} while (j < 8);
		__cfd_symbol15(block, ks, dst + i * 8);
		i++;
	}
}

/* DES-CBC decryption: (in, key, out, iv, count); `in` and `out` must not overlap. */
void __cfd_symbol9(unsigned char *src, unsigned char *key, unsigned char *dst, unsigned char *iv, unsigned int count)
{
	unsigned char block[16];
	unsigned int ks[32];
	unsigned int i;
	unsigned int j;

	__cfd_symbol16(key, ks);

	__cfd_symbol12(src, ks, block);
	j = 0;
	do {
		dst[j] = block[j] ^ iv[j];
		j++;
	} while (j < 8);

	i = 1;
	while (i < count) {
		__cfd_symbol12(src + i * 8, ks, block);
		j = 0;
		do {
			dst[i * 8 + j] = block[j] ^ src[(i - 1) * 8 + j];
			j++;
		} while (j < 8);
		i++;
	}
}

/* Triple-DES (EDE) encryption of one block with three key schedules:
   (in, k1, k2, k3, out). */
void __cfd_symbol39(unsigned char *src, void *ks1, void *ks2, void *ks3, unsigned char *dst)
{
	unsigned long long v = 0;
	unsigned long long state;
	int i;

	for (i = 0; i < 8; i++) {
		v <<= 8;
		v |= src[i];
	}

	des_encrypt_block(v, &state, ks1);
	des_decrypt_block(state, &state, ks2);
	des_encrypt_block(state, &state, ks3);

	for (i = 0; i < 8; i++) {
		dst[7 - i] = (unsigned char)state;
		state >>= 8;
	}
}

/* Triple-DES decryption of one block, the inverse of __cfd_symbol39. */
void __cfd_symbol36(unsigned char *src, void *ks1, void *ks2, void *ks3, unsigned char *dst)
{
	unsigned long long v = 0;
	unsigned long long state;
	int i;

	for (i = 0; i < 8; i++) {
		v <<= 8;
		v |= src[i];
	}

	des_decrypt_block(v, &state, ks3);
	des_encrypt_block(state, &state, ks2);
	des_decrypt_block(state, &state, ks1);

	for (i = 0; i < 8; i++) {
		dst[7 - i] = (unsigned char)state;
		state >>= 8;
	}
}

/* --- Triple DES with two keys (32, 29) or one key (25, 22) ---------------- */

/* Two-key triple-DES encryption of one block: (in, k1, k2, out). */
void __cfd_symbol32(unsigned char *src, void *ks1, void *ks2, void *dst)
{
	__cfd_symbol39(src, ks1, ks2, ks1, (unsigned char *)dst);
}

/* Two-key triple-DES decryption of one block: (in, k1, k2, out). */
void __cfd_symbol29(unsigned char *src, void *ks1, void *ks2, void *dst)
{
	__cfd_symbol36(src, ks1, ks2, ks1, (unsigned char *)dst);
}

/* EDE with one key schedule (same result as DES): (in, k, out). */
void __cfd_symbol25(unsigned char *src, void *ks, void *dst)
{
	__cfd_symbol39(src, ks, ks, ks, (unsigned char *)dst);
}

/* Inverse of __cfd_symbol25: (in, k, out). */
void __cfd_symbol22(unsigned char *src, void *ks, void *dst)
{
	__cfd_symbol36(src, ks, ks, ks, (unsigned char *)dst);
}

/* Triple-DES-ECB encryption: (in, key1, key2, key3, out, count). */
void __cfd_symbol38(unsigned char *src, unsigned char *key1, unsigned char *key2, unsigned char *key3,
    unsigned char *dst, unsigned int count)
{
	unsigned int ks1[32];
	unsigned int ks2[32];
	unsigned int ks3[32];
	unsigned int i;

	if (count != 0) {
		__cfd_symbol16(key1, ks1);
		__cfd_symbol16(key2, ks2);
		__cfd_symbol16(key3, ks3);
		for (i = 0; i < count; i++)
			__cfd_symbol39(src + i * 8, ks1, ks2, ks3, dst + i * 8);
	}
}

/* Inputs of the key derivation in __cfd_symbol2. */
static unsigned char cfd_symbol2_seed[32] = {
#include "../../assets/cfd/cfd_symbol2_seed.inc"
};

static unsigned char cfd_symbol2_seedKey[8] = {
#include "../../assets/cfd/cfd_symbol2_seed_key.inc"
};

/* Triple-DES-ECB decryption: (in, key1, key2, key3, out, count). */
void __cfd_symbol37(unsigned char *src, unsigned char *key1, unsigned char *key2, unsigned char *key3,
    unsigned char *dst, unsigned int count)
{
	unsigned int ks1[32];
	unsigned int ks2[32];
	unsigned int ks3[32];
	unsigned int i;

	if (count != 0) {
		__cfd_symbol16(key1, ks1);
		__cfd_symbol16(key2, ks2);
		__cfd_symbol16(key3, ks3);
		for (i = 0; i < count; i++)
			__cfd_symbol36(src + i * 8, ks1, ks2, ks3, dst + i * 8);
	}
}

/* Two-key triple-DES-ECB encryption: (in, key1, key2, out, count). */
void __cfd_symbol31(unsigned char *src, unsigned char *key1, unsigned char *key2, unsigned char *dst,
    unsigned int count)
{
	unsigned int i;
	unsigned int ks1[32];
	unsigned int ks2[32];

	if (count != 0) {
		__cfd_symbol16(key1, ks1);
		__cfd_symbol16(key2, ks2);
		for (i = 0; i < count; i++)
			__cfd_symbol32(src + i * 8, ks1, ks2, dst + i * 8);
	}
}

/* Two-key triple-DES-ECB decryption: (in, key1, key2, out, count). */
void __cfd_symbol30(unsigned char *src, unsigned char *key1, unsigned char *key2, unsigned char *dst,
    unsigned int count)
{
	unsigned int ks1[32];
	unsigned int ks2[32];
	unsigned int i;

	if (count != 0) {
		__cfd_symbol16(key1, ks1);
		__cfd_symbol16(key2, ks2);
		for (i = 0; i < count; i++)
			__cfd_symbol29(src + i * 8, ks1, ks2, dst + i * 8);
	}
}

/* One-key EDE-ECB encryption: (in, key, out, count). */
void __cfd_symbol24(unsigned char *src, unsigned char *key, void *dst, unsigned int count)
{
	unsigned int ks[32];
	unsigned int i;

	if (count != 0) {
		__cfd_symbol16(key, ks);
		for (i = 0; i < count; i++)
			__cfd_symbol25(src + i * 8, ks, (unsigned char *)dst + i * 8);
	}
}

/* One-key EDE-ECB decryption: (in, key, out, count). */
void __cfd_symbol23(unsigned char *src, unsigned char *key, void *dst, unsigned int count)
{
	unsigned int ks[32];
	unsigned int i;

	if (count != 0) {
		__cfd_symbol16(key, ks);
		for (i = 0; i < count; i++)
			__cfd_symbol22(src + i * 8, ks, (unsigned char *)dst + i * 8);
	}
}

/* Triple-DES-CBC encryption: (in, key1, key2, key3, out, iv, count). */
void __cfd_symbol35(unsigned char *src, unsigned char *key1, unsigned char *key2, unsigned char *key3,
    unsigned char *dst, unsigned char *iv, unsigned int count)
{
	unsigned char block[16];
	unsigned int ks1[32];
	unsigned int ks2[32];
	unsigned int ks3[32];
	unsigned int i, j;

	if (count != 0) {
		__cfd_symbol16(key1, ks1);
		__cfd_symbol16(key2, ks2);
		__cfd_symbol16(key3, ks3);
		for (i = 0; i < 8; i++)
			block[i] = src[i] ^ iv[i];
		__cfd_symbol39(block, ks1, ks2, ks3, dst);
		for (j = 1; j < count; j++) {
			for (i = 0; i < 8; i++)
				block[i] = src[j * 8 + i] ^ dst[j * 8 - 8 + i];
			__cfd_symbol39(block, ks1, ks2, ks3, dst + j * 8);
		}
	}
}

/* Triple-DES-CBC decryption; `in` and `out` must not overlap. */
void __cfd_symbol33(unsigned char *src, unsigned char *key1, unsigned char *key2, unsigned char *key3,
    unsigned char *dst, unsigned char *iv, unsigned int count)
{
	unsigned char block[16];
	unsigned int ks1[32];
	unsigned int ks2[32];
	unsigned int ks3[32];
	unsigned int i, j;

	if (count != 0) {
		__cfd_symbol16(key1, ks1);
		__cfd_symbol16(key2, ks2);
		__cfd_symbol16(key3, ks3);
		__cfd_symbol36(src, ks1, ks2, ks3, block);
		for (i = 0; i < 8; i++)
			dst[i] = block[i] ^ iv[i];
		for (j = 1; j < count; j++) {
			__cfd_symbol36(src + j * 8, ks1, ks2, ks3, block);
			for (i = 0; i < 8; i++)
				dst[j * 8 + i] = block[i] ^ src[j * 8 - 8 + i];
		}
	}
}

/* Two-key triple-DES-CBC encryption: (in, key1, key2, out, iv, count). */
void __cfd_symbol28(unsigned char *src, unsigned char *key1, unsigned char *key2, unsigned char *dst, unsigned char *iv,
    unsigned int count)
{
	unsigned char block[16];
	unsigned int ks1[32];
	unsigned int ks2[32];
	unsigned int i, j;

	if (count != 0) {
		__cfd_symbol16(key1, ks1);
		__cfd_symbol16(key2, ks2);
		for (i = 0; i < 8; i++)
			block[i] = src[i] ^ iv[i];
		__cfd_symbol32(block, ks1, ks2, dst);
		for (j = 1; j < count; j++) {
			for (i = 0; i < 8; i++)
				block[i] = src[j * 8 + i] ^ dst[j * 8 - 8 + i];
			__cfd_symbol32(block, ks1, ks2, dst + j * 8);
		}
	}
}

/* Two-key triple-DES-CBC decryption; `in` and `out` must not overlap. */
void __cfd_symbol26(unsigned char *src, unsigned char *key1, unsigned char *key2, unsigned char *dst, unsigned char *iv,
    unsigned int count)
{
	unsigned char block[16];
	unsigned int ks1[32];
	unsigned int ks2[32];
	unsigned int i, j;

	if (count != 0) {
		__cfd_symbol16(key1, ks1);
		__cfd_symbol16(key2, ks2);
		__cfd_symbol29(src, ks1, ks2, block);
		for (i = 0; i < 8; i++)
			dst[i] = block[i] ^ iv[i];
		for (j = 1; j < count; j++) {
			__cfd_symbol29(src + j * 8, ks1, ks2, block);
			for (i = 0; i < 8; i++)
				dst[j * 8 + i] = block[i] ^ src[j * 8 - 8 + i];
		}
	}
}

/* One-key EDE-CBC encryption: (in, key, out, iv, count). */
void __cfd_symbol21(unsigned char *src, unsigned char *key, unsigned char *dst, unsigned char *iv, unsigned int count)
{
	unsigned char block[16];
	unsigned int ks[32];
	unsigned int i, j;

	if (count != 0) {
		__cfd_symbol16(key, ks);
		for (i = 0; i < 8; i++)
			block[i] = src[i] ^ iv[i];
		__cfd_symbol25(block, ks, dst);
		for (j = 1; j < count; j++) {
			for (i = 0; i < 8; i++)
				block[i] = src[j * 8 + i] ^ dst[j * 8 - 8 + i];
			__cfd_symbol25(block, ks, dst + j * 8);
		}
	}
}

/* One-key EDE-CBC decryption; `in` and `out` must not overlap. */
void __cfd_symbol19(unsigned char *src, unsigned char *key, unsigned char *dst, unsigned char *iv, unsigned int count)
{
	unsigned char block[16];
	unsigned int ks[32];
	unsigned int i, j;

	if (count != 0) {
		__cfd_symbol16(key, ks);
		__cfd_symbol22(src, ks, block);
		for (i = 0; i < 8; i++)
			dst[i] = block[i] ^ iv[i];
		for (j = 1; j < count; j++) {
			__cfd_symbol22(src + j * 8, ks, block);
			for (i = 0; i < 8; i++)
				dst[j * 8 + i] = block[i] ^ src[j * 8 - 8 + i];
		}
	}
}

/* DES-CBC decryption that keeps the previous ciphertext block, so it also
   works in place: (in, key, out, iv, count). */
void __cfd_symbol10(unsigned char *src, unsigned char *key, unsigned char *dst, unsigned char *iv, unsigned int count)
{
	unsigned char block[16];
	unsigned int ks[32];
	unsigned char prev[2][8];
	unsigned int i, j;

	__cfd_symbol16(key, ks);
	__cfd_symbol12(src, ks, block);
	for (i = 0; i < 8; i++)
		prev[0][i] = src[i];
	for (i = 0; i < 8; i++)
		dst[i] = block[i] ^ iv[i];
	for (j = 1; j < count; j++) {
		__cfd_symbol12(src + j * 8, ks, block);
		for (i = 0; i < 8; i++)
			prev[j & 1][i] = src[j * 8 + i];
		for (i = 0; i < 8; i++)
			dst[j * 8 + i] = block[i] ^ prev[(j + 1) & 1][i];
	}
}

/* Triple-DES-CBC decryption that also works in place (see __cfd_symbol10). */
void __cfd_symbol34(unsigned char *src, unsigned char *key1, unsigned char *key2, unsigned char *key3,
    unsigned char *dst, unsigned char *iv, unsigned int count)
{
	unsigned char block[16];
	unsigned int ks1[32];
	unsigned int ks2[32];
	unsigned int ks3[32];
	unsigned char prev[2][8];
	unsigned int i, j;

	if (count != 0) {
		__cfd_symbol16(key1, ks1);
		__cfd_symbol16(key2, ks2);
		__cfd_symbol16(key3, ks3);
		__cfd_symbol36(src, ks1, ks2, ks3, block);
		for (i = 0; i < 8; i++)
			prev[0][i] = src[i];
		for (i = 0; i < 8; i++)
			dst[i] = block[i] ^ iv[i];
		for (j = 1; j < count; j++) {
			__cfd_symbol36(src + j * 8, ks1, ks2, ks3, block);
			for (i = 0; i < 8; i++)
				prev[j & 1][i] = src[j * 8 + i];
			for (i = 0; i < 8; i++)
				dst[j * 8 + i] = block[i] ^ prev[(j + 1) & 1][i];
		}
	}
}

/* Two-key triple-DES-CBC decryption that also works in place. */
void __cfd_symbol27(unsigned char *src, unsigned char *key1, unsigned char *key2, unsigned char *dst, unsigned char *iv,
    unsigned int count)
{
	unsigned char block[16];
	unsigned int ks1[32];
	unsigned int ks2[32];
	unsigned char prev[2][8];
	unsigned int i, j;

	if (count != 0) {
		__cfd_symbol16(key1, ks1);
		__cfd_symbol16(key2, ks2);
		__cfd_symbol29(src, ks1, ks2, block);
		for (i = 0; i < 8; i++)
			prev[0][i] = src[i];
		for (i = 0; i < 8; i++)
			dst[i] = block[i] ^ iv[i];
		for (j = 1; j < count; j++) {
			__cfd_symbol29(src + j * 8, ks1, ks2, block);
			for (i = 0; i < 8; i++)
				prev[j & 1][i] = src[j * 8 + i];
			for (i = 0; i < 8; i++)
				dst[j * 8 + i] = block[i] ^ prev[(j + 1) & 1][i];
		}
	}
}

/* One-key EDE-CBC decryption that also works in place. */
void __cfd_symbol20(unsigned char *src, unsigned char *key, unsigned char *dst, unsigned char *iv, unsigned int count)
{
	unsigned char block[16];
	unsigned int ks[32];
	unsigned char prev[2][8];
	unsigned int i, j;

	if (count != 0) {
		__cfd_symbol16(key, ks);
		__cfd_symbol22(src, ks, block);
		for (i = 0; i < 8; i++)
			prev[0][i] = src[i];
		for (i = 0; i < 8; i++)
			dst[i] = block[i] ^ iv[i];
		for (j = 1; j < count; j++) {
			__cfd_symbol22(src + j * 8, ks, block);
			for (i = 0; i < 8; i++)
				prev[j & 1][i] = src[j * 8 + i];
			for (i = 0; i < 8; i++)
				dst[j * 8 + i] = block[i] ^ prev[(j + 1) & 1][i];
		}
	}
}

/* --- CBC drivers on key schedules already built -------------------------- */

/* DES-CBC encryption: (in, schedule, out, iv, count). */
void __cfd_symbol18(unsigned char *src, void *ks, unsigned char *dst, unsigned char *iv, unsigned int count)
{
	unsigned char block[16];
	unsigned int i, j;

	for (i = 0; i < 8; i++)
		block[i] = src[i] ^ iv[i];
	__cfd_symbol15(block, ks, dst);
	for (j = 1; j < count; j++) {
		for (i = 0; i < 8; i++)
			block[i] = src[j * 8 + i] ^ dst[j * 8 - 8 + i];
		__cfd_symbol15(block, ks, dst + j * 8);
	}
}

/* DES-CBC decryption, also in place: (in, schedule, out, iv, count). */
void __cfd_symbol17(unsigned char *src, void *ks, unsigned char *dst, unsigned char *iv, unsigned int count)
{
	unsigned char block[16];
	unsigned char prev[2][8];
	unsigned int i, j;

	__cfd_symbol12(src, ks, block);
	for (i = 0; i < 8; i++)
		prev[0][i] = src[i];
	for (i = 0; i < 8; i++)
		dst[i] = block[i] ^ iv[i];
	for (j = 1; j < count; j++) {
		__cfd_symbol12(src + j * 8, ks, block);
		for (i = 0; i < 8; i++)
			prev[j & 1][i] = src[j * 8 + i];
		for (i = 0; i < 8; i++)
			dst[j * 8 + i] = block[i] ^ prev[(j + 1) & 1][i];
	}
}

/* Triple-DES-CBC encryption: (in, k1, k2, k3, out, iv, count). */
void __cfd_symbol41(unsigned char *src, void *ks1, void *ks2, void *ks3, unsigned char *dst, unsigned char *iv,
    unsigned int count)
{
	unsigned char block[16];
	unsigned int i, j;

	if (count != 0) {
		for (i = 0; i < 8; i++)
			block[i] = src[i] ^ iv[i];
		__cfd_symbol39(block, ks1, ks2, ks3, dst);
		for (j = 1; j < count; j++) {
			for (i = 0; i < 8; i++)
				block[i] = src[j * 8 + i] ^ dst[j * 8 - 8 + i];
			__cfd_symbol39(block, ks1, ks2, ks3, dst + j * 8);
		}
	}
}

/* Triple-DES-CBC decryption, also in place: (in, k1, k2, k3, out, iv, count). */
void __cfd_symbol40(unsigned char *src, void *ks1, void *ks2, void *ks3, unsigned char *dst, unsigned char *iv,
    unsigned int count)
{
	unsigned char block[16];
	unsigned char prev[2][8];
	unsigned int i, j;

	if (count != 0) {
		__cfd_symbol36(src, ks1, ks2, ks3, block);
		for (i = 0; i < 8; i++)
			prev[0][i] = src[i];
		for (i = 0; i < 8; i++)
			dst[i] = block[i] ^ iv[i];
		for (j = 1; j < count; j++) {
			__cfd_symbol36(src + j * 8, ks1, ks2, ks3, block);
			for (i = 0; i < 8; i++)
				prev[j & 1][i] = src[j * 8 + i];
			for (i = 0; i < 8; i++)
				dst[j * 8 + i] = block[i] ^ prev[(j + 1) & 1][i];
		}
	}
}

/* Derives 24 bytes of key material into `dst` with __cfd_symbol42, then
   overwrites the temporary buffer with random bytes. */
int __cfd_symbol2(unsigned char *dst, unsigned int addr, unsigned int size)
{
	unsigned char buf[144];
	unsigned int i;
	unsigned char *p;

	__cfd_symbol42(buf, 128, buf + 128, (addr + size) - 512, 56, cfd_symbol2_seed, cfd_symbol2_seedKey);
	p = buf;
	i = 0;
	for (; i < 24; i++) {
		dst[i] = p[i];
	}
	__cfd_symbol3(buf, 128);
	return 0;
}
