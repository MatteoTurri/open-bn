/*
 * DNAS2 content module (12): protected digest, key-derivation and block-decoding functions.
 */

#ifndef DNAS2_CONTENT_BLOCKS_H
#define DNAS2_CONTENT_BLOCKS_H

#include "dnas/dnas2_names.h"

int dnas2_content_auth_block_ids(unsigned char *blk, unsigned char *out32, unsigned char *out40);
int dnas2_content_auth_block_class(unsigned char *blk, unsigned char *out);
int dnas2_content_auth_block_check(unsigned char *blk);
int dnas2_content_derive_tdes_keys(unsigned char *p, unsigned char *out);
int dnas2_content_derive_des_key(int unused, unsigned char *tbl, int mode, unsigned int lens, unsigned int offs,
    unsigned char *out);
int dnas2_content_decrypt_tail_message(unsigned char *blk, void *wrappedKeys, unsigned char *out, unsigned int *lenp);

#endif
