/*
 * DNAS2 kakin module (70) DES. Keys, initial vectors and blocks are 8 bytes; count is a number of blocks.
 */

#ifndef DNAS2_KAKIN_DES_H
#define DNAS2_KAKIN_DES_H

#include "dnas/dnas2_names.h"

#define DES_BLOCK_SIZE 8
#define DES_KS_WORDS 32 /* a key schedule: 16 subkeys of 64 bits */

void dnas2_kakin_des_make_schedule(const unsigned char *key, void *ks);
void dnas2_kakin_des_encrypt_block(const unsigned char *src, void *ks, unsigned char *dst);
void dnas2_kakin_des_decrypt_block(const unsigned char *src, void *ks, unsigned char *dst);
void dnas2_kakin_des_ecb_encrypt(const unsigned char *src, const unsigned char *key, unsigned char *dst,
    unsigned int count);
void dnas2_kakin_des_ecb_decrypt(const unsigned char *src, const unsigned char *key, unsigned char *dst,
    unsigned int count);
void dnas2_kakin_des_cbc_encrypt(const unsigned char *src, const unsigned char *key, unsigned char *dst,
    const unsigned char *iv, unsigned int count);
void dnas2_kakin_des_cbc_decrypt(const unsigned char *src, const unsigned char *key, unsigned char *dst,
    const unsigned char *iv, unsigned int count);

#endif
