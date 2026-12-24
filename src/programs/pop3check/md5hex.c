/*
 * The MD5 digest of a string, in hexadecimal.
 */

#include <stdio.h>
#include <string.h>

#include "md5.h"

/* Writes the digest of a string as 32 hexadecimal digits and a NUL; returns 1. */
int md5hex(char *hex, const char *s)
{
	unsigned char digest[MD5_DIGEST_SIZE];
	MD5Context context;
	int i;

	MD5Init(&context);
	MD5Update(&context, s, strlen(s));
	MD5Final(digest, &context);
	for (i = 0; i < MD5_DIGEST_SIZE; i++)
		sprintf(hex + i * 2, "%02x", digest[i]);
	return 1;
}
