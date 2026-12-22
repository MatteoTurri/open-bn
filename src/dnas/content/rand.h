/*
 * DNAS2 content module (12) pseudo-random generator: seeding, rand and random words.
 */

#ifndef DNAS2_CONTENT_RAND_H
#define DNAS2_CONTENT_RAND_H

#include "dnas/dnas2_names.h"

int dnas2_content_rand_seed(void);
int dnas2_content_rand(void);

/* A random byte (0..255) from the C library rand(). */
#define DNAS2_RAND_BYTE ((unsigned char)(unsigned long)((double)rand() * (1.0 / 2147483648.0) * 256.0))

#endif
