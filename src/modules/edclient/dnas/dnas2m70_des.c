/*
 * DNAS2 module 70 DES: key schedule, single blocks, and messages in ECB and CBC modes. cfd.c has the same
 * functions.
 */

#include "cfd/des_block.h"
#include "dnas2m70_des.h"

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
void __sce_dnas2_symbol70063(const unsigned char *key, void *ks)
{
	des_key_schedule(get_block(key), ks);
}

/* Encrypts one block with a key schedule. */
void __sce_dnas2_symbol70062(const unsigned char *src, void *ks, unsigned char *dst)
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
void __sce_dnas2_symbol70059(const unsigned char *src, void *ks, unsigned char *dst)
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
void __sce_dnas2_symbol70061(const unsigned char *src, const unsigned char *key, unsigned char *dst, unsigned int count)
{
	unsigned int ks[DES_KS_WORDS];
	unsigned int i;

	__sce_dnas2_symbol70063(key, ks);
	for (i = 0; i < count; i++)
		__sce_dnas2_symbol70062(src + i * DES_BLOCK_SIZE, ks, dst + i * DES_BLOCK_SIZE);
}

/* Decrypts in ECB mode. */
void __sce_dnas2_symbol70060(const unsigned char *src, const unsigned char *key, unsigned char *dst, unsigned int count)
{
	unsigned int ks[DES_KS_WORDS];
	unsigned int i;

	__sce_dnas2_symbol70063(key, ks);
	for (i = 0; i < count; i++)
		__sce_dnas2_symbol70059(src + i * DES_BLOCK_SIZE, ks, dst + i * DES_BLOCK_SIZE);
}

/* Encrypts at least one block in CBC mode; dst may be src. */
void __sce_dnas2_symbol70058(const unsigned char *src, const unsigned char *key, unsigned char *dst,
    const unsigned char *iv, unsigned int count)
{
	unsigned char block[DES_BLOCK_SIZE];
	unsigned int ks[DES_KS_WORDS];
	unsigned int i, j;

	__sce_dnas2_symbol70063(key, ks);

	for (j = 0; j < DES_BLOCK_SIZE; j++)
		block[j] = src[j] ^ iv[j];
	__sce_dnas2_symbol70062(block, ks, dst);

	for (i = 1; i < count; i++) {
		for (j = 0; j < DES_BLOCK_SIZE; j++)
			block[j] = src[i * DES_BLOCK_SIZE + j] ^ dst[(i - 1) * DES_BLOCK_SIZE + j];
		__sce_dnas2_symbol70062(block, ks, dst + i * DES_BLOCK_SIZE);
	}
}

/* Decrypts at least one block in CBC mode; dst must not be src. */
void __sce_dnas2_symbol70057(const unsigned char *src, const unsigned char *key, unsigned char *dst,
    const unsigned char *iv, unsigned int count)
{
	unsigned char block[DES_BLOCK_SIZE];
	unsigned int ks[DES_KS_WORDS];
	unsigned int i, j;

	__sce_dnas2_symbol70063(key, ks);

	__sce_dnas2_symbol70059(src, ks, block);
	for (j = 0; j < DES_BLOCK_SIZE; j++)
		dst[j] = block[j] ^ iv[j];

	for (i = 1; i < count; i++) {
		__sce_dnas2_symbol70059(src + i * DES_BLOCK_SIZE, ks, block);
		for (j = 0; j < DES_BLOCK_SIZE; j++)
			dst[i * DES_BLOCK_SIZE + j] = block[j] ^ src[(i - 1) * DES_BLOCK_SIZE + j];
	}
}
