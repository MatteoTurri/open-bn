/*
 * DNAS2 kakin module (70) random bytes, from rand() of the C library.
 */

#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "rand.h"

/* Seeds rand() with the time and the process ID. */
int dnas2_kakin_rand_seed(void)
{
	long t = time(0);

	srand((unsigned int)(t + getpid()));
	return 0;
}

/* Makes a random word. */
int dnas2_kakin_rand_word(unsigned int *out)
{
	unsigned char c[4]; /* only c[0] is used */

	c[0] = 0; /* redundant as written */

	c[0] = DNAS2_RAND_BYTE();
	*out = c[0] << 24;
	c[0] = DNAS2_RAND_BYTE();
	*out |= c[0] << 16;
	c[0] = DNAS2_RAND_BYTE();
	*out |= c[0] << 8;
	c[0] = DNAS2_RAND_BYTE();
	*out |= c[0];
	return 0;
}

/* Fills buf with 16 random bytes. */
int dnas2_kakin_rand_16bytes(void *buf)
{
	unsigned int *words = buf;

	dnas2_kakin_rand_word(words);
	dnas2_kakin_rand_word(words + 1);
	dnas2_kakin_rand_word(words + 2);
	dnas2_kakin_rand_word(words + 3);
	return 0;
}
