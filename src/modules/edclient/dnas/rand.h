/*
 * DNAS2 kakin module (70) random bytes, from rand() of the C library. The functions return 0.
 */

#ifndef DNAS2_KAKIN_RAND_H
#define DNAS2_KAKIN_RAND_H

#include <stdlib.h>
#include "dnas/dnas2_names.h"

/* A random byte: rand() scaled from [0, RAND_MAX] to [0, 256). */
#define DNAS2_RAND_BYTE() ((unsigned char)((double)rand() * (1.0 / (RAND_MAX + 1.0)) * 256.0))

int dnas2_kakin_rand_seed(void);
int dnas2_kakin_rand_word(unsigned int *out);
int dnas2_kakin_rand_16bytes(void *buf);

#endif
