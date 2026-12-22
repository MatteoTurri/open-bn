/*
 * DNAS2 module 70 random bytes, from rand() of the C library. The functions return 0.
 */

#ifndef DNAS2M70_RAND_H
#define DNAS2M70_RAND_H

#include <stdlib.h>

/* A random byte: rand() scaled from [0, RAND_MAX] to [0, 256). */
#define DNAS2_RAND_BYTE() ((unsigned char)((double)rand() * (1.0 / (RAND_MAX + 1.0)) * 256.0))

int __sce_dnas2_symbol70054(void);
int __sce_dnas2_symbol70053(unsigned int *out);
int __sce_dnas2_symbol70052(void *buf);

#endif
