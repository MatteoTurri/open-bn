/*
 * DNAS2 module 70 SHA-1.
 */

#ifndef DNAS2M70_SHA1_H
#define DNAS2M70_SHA1_H

#define SHA1_DIGEST_SIZE 20

/* The flags of __sce_dnas2_symbol70056. */
#define SHA1_FIRST 1 /* start from the initial state, not from digest */
#define SHA1_WHOLE_BLOCKS 2 /* do nothing if len is not a multiple of the 64 bytes of a block */
#define SHA1_LAST 4 /* end the message, which is total bytes long */

void __sce_dnas2_symbol70055(unsigned char *data, int len, unsigned char *digest);
void __sce_dnas2_symbol70056(unsigned char *data, int len, unsigned char *digest, int total, int flags);

#endif
