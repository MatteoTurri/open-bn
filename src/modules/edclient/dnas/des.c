/*
 * DNAS2 kakin module (70) DES: key schedule, single blocks, and messages in ECB and CBC modes. cfd.c has the same
 * functions.
 */

#include "cfd/des_block.h"
#include "des.h"

/* Reads a big-endian block. */
static inline unsigned long long get_block(const unsigned char *src)
{
	unsigned long long v = 0;
	int i;

	for (i = 0; i < DES_BLOCK_SIZE; i++) {
		v <<= 8;
		v |= src[i];
	}
	return v;
}

/* Makes the schedule of a key. */
void dnas2_kakin_des_make_schedule(const unsigned char *key, void *ks)
{
	des_key_schedule(get_block(key), ks);
}

/* Encrypts one block with a key schedule. */
void dnas2_kakin_des_encrypt_block(const unsigned char *src, void *ks, unsigned char *dst)
{
	unsigned long long state;
	int i;

	des_encrypt_block(get_block(src), &state, ks);

	for (i = 0; i < DES_BLOCK_SIZE; i++) {
		dst[DES_BLOCK_SIZE - 1 - i] = (unsigned char)state;
		state >>= 8;
	}
}

/* Decrypts one block with a key schedule. */
void dnas2_kakin_des_decrypt_block(const unsigned char *src, void *ks, unsigned char *dst)
{
	unsigned long long state;
	int i;

	des_decrypt_block(get_block(src), &state, ks);

	for (i = 0; i < DES_BLOCK_SIZE; i++) {
		dst[DES_BLOCK_SIZE - 1 - i] = (unsigned char)state;
		state >>= 8;
	}
}

/* Encrypts in ECB mode. */
void dnas2_kakin_des_ecb_encrypt(const unsigned char *src, const unsigned char *key, unsigned char *dst,
    unsigned int count)
{
	unsigned int ks[DES_KS_WORDS];
	unsigned int i;

	dnas2_kakin_des_make_schedule(key, ks);
	for (i = 0; i < count; i++)
		dnas2_kakin_des_encrypt_block(src + i * DES_BLOCK_SIZE, ks, dst + i * DES_BLOCK_SIZE);
}

/* Decrypts in ECB mode. */
void dnas2_kakin_des_ecb_decrypt(const unsigned char *src, const unsigned char *key, unsigned char *dst,
    unsigned int count)
{
	unsigned int ks[DES_KS_WORDS];
	unsigned int i;

	dnas2_kakin_des_make_schedule(key, ks);
	for (i = 0; i < count; i++)
		dnas2_kakin_des_decrypt_block(src + i * DES_BLOCK_SIZE, ks, dst + i * DES_BLOCK_SIZE);
}

/* Encrypts at least one block in CBC mode; dst may be src. */
void dnas2_kakin_des_cbc_encrypt(const unsigned char *src, const unsigned char *key, unsigned char *dst,
    const unsigned char *iv, unsigned int count)
{
	unsigned char block[DES_BLOCK_SIZE];
	unsigned int ks[DES_KS_WORDS];
	unsigned int i, j;

	dnas2_kakin_des_make_schedule(key, ks);

	for (j = 0; j < DES_BLOCK_SIZE; j++)
		block[j] = src[j] ^ iv[j];
	dnas2_kakin_des_encrypt_block(block, ks, dst);

	for (i = 1; i < count; i++) {
		for (j = 0; j < DES_BLOCK_SIZE; j++)
			block[j] = src[i * DES_BLOCK_SIZE + j] ^ dst[(i - 1) * DES_BLOCK_SIZE + j];
		dnas2_kakin_des_encrypt_block(block, ks, dst + i * DES_BLOCK_SIZE);
	}
}

/* Decrypts at least one block in CBC mode; dst must not be src. */
void dnas2_kakin_des_cbc_decrypt(const unsigned char *src, const unsigned char *key, unsigned char *dst,
    const unsigned char *iv, unsigned int count)
{
	unsigned char block[DES_BLOCK_SIZE];
	unsigned int ks[DES_KS_WORDS];
	unsigned int i, j;

	dnas2_kakin_des_make_schedule(key, ks);

	dnas2_kakin_des_decrypt_block(src, ks, block);
	for (j = 0; j < DES_BLOCK_SIZE; j++)
		dst[j] = block[j] ^ iv[j];

	for (i = 1; i < count; i++) {
		dnas2_kakin_des_decrypt_block(src + i * DES_BLOCK_SIZE, ks, block);
		for (j = 0; j < DES_BLOCK_SIZE; j++)
			dst[i * DES_BLOCK_SIZE + j] = block[j] ^ src[(i - 1) * DES_BLOCK_SIZE + j];
	}
}
