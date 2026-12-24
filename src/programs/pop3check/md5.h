/*
 * The MD5 message digest (RFC 1321).
 */

#ifndef POP3CHECK_MD5_H
#define POP3CHECK_MD5_H

#define MD5_DIGEST_SIZE 16

typedef unsigned int uint32;

typedef struct {
	uint32 buf[4];
	uint32 bits[2];
	unsigned char in[64];
} MD5Context;

void MD5Init(MD5Context *ctx);
void MD5Update(MD5Context *ctx, const unsigned char *buf, unsigned len);
void MD5Final(unsigned char digest[MD5_DIGEST_SIZE], MD5Context *ctx);
int md5hex(char *hex, const char *s);

#endif
