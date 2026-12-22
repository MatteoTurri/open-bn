/*
 * DNAS2 module 70 random bytes, from rand() of the C library.
 */

#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "dnas2m70_rand.h"

/* Seeds rand() with the time and the process ID. */
int __sce_dnas2_symbol70054(void)
{
	long t = time(0);

	srand((unsigned int)(t + getpid()));
	return 0;
}

/* Makes a random word. */
int __sce_dnas2_symbol70053(unsigned int *out)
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
int __sce_dnas2_symbol70052(void *buf)
{
	unsigned int *words = buf;

	__sce_dnas2_symbol70053(words);
	__sce_dnas2_symbol70053(words + 1);
	__sce_dnas2_symbol70053(words + 2);
	__sce_dnas2_symbol70053(words + 3);
	return 0;
}
