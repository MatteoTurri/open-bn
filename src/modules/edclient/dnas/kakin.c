/*
 * The encryption of the saved ID (kakin.h). The encrypted data:
 *
 *   offset  bytes
 *        0      4  version: 00 01 00 00
 *        4     60  random
 *       64     32  head: the session key (16 random bytes) and a fixed check (16)
 *       96    816  body: 32 random bytes, the data (768) and a fixed check (16)
 *      912    112  random
 *
 * Head and body are encrypted with DES in CBC mode; a key is 16 bytes, the DES key and the initial vector. The key
 * of the head is fixed. The key of the body is made from the SHA-1 of a fixed salt, the caller's key and the session
 * key: the first four words of the digest, each one XORed with the fifth.
 *
 * The code runs inside self-modifying regions (dnas_prot.h) and overwrites some of its secrets with random bytes.
 */

#define SCE_DNAS2_SHIM __sce_dnas2_symbol70040 /* see dnas_prot.h */
#include "dnas/dnas_prot.h"
#include "dnas2m70_des.h"
#include "dnas2m70_rand.h"
#include "dnas2m70_sha1.h"
#include "kakin.h"

#define VERSION_SIZE 4
#define FORMAT_VERSION { 0, 1, 0, 0 }
#define PAD_SIZE 60
#define SESSION_SIZE 16
#define CHECK_SIZE 16
#define HEAD_SIZE (SESSION_SIZE + CHECK_SIZE)
#define NOISE_SIZE 32
#define BODY_SIZE (NOISE_SIZE + SCE_DNAS2_KAKIN_DATA_SIZE + CHECK_SIZE)

#define SALT_SIZE 64
#define USED_KEY_SIZE 24 /* the bytes of the caller's key that are used */
#define MESSAGE_SIZE (SALT_SIZE + USED_KEY_SIZE + SESSION_SIZE)

#define WORK_SIZE 1024 /* room for the message or the body */

#define KEY_SIZE (2 * DES_BLOCK_SIZE) /* a DES key and the initial vector */

static inline void randomize(void *buf, unsigned int size)
{
	unsigned char *p = buf;
	int i, n = size;

	for (i = 0; i < n; i++)
		p[i] = DNAS2_RAND_BYTE();
}

static inline void copy_bytes(void *dst, const void *src, int n)
{
	unsigned char *d = dst;
	const unsigned char *s = src;
	int i;

	for (i = 0; i < n; i++)
		d[i] = s[i];
}

/* Makes the key of the body from the session key, in its place. */
#define MAKE_BODY_KEY(session, salt, key, work, digest) \
	{ \
		p = work; \
		copy_bytes(p, salt, SALT_SIZE); \
		p += SALT_SIZE; \
		copy_bytes(p, key, USED_KEY_SIZE); \
		p += USED_KEY_SIZE; \
		copy_bytes(p, session, SESSION_SIZE); \
		__sce_dnas2_symbol70055(work, MESSAGE_SIZE, digest); \
		for (i = 0; i < 4; i++) \
			for (j = 0; j < 4; j++) \
				session[i * 4 + j] = digest[i * 4 + j] ^ digest[SHA1_DIGEST_SIZE - 4 + j]; \
	}

/* Encrypts data into cipher; returns 0. */
int sceDNAS2KakinEncrypt(const unsigned char *key, const void *data, void *cipher)
{
	unsigned char session[SESSION_SIZE];
	unsigned char work[WORK_SIZE];
	unsigned char digest[SHA1_DIGEST_SIZE];
	unsigned char version[VERSION_SIZE] = FORMAT_VERSION;
	unsigned char head_key[KEY_SIZE] = {
#include "../../../../assets/modules/edclient/dnas/kakin_head_key.inc"
	};
	unsigned char head_check[CHECK_SIZE] = {
#include "../../../../assets/modules/edclient/dnas/kakin_head_check.inc"
	};
	unsigned char body_check[CHECK_SIZE] = {
#include "../../../../assets/modules/edclient/dnas/kakin_body_check.inc"
	};
	unsigned char salt[SALT_SIZE] = {
#include "../../../../assets/modules/edclient/dnas/kakin_hash_salt.inc"
	};
	unsigned char *out;
	unsigned char *p;
	int i, j;

	SCE_DNAS_PROT_BEGIN();
	__sce_dnas2_symbol70054();
	randomize(cipher, SCE_DNAS2_KAKIN_CIPHER_SIZE);
	randomize(session, SESSION_SIZE);
	out = cipher;
	for (i = 0; i < VERSION_SIZE; i++)
		*out++ = version[i];
	randomize(out, PAD_SIZE);
	out += PAD_SIZE;
	SCE_DNAS_PROT_END();

	/* The head */
	SCE_DNAS_PROT_BEGIN();
	p = out;
	copy_bytes(p, session, SESSION_SIZE);
	p += SESSION_SIZE;
	copy_bytes(p, head_check, CHECK_SIZE);
	__sce_dnas2_symbol70058(out, head_key, out, head_key + DES_BLOCK_SIZE, HEAD_SIZE / DES_BLOCK_SIZE);
	out += HEAD_SIZE;
	/* HEAD_SIZE is twice the size of head_key: this also overwrites head_check, no longer used */
	randomize(head_key, HEAD_SIZE);

	MAKE_BODY_KEY(session, salt, key, work, digest);
	SCE_DNAS_PROT_END();

	/* The body */
	SCE_DNAS_PROT_BEGIN();
	randomize(out, NOISE_SIZE);
	p = out + NOISE_SIZE;
	copy_bytes(p, data, SCE_DNAS2_KAKIN_DATA_SIZE);
	p += SCE_DNAS2_KAKIN_DATA_SIZE;
	copy_bytes(p, body_check, CHECK_SIZE);
	__sce_dnas2_symbol70058(out, session, out, session + DES_BLOCK_SIZE, BODY_SIZE / DES_BLOCK_SIZE);
	randomize(session, SESSION_SIZE);
	SCE_DNAS_PROT_END();
	return 0;
}

/* Decrypts cipher into data; returns 0, or SCE_DNAS2_KAKIN_ERR_* with random bytes in data. */
int sceDNAS2KakinDecrypt(const unsigned char *key, const void *cipher, void *data)
{
	struct {
		unsigned char session[SESSION_SIZE];
		unsigned char check[CHECK_SIZE];
	} head;
	unsigned char digest[SHA1_DIGEST_SIZE];
	unsigned char work[WORK_SIZE];
	unsigned char version[VERSION_SIZE] = FORMAT_VERSION;
	unsigned char head_key[KEY_SIZE] = {
#include "../../../../assets/modules/edclient/dnas/kakin_head_key.inc"
	};
	unsigned char head_check[CHECK_SIZE] = {
#include "../../../../assets/modules/edclient/dnas/kakin_head_check.inc"
	};
	unsigned char body_check[CHECK_SIZE] = {
#include "../../../../assets/modules/edclient/dnas/kakin_body_check.inc"
	};
	unsigned char salt[SALT_SIZE] = {
#include "../../../../assets/modules/edclient/dnas/kakin_hash_salt.inc"
	};
	const unsigned char *in;
	unsigned char *p;
	int i, j, k;
	int ret;

	SCE_DNAS_PROT_BEGIN();
	__sce_dnas2_symbol70054();
	in = cipher;
	for (i = 0; i < VERSION_SIZE; i++)
		if (*in++ != version[i]) {
			ret = SCE_DNAS2_KAKIN_ERR_VERSION;
			goto error;
		}
	randomize(data, SCE_DNAS2_KAKIN_DATA_SIZE);
	randomize(&head, HEAD_SIZE);

	/* The head */
	in += PAD_SIZE;
	__sce_dnas2_symbol70057(in, head_key, (unsigned char *)&head, head_key + DES_BLOCK_SIZE,
	    HEAD_SIZE / DES_BLOCK_SIZE);
	randomize(head_key, sizeof(head_key));
	p = head.check;
	for (i = 0; i < CHECK_SIZE; i++)
		if (*p++ != head_check[i]) {
			ret = SCE_DNAS2_KAKIN_ERR_HEAD;
			goto error;
		}
	SCE_DNAS_PROT_END();

	SCE_DNAS_PROT_BEGIN();
	randomize(head.check, CHECK_SIZE);
	randomize(head_check, CHECK_SIZE);
	MAKE_BODY_KEY(head.session, salt, key, work, digest);
	SCE_DNAS_PROT_END();

	/* The body */
	SCE_DNAS_PROT_BEGIN();
	__sce_dnas2_symbol70057(in + HEAD_SIZE, head.session, work, head.session + DES_BLOCK_SIZE,
	    BODY_SIZE / DES_BLOCK_SIZE);
	randomize(&head, HEAD_SIZE);
	p = work + NOISE_SIZE + SCE_DNAS2_KAKIN_DATA_SIZE;
	for (i = 0; i < CHECK_SIZE; i++)
		if (*p++ != body_check[i]) {
			ret = SCE_DNAS2_KAKIN_ERR_BODY;
			goto error;
		}
	p = work + NOISE_SIZE;
	copy_bytes(data, p, SCE_DNAS2_KAKIN_DATA_SIZE);
	for (k = 0; k < sizeof(work); k++)
		work[k] = DNAS2_RAND_BYTE();
	SCE_DNAS_PROT_END();
	return 0;

error:
	SCE_DNAS_PROT_BEGIN();
	randomize(&head, HEAD_SIZE);
	randomize(data, SCE_DNAS2_KAKIN_DATA_SIZE);
	SCE_DNAS_PROT_END();
	return ret;
}
