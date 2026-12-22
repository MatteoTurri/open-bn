/*
 * DNAS2 module 70 SHA-1: the compression of a block, the padding, and the two digest functions.
 */

#include "dnas2m70_sha1.h"

#define SHA1_BLOCK_SIZE 64
#define SHA1_BLOCK_WORDS (SHA1_BLOCK_SIZE / 4)
#define SHA1_STATE_WORDS (SHA1_DIGEST_SIZE / 4)

/* The last block ends with the length of the message in bits, a 64-bit number. */
#define SHA1_LENGTH_WORD (SHA1_BLOCK_WORDS - 2)
#define SHA1_LENGTH_OFFSET (SHA1_LENGTH_WORD * 4)

/* The constants of the rounds. */
#define SHA1_K1 0x5a827999
#define SHA1_K2 0x6ed9eba1
#define SHA1_K3 0x8f1bbcdc
#define SHA1_K4 0xca62c1d6

#define SHA1_ROTL(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

/* Sets s to the index of the word of round t in w, a circular buffer, and from round 16 on makes the word. */
#define SHA1_SCHEDULE(w, t, s) \
	{ \
		s = t & 0xf; \
		if (t >= 16) { \
			unsigned int x = w[(s + 13) & 0xf] ^ w[(s + 8) & 0xf] ^ w[(s + 2) & 0xf] ^ w[s]; \
\
			w[s] = SHA1_ROTL(x, 1); \
		} \
	}

/* The end of a round, with the new value of a. */
#define SHA1_ROTATE(a, b, c, d, e, new_a) \
	{ \
		e = d; \
		d = c; \
		b = SHA1_ROTL(b, 30); \
		c = b; \
		b = a; \
		a = new_a; \
	}

/* Copies the last len bytes of a message to block and pads them to size bytes: 0x80, then zeros. */
#define SHA1_PAD(block, data, len, size) \
	{ \
		unsigned char *pad, *zeros; \
		int j; \
\
		for (i = 0; i < len; i++) \
			block[i] = data[i]; \
		pad = block + len; \
		*pad = 0x80; \
		if (size - 1 - len > 0) { /* redundant as written */ \
			zeros = pad + 1; \
			for (j = 0; j < size - 1 - len; j++) \
				zeros[j] = 0; \
		} \
	}

/* The digest and the blocks are big-endian. */
#define SHA1_GET_WORD(p) (((p)[0] << 24) | ((p)[1] << 16) | ((p)[2] << 8) | (p)[3])
#define SHA1_PUT_WORD(p, w) \
	{ \
		(p)[0] = (unsigned char)((w) >> 24); \
		(p)[1] = (unsigned char)((w) >> 16); \
		(p)[2] = (unsigned char)((w) >> 8); \
		(p)[3] = (unsigned char)(w); \
	}

static void dnas2_sha1_init(unsigned int *state)
{
	state[0] = 0x67452301;
	state[1] = 0xefcdab89;
	state[2] = 0x98badcfe;
	state[3] = 0x10325476;
	state[4] = 0xc3d2e1f0;
}

/* Adds a block to the state; its words are overwritten. */
static void dnas2_sha1_compress(unsigned int *w, unsigned int *state)
{
	unsigned int a, b, c, d, e, new_a;
	int t, s;

	a = state[0];
	b = state[1];
	c = state[2];
	d = state[3];
	e = state[4];

	for (t = 0; t < 20; t++) {
		SHA1_SCHEDULE(w, t, s);
		new_a = SHA1_ROTL(a, 5) + ((b & c) | (~b & d)) + e + w[s] + SHA1_K1;
		SHA1_ROTATE(a, b, c, d, e, new_a);
	}
	for (; t < 40; t++) {
		SHA1_SCHEDULE(w, t, s);
		new_a = SHA1_ROTL(a, 5) + (b ^ c ^ d) + e + w[s] + SHA1_K2;
		SHA1_ROTATE(a, b, c, d, e, new_a);
	}
	for (; t < 60; t++) {
		SHA1_SCHEDULE(w, t, s);
		new_a = SHA1_ROTL(a, 5) + ((b & (c | d)) | (c & d)) + e + w[s] + SHA1_K3;
		SHA1_ROTATE(a, b, c, d, e, new_a);
	}
	for (; t < 80; t++) {
		SHA1_SCHEDULE(w, t, s);
		new_a = SHA1_ROTL(a, 5) + (b ^ c ^ d) + e + w[s] + SHA1_K4;
		SHA1_ROTATE(a, b, c, d, e, new_a);
	}

	state[0] += a;
	state[1] += b;
	state[2] += c;
	state[3] += d;
	state[4] += e;
}

/* Makes the digest of the len bytes of data. */
void __sce_dnas2_symbol70055(unsigned char *data, int len, unsigned char *digest)
{
	unsigned int w[SHA1_BLOCK_WORDS];
	unsigned int state[SHA1_STATE_WORDS];
	unsigned char block[SHA1_BLOCK_SIZE];
	unsigned int bits = len << 3;
	unsigned char *p;
	int i, k;

	dnas2_sha1_init(state);

	while (len >= 48) { /* NOTE: bug: must be 56, a last block of 48 to 55 bytes gives a wrong digest */
		if (len < SHA1_BLOCK_SIZE) {
			p = block;
			SHA1_PAD(p, data, len, SHA1_BLOCK_SIZE);
		} else {
			p = data;
		}
		for (k = 0; k < SHA1_BLOCK_WORDS; k++)
			w[k] = SHA1_GET_WORD(p + 4 * k);
		dnas2_sha1_compress(w, state);
		len -= SHA1_BLOCK_SIZE;
		data += SHA1_BLOCK_SIZE;
	}

	if (len > 0) {
		p = block;
		SHA1_PAD(p, data, len, SHA1_LENGTH_OFFSET);
		for (k = 0; k < SHA1_LENGTH_WORD; k++)
			w[k] = SHA1_GET_WORD(p + 4 * k);
	} else {
		/* No data left: the padding starts here, or in the block before if len is negative. */
		w[0] = len ? 0 : 0x80000000;
		for (k = 1; k < SHA1_LENGTH_WORD; k++)
			w[k] = 0;
	}
	w[SHA1_LENGTH_WORD] = 0;
	w[SHA1_LENGTH_WORD + 1] = bits;
	dnas2_sha1_compress(w, state);

	for (k = 0; k < SHA1_STATE_WORDS; k++) {
		SHA1_PUT_WORD(digest, state[k]);
		digest += 4;
	}
}

/* Adds a part of a message, len bytes, to its digest, as flags say (SHA1_*). */
void __sce_dnas2_symbol70056(unsigned char *data, int len, unsigned char *digest, int total, int flags)
{
	unsigned int w[SHA1_BLOCK_WORDS];
	unsigned int state[SHA1_STATE_WORDS];
	unsigned char block[SHA1_BLOCK_SIZE];
	unsigned int bits = total << 3;
	unsigned char *p;
	int i, k;

	if (flags & SHA1_FIRST) {
		dnas2_sha1_init(state);
	} else {
		p = digest;
		for (k = 0; k < SHA1_STATE_WORDS; k++) {
			state[k] = SHA1_GET_WORD(p);
			p += 4;
		}
	}

	if (flags & SHA1_WHOLE_BLOCKS) {
		if (len % SHA1_BLOCK_SIZE > 0)
			return;
	}

	while (len >= 48) { /* NOTE: bug: must be 56, a last block of 48 to 55 bytes gives a wrong digest */
		if (len < SHA1_BLOCK_SIZE) {
			p = block;
			SHA1_PAD(p, data, len, SHA1_BLOCK_SIZE);
		} else {
			p = data;
		}
		for (k = 0; k < SHA1_BLOCK_WORDS; k++)
			w[k] = SHA1_GET_WORD(p + 4 * k);
		dnas2_sha1_compress(w, state);
		len -= SHA1_BLOCK_SIZE;
		data += SHA1_BLOCK_SIZE;
	}

	if (len > 0) {
		p = block;
		SHA1_PAD(p, data, len, SHA1_LENGTH_OFFSET);
		for (k = 0; k < SHA1_LENGTH_WORD; k++)
			w[k] = SHA1_GET_WORD(p + 4 * k);
	} else {
		/* No data left: the padding starts here, or in the block before if len is negative. */
		w[0] = len ? 0 : 0x80000000;
		for (k = 1; k < SHA1_LENGTH_WORD; k++)
			w[k] = 0;
	}

	if (flags & SHA1_LAST) {
		w[SHA1_LENGTH_WORD] = 0;
		w[SHA1_LENGTH_WORD + 1] = bits;
		dnas2_sha1_compress(w, state);
	}

	for (k = 0; k < SHA1_STATE_WORDS; k++) {
		SHA1_PUT_WORD(digest, state[k]);
		digest += 4;
	}
}
