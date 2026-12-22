/*
 * DNAS2 auth module (11) random byte helpers: each byte is (double)rand() / 2^31 * 256.
 */

#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "rand.h"

/* Seeds rand() with time() + getpid(). */
int dnas2_auth_rand_seed(void)
{
	long t = time(0);
	srand((unsigned int)(t + getpid()));
	return 0;
}

/* Fills *out with a random word, one random byte at a time. */
int dnas2_auth_rand_word(unsigned int *out)
{
	unsigned char c[4];

	c[0] = 0;  /* redundant as written */

	c[0] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	*out = c[0] << 24;
	c[0] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	*out |= c[0] << 16;
	c[0] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	*out |= c[0] << 8;
	c[0] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	*out |= c[0];
	return 0;
}

/* Fills 16 bytes at buf with random words. */
int dnas2_auth_rand_16bytes(void *buf)
{
	dnas2_auth_rand_word((unsigned int *)buf);
	dnas2_auth_rand_word((unsigned int *)((char *)buf + 4));
	dnas2_auth_rand_word((unsigned int *)((char *)buf + 8));
	dnas2_auth_rand_word((unsigned int *)((char *)buf + 12));
	return 0;
}
