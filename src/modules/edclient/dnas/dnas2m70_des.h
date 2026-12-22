/*
 * DNAS2 module 70 DES. Keys, initial vectors and blocks are 8 bytes; count is a number of blocks.
 */

#ifndef DNAS2M70_DES_H
#define DNAS2M70_DES_H

#define DES_BLOCK_SIZE 8
#define DES_KS_WORDS 32 /* a key schedule: 16 subkeys of 64 bits */

void __sce_dnas2_symbol70063(const unsigned char *key, void *ks);
void __sce_dnas2_symbol70062(const unsigned char *src, void *ks, unsigned char *dst);
void __sce_dnas2_symbol70059(const unsigned char *src, void *ks, unsigned char *dst);
void __sce_dnas2_symbol70061(const unsigned char *src, const unsigned char *key, unsigned char *dst,
    unsigned int count);
void __sce_dnas2_symbol70060(const unsigned char *src, const unsigned char *key, unsigned char *dst,
    unsigned int count);
void __sce_dnas2_symbol70058(const unsigned char *src, const unsigned char *key, unsigned char *dst,
    const unsigned char *iv, unsigned int count);
void __sce_dnas2_symbol70057(const unsigned char *src, const unsigned char *key, unsigned char *dst,
    const unsigned char *iv, unsigned int count);

#endif
