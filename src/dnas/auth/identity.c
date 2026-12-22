/*
 * DNAS2 auth module (11) protected functions: identity block reader, key-slot
 * handling and PFS file helpers. Bodies run inside self-modifying regions
 * bounded by SCE_DNAS_PROT_BEGIN/END (dnas_prot.h).
 */
#define SCE_DNAS2_SHIM dnas2_auth_shim	/* module protection shim, see dnas_prot.h */
#include <fcntl.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>

#include "dnas/dnas_err.h"
#include "dnas/dnas_prot.h"
#include "lib/scepfsd.h"
#include "des.h"
#include "identity.h"
#include "slots.h"
#include "signed_msg.h"
#include "blocks.h"
#include "rand.h"
#include "rsa.h"

#include <string.h>

/*
 * Data assets. Offsets are stored DES-encrypted (one block) and decrypted with
 * dnas2_offset_key: the device offset to map, the offset in the map of the
 * encrypted pointer to the identity block, and the offsets in the key file of
 * the 128-byte record and of the 16-byte password.
 */
static unsigned char dnas2_enc_map_off[8] = {
#include "../../../assets/dnas/dnas2_auth_identity_enc_map_off.inc"
};

/* DES key and encrypted RSA public key of the key-file record. */
static unsigned char dnas2_rec_pubkey_key[8] = {
#include "../../../assets/dnas/dnas2_auth_identity_rec_pubkey_key.inc"
};

static unsigned char dnas2_rec_pubkey[162] = {
#include "../../../assets/dnas/dnas2_auth_identity_rec_pubkey.inc"
};

/* Tag at the end of the identity, after the random key. */
static unsigned char dnas2_id_tag[8] = {
#include "../../../assets/dnas/dnas2_auth_identity_id_tag.inc"
};

/* Source and DES key of the key and IV that encrypt the last 24 bytes of the identity. */
static unsigned char dnas2_sig_key_src[16] = {
#include "../../../assets/dnas/dnas2_auth_identity_sig_key_src.inc"
};

static unsigned char dnas2_sig_key_mask[8] = {
#include "../../../assets/dnas/dnas2_auth_identity_sig_key_mask.inc"
};

/*
 * 1 between dnas2_auth_open and dnas2_auth_close. The functions on the identity and the registration return
 * SCE_DNAS2_ERR_NOT_INIT when it is 0.
 */
int dnas2_auth_opened = 0;

/* Two DES keys: the first, encrypted with the second, decrypts the pointer to
 * the identity block. */
static const unsigned char dnas2_ptr_keys[16] = {
#include "../../../assets/dnas/dnas2_auth_identity_ptr_keys.inc"
};

/* file-local functions defined below */
static int dnas2_decrypt_offset(void *enc, unsigned int *out);
static int dnas2_auth_keyfile_read(unsigned char *out, unsigned int outlen, unsigned int n, int off);
static int dnas2_auth_keyfile_write(unsigned char *in, unsigned int inlen, unsigned int n, int off);
static int dnas2_auth_data_dir_name(void *buf);
static int dnas2_auth_mem_device_name(void *buf);
static int dnas2_auth_exists(const char *name);
static int dnas2_auth_write_file(const char *name, void *buf, int len);
static int dnas2_auth_read_file(const char *name, char *buf, unsigned int maxlen, int *outlen);
static int dnas2_auth_remove(const char *name);
static int dnas2_auth_mkdir(const char *name);
static int dnas2_auth_rmdir_all(const char *name);
static int dnas2_auth_read_id_block(void *arg);
static int dnas2_memcmp(const unsigned char *a, const unsigned char *b, unsigned int n);
static unsigned char dnas2_enc_rec_off[8] = {
#include "../../../assets/dnas/dnas2_auth_identity_enc_rec_off.inc"
};

static int dnas2_auth_flag_file_name(void *buf);

static unsigned char dnas2_enc_slot_off[8] = {
#include "../../../assets/dnas/dnas2_auth_identity_enc_slot_off.inc"
};

static int dnas2_auth_decrypt_name(void *enc, void *buf, int n);

static int dnas2_auth_tdes_decrypt(void *in, void *out, unsigned int count);

/* 512-byte work buffer, aligned for PFS I/O. */
static unsigned char dnas2_auth_buf512[512] __attribute__((aligned(64)));

static int dnas2_auth_tdes_encrypt(void *in, void *out, unsigned int count);

/* Source and DES key of the three keys and IV of the key-file cipher. */
static unsigned char dnas2_tdes_key_src[32] = {
#include "../../../assets/dnas/dnas2_auth_identity_tdes_key_src.inc"
};
static unsigned char dnas2_tdes_key_mask[8] = {
#include "../../../assets/dnas/dnas2_auth_identity_tdes_key_mask.inc"
};

/* Overwrite the n bytes at p with random bytes. */
#define DNAS2_P1_WIPE(p, n)						\
	do {								\
		unsigned char *_w = (unsigned char *)(p);		\
		unsigned int _i;					\
		for (_i = 0; _i < (n); _i++)				\
			_w[_i] = (unsigned char)((double)rand() *		\
				 (1.0 / 2147483648.0) * 256.0);		\
	} while (0)

/* data and helpers of dnas2_auth_make_identity */
static unsigned char dnas2_enc_ptr_off[8] = {
#include "../../../assets/dnas/dnas2_auth_identity_enc_ptr_off.inc"
};

static __inline__ unsigned char *dnas2_cp(unsigned char *d, const unsigned char *s, unsigned int n)
{
	unsigned int j;

	for (j = 0; j < n; j++)
		d[j] = s[j];
	return d + n;
}

static unsigned char dnas2_offset_key[8] = {
#include "../../../assets/dnas/dnas2_auth_identity_offset_key.inc"
};

/* Opens the module: checks the 64 KB auth block, seeds rand(). Returns 0, also if open, or SCE_DNAS_ERR_ID_MEDIUM. */
int dnas2_auth_open(unsigned char *blk)
{
	int r;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_opened == 0) {
		r = dnas2_auth_block_check(blk);
		if (r != 1) {
			r = SCE_DNAS_ERR_ID_MEDIUM;
		} else {
			dnas2_auth_rand_seed();
			dnas2_auth_opened = r;
			r = 0;
		}
	} else {
		r = 0;
	}
	SCE_DNAS_PROT_END();
	return r;
}

/* Closes the module; returns 0. */
int dnas2_auth_close(void)
{
	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_opened == 1)
		dnas2_auth_opened = 0;
	SCE_DNAS_PROT_END();
	return 0;
}

/*
 * Makes in out the 256-byte identity of the console and its medium, encrypted. Maps /dev/mem, follows the encrypted
 * pointer to the identity block and decodes slots 2 and 3; the other two parts come from slots 4 and 5, after a wait
 * on the status byte, or, if the class of the auth block is 1, from the auth block itself. The parts are encrypted
 * with a random key, which goes at the end with dnas2_id_tag, encrypted with a fixed key.
 * Returns 256, SCE_DNAS2_ERR_NOT_INIT, or SCE_DNAS_ERR_ID_FAILED, SCE_DNAS_ERR_ID_BLOCK or SCE_DNAS_ERR_ID_MEDIUM.
 */
int dnas2_auth_make_identity(void *arg, unsigned char *out)
{
	int r;
	unsigned char part1[40];
	unsigned char part2[56];
	unsigned char part3[32];
	unsigned char part4[40];
	unsigned char skey[16];
	unsigned char path[16];
	unsigned char key[16];
	unsigned char ptrKey[16];
	unsigned char ptrBuf[16];
	unsigned char flag;
	int off1;
	int off2;
	unsigned char *status;
	int fd;
	unsigned char *map;
	int i, t;
	unsigned int z, m, n;
	unsigned char *p, *ptrKeys, *encPtr, *tail, *sig, *ptr;
	const unsigned char *keySrc, *tag;
	unsigned int off;

	fd = -1;
	map = 0;
	flag = 0;
	keySrc = dnas2_ptr_keys;
	memcpy(key, keySrc, 16);
	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_opened != 1) {
		r = SCE_DNAS2_ERR_NOT_INIT;
	} else if (dnas2_decrypt_offset(&dnas2_enc_map_off, &off1) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else if (dnas2_decrypt_offset(dnas2_enc_ptr_off, &off2) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else if (dnas2_auth_block_class(arg, &flag) < 0) {
		r = SCE_DNAS_ERR_ID_MEDIUM;
	} else if (flag >= 2) {
		r = SCE_DNAS_ERR_ID_MEDIUM;
	} else if (dnas2_auth_mem_device_name(path) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else if ((fd = open((const char *)path, O_RDWR)) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else if ((map = (unsigned char *)mmap(0, 0x200000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, off1)) == 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else {
		ptrKeys = key;
		encPtr = map + off2;
		if (dnas2_auth_des_ecb_encrypt(ptrKeys, key + 8, ptrKey, 1) < 0) {
			r = SCE_DNAS_ERR_ID_FAILED;
		} else if (dnas2_auth_des_ecb_decrypt(encPtr, ptrKey, ptrBuf, 1) < 0) {
			r = SCE_DNAS_ERR_ID_FAILED;
		} else {
			off = *(unsigned int *)ptrBuf ^ *(unsigned int *)(ptrBuf + 4);
			for (i = 0; i < 16; i++)
				ptrKeys[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
			i = 0;
			ptr = map + off;
			for (; i < 8; i++)
				ptrKey[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
			for (i = 0; i < 8; i++)
				ptrBuf[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
			if (dnas2_auth_decode_slot2(part1, ptr, 256, 16384) < 0
			    || dnas2_auth_decode_slot3(part2, ptr, 256, 16384) < 0) {
				r = SCE_DNAS_ERR_ID_FAILED;
				goto done;
			}
			if (flag == 0) {
				if (dnas2_auth_slot_status_ptr(&status, ptr, 256, 16384) < 0) {
					r = SCE_DNAS_ERR_ID_FAILED;
					goto done;
				}
				status[0] = (unsigned char)((status[0] & 0xf0) + 3);
				n = 0;
				do {
					if ((status[0] & 3) != 3)
						break;
					n++;
					sleep(1);
				} while (n < 21);
				if (status[0] & 4) {
					r = SCE_DNAS_ERR_ID_BLOCK;
					goto done;
				}
				if (dnas2_auth_decode_slot4(part3, ptr, 256, 16384) < 0) {
					r = SCE_DNAS_ERR_ID_BLOCK;
					goto done;
				}
				if (dnas2_auth_decode_slot5(part4, ptr, 256, 16384) < 0) {
					r = SCE_DNAS_ERR_ID_BLOCK;
					goto done;
				}
			}
			if (munmap(map, 0x200000) < 0) {
				r = SCE_DNAS_ERR_ID_FAILED;
				goto done;
			}
			map = 0;
			if (close(fd) < 0) {
				r = SCE_DNAS_ERR_ID_FAILED;
				goto done;
			}
			fd = -1;
			if (flag == 1 && dnas2_auth_block_ids(arg, part3, part4) < 0) {
				r = SCE_DNAS_ERR_ID_MEDIUM;
				goto done;
			}
			z = 0;
			for (; z < 256; z++)
				out[z] = 0;
			dnas2_cp(out, part3, 32);
			p = dnas2_cp(out + 32, part1, 40);
			p = dnas2_cp(p, part2, 56);
			dnas2_cp(p, part4, 40);
			tail = out + 232;
			sig = out + 240;
			for (i = 0; i < 16; i++)
				tail[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
			p = tail + 16;
			tag = dnas2_id_tag;
			for (t = 0; t < 8; t++)
				p[t] = tag[t];
			if (dnas2_auth_des_cbc_encrypt(out, tail, out, sig, 29) < 0) {
				r = SCE_DNAS_ERR_ID_FAILED;
			} else if (dnas2_auth_des_ecb_encrypt(&dnas2_sig_key_src, &dnas2_sig_key_mask, skey, 2) < 0) {
				r = SCE_DNAS_ERR_ID_FAILED;
			} else {
				r = (dnas2_auth_des_cbc_encrypt(tail, skey, tail, skey + 8, 3) < 0)
				    ? SCE_DNAS_ERR_ID_FAILED
				    : 256;
			}
		}
	}
done:
	if (map != 0)
		munmap(map, 0x200000);
	if (fd >= 0)
		close(fd);
	for (m = 0; m < 32; m++)
		part3[m] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 40; m++)
		part1[m] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 56; m++)
		part2[m] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 40; m++)
		part4[m] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 16; m++)
		skey[m] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 16; m++)
		path[m] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	off1 = 0;
	off2 = 0;
	SCE_DNAS_PROT_END();
	return r;
}

/* dnas2_auth_make_answer for an open module: returns 0, SCE_DNAS2_ERR_NOT_INIT or SCE_DNAS_ERR_ID_FAILED. */
int dnas2_auth_answer_challenge(void *blk, void *src, void *ctx, void *out, void *out16)
{
	int r, ret;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_opened != 1) {
		r = SCE_DNAS2_ERR_NOT_INIT;
	} else {
		ret = dnas2_auth_make_answer(blk, src, ctx, out, out16);
		r = (ret >= 0) ? 0 : SCE_DNAS_ERR_ID_FAILED;
	}
	SCE_DNAS_PROT_END();
	return r;
}

/*
 * Copies to out the first 4 bytes of the decrypted key-file record; returns 4, SCE_DNAS2_ERR_NOT_INIT or
 * SCE_DNAS_ERR_ID_FAILED.
 */
int dnas2_auth_read_record_id(unsigned char *out)
{
	int r;
	unsigned char k1[128];
	unsigned char k2[128];
	unsigned char pubkey[176];
	int handle;
	int len;
	unsigned int i, m;
	unsigned char *t, *d;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_opened != 1) {
		r = SCE_DNAS2_ERR_NOT_INIT;
	} else if (dnas2_decrypt_offset(dnas2_enc_rec_off, &handle) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else {
		d = pubkey;
		t = dnas2_rec_pubkey;
		for (i = 0; i < 162; i++)
			d[i] = t[i];
		if (dnas2_auth_des_ecb_decrypt(pubkey, dnas2_rec_pubkey_key, pubkey, 6) < 0
		    || dnas2_auth_keyfile_read(k1, 128, 512, handle) < 0
		    || dnas2_auth_rsa_public_decrypt(k1, 128, pubkey, 162, k2, 128, &len) < 0) {
			r = SCE_DNAS_ERR_ID_FAILED;
		} else {
			d = out;
			t = k2;
			for (i = 0; i < 4; i++)
				d[i] = t[i];
			r = 4;
		}
	}
	for (m = 0; m < 128; m++)
		k1[m] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 128; m++)
		k2[m] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 162; m++)
		pubkey[m] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	handle = 0;
	SCE_DNAS_PROT_END();
	return r;
}

/* Reads the 16-byte password from the key file; returns 16, SCE_DNAS2_ERR_NOT_INIT or SCE_DNAS_ERR_ID_FAILED. */
int dnas2_auth_read_password(void *password)
{
	int r, ret, h;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_opened != 1) {
		r = SCE_DNAS2_ERR_NOT_INIT;
	} else if (dnas2_decrypt_offset(dnas2_enc_slot_off, &h) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else {
		ret = dnas2_auth_keyfile_read(password, 16, 512, h);
		r = (ret < 0) ? SCE_DNAS_ERR_ID_FAILED : 16;
	}
	h = 0;
	SCE_DNAS_PROT_END();
	return r;
}

/* Writes the 16-byte password to the key file; returns 16, SCE_DNAS2_ERR_NOT_INIT or SCE_DNAS_ERR_ID_FAILED. */
int dnas2_auth_write_password(void *password)
{
	int r, ret, h;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_opened != 1) {
		r = SCE_DNAS2_ERR_NOT_INIT;
	} else if (dnas2_decrypt_offset(dnas2_enc_slot_off, &h) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else {
		ret = dnas2_auth_keyfile_write(password, 16, 512, h);
		r = (ret < 0) ? SCE_DNAS_ERR_ID_FAILED : 16;
	}
	h = 0;
	SCE_DNAS_PROT_END();
	return r;
}

/*
 * 1 if the flag file exists, that is, a registration was saved; 0 if not, or SCE_DNAS2_ERR_NOT_INIT or
 * SCE_DNAS_ERR_ID_FAILED.
 */
int dnas2_auth_has_access_flag(void)
{
	int invalid = -1;
	int r, ret;
	unsigned int i;
	unsigned char buf[32];
	unsigned char *d;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_opened != 1) {
		r = SCE_DNAS2_ERR_NOT_INIT;
	} else if (dnas2_auth_flag_file_name(buf) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else {
		ret = dnas2_auth_exists(buf);
		r = (ret > invalid) ? ret : SCE_DNAS_ERR_ID_FAILED;
	}
	d = buf;
	for (i = 0; i < 24; i++)
		d[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/*
 * Removes the flag file, overwrites record and password with random bytes; returns 0, SCE_DNAS2_ERR_NOT_INIT or
 * SCE_DNAS_ERR_ID_FAILED.
 */
int dnas2_auth_erase_registration(void)
{
	unsigned char *p, *q;
	int r;
	unsigned char desc[32];
	int h1, h2;
	int i;
	unsigned int m;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_opened != 1) {
		r = SCE_DNAS2_ERR_NOT_INIT;
	} else if (dnas2_decrypt_offset(dnas2_enc_rec_off, &h1) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else if (dnas2_decrypt_offset(dnas2_enc_slot_off, &h2) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else if (dnas2_auth_flag_file_name(desc) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else {
		r = dnas2_auth_remove(desc);
		p = dnas2_auth_buf512;
		for (i = 0; i < 512; i++)
			p[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
		q = dnas2_auth_buf512;
		dnas2_auth_keyfile_write(q, 512, 512, h1);
		for (i = 0; i < 512; i++)
			q[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
		dnas2_auth_keyfile_write(q, 512, 512, h2);
		for (i = 0; i < 512; i++)
			q[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
		if (r < 0)
			r = SCE_DNAS_ERR_ID_FAILED;
		else
			r = 0;
	}
	for (m = 0; m < 24; m++)
		desc[m] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	h1 = 0;
	h2 = 0;
	SCE_DNAS_PROT_END();
	return r;
}

/* Writes the 128-byte record to the key file; returns 128, SCE_DNAS2_ERR_NOT_INIT or SCE_DNAS_ERR_ID_FAILED. */
static int dnas2_auth_write_record(void *p)
{
	int r, ret, h;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_opened != 1) {
		r = SCE_DNAS2_ERR_NOT_INIT;
	} else if (dnas2_decrypt_offset(dnas2_enc_rec_off, &h) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else {
		ret = dnas2_auth_keyfile_write(p, 128, 512, h);
		r = (ret < 0) ? SCE_DNAS_ERR_ID_FAILED : 128;
	}
	h = 0;
	SCE_DNAS_PROT_END();
	return r;
}

/* Creates the empty flag file; returns 0 or -1. */
static int dnas2_auth_create_flag_file(void)
{
	unsigned char buf[32];
	unsigned char *w;
	unsigned int i;
	int r;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_flag_file_name(buf) < 0)
		r = -1;
	else
		r = dnas2_auth_write_file(buf, 0, 0);
	w = buf;
	for (i = 0; i < 24; i++)
		w[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/*
 * Saves the record and the password and creates the flag file; returns 144, SCE_DNAS2_ERR_NOT_INIT or
 * SCE_DNAS_ERR_ID_FAILED.
 */
int dnas2_auth_save_registration(void *rec, void *password)
{
	int r, ret;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_opened != 1) {
		r = SCE_DNAS2_ERR_NOT_INIT;
	} else if (dnas2_auth_write_record(rec) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else if (dnas2_auth_write_password(password) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else {
		ret = dnas2_auth_create_flag_file();
		r = (ret < 0) ? SCE_DNAS_ERR_ID_FAILED : 144;
	}
	SCE_DNAS_PROT_END();
	return r;
}

/* Decodes slot 2 of the identity block, as dnas2_auth_make_identity does, into arg (40 bytes); returns 0 or -1. */
static int dnas2_auth_read_id_block(void *arg)
{
	int r;
	unsigned char path[16];
	unsigned char key[16];
	unsigned char mkey[16];
	unsigned char moff[16];
	int off1;
	int off2;
	int fd;
	unsigned char *map;
	int i;
	unsigned int z;
	unsigned int off;
	unsigned char *kb, *mp, *ptr;
	const unsigned char *kp;

	fd = -1;
	map = 0;
	kp = dnas2_ptr_keys;
	memcpy(key, kp, 16);
	SCE_DNAS_PROT_BEGIN();
	if (dnas2_decrypt_offset(&dnas2_enc_map_off, &off1) < 0) {
		r = -1;
	} else if (dnas2_decrypt_offset(dnas2_enc_ptr_off, &off2) < 0) {
		r = -1;
	} else if (dnas2_auth_mem_device_name(path) < 0) {
		r = -1;
	} else if ((fd = open((const char *)path, O_RDWR)) < 0) {
		r = -1;
	} else if ((map = (unsigned char *)mmap(0, 0x200000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, off1)) == 0) {
		r = -1;
	} else {
		kb = key;
		mp = map + off2;
		if (dnas2_auth_des_ecb_encrypt(kb, key + 8, mkey, 1) < 0) {
			r = -1;
		} else if (dnas2_auth_des_ecb_decrypt(mp, mkey, moff, 1) < 0) {
			r = -1;
		} else {
			off = *(unsigned int *)moff ^ *(unsigned int *)(moff + 4);
			for (i = 0; i < 16; i++)
				kb[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
			i = 0;
			ptr = map + off;
			for (; i < 8; i++)
				mkey[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
			for (i = 0; i < 8; i++)
				moff[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
			if (dnas2_auth_decode_slot2(arg, ptr, 256, 16384) < 0) {
				r = -1;
			} else if (munmap(map, 0x200000) < 0) {
				r = -1;
			} else {
				map = 0;
				if (close(fd) < 0) {
					r = -1;
				} else {
					fd = -1;
					r = 0;
				}
			}
		}
	}
	for (z = 0; z < 16; z++)
		path[z] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	if (map != 0)
		munmap(map, 0x200000);
	if (fd >= 0)
		close(fd);
	off1 = 0;
	off2 = 0;
	SCE_DNAS_PROT_END();
	return r;
}

/*
 * 1 if the decrypted key-file record was made for this console, 0 if not, or SCE_DNAS2_ERR_NOT_INIT or
 * SCE_DNAS_ERR_ID_FAILED.
 */
int dnas2_auth_check_record(void)
{
	int r;
	unsigned char desc[48];
	unsigned char data[144];
	unsigned char sig[128];
	unsigned char pubkey[176];
	int handle;
	int len;
	unsigned int i, m;
	unsigned char *t, *d;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_opened != 1) {
		r = SCE_DNAS2_ERR_NOT_INIT;
	} else if (dnas2_decrypt_offset(dnas2_enc_rec_off, &handle) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else {
		d = pubkey;
		t = dnas2_rec_pubkey;
		for (i = 0; i < 162; i++)
			d[i] = t[i];
		if (dnas2_auth_des_ecb_decrypt(pubkey, dnas2_rec_pubkey_key, pubkey, 6) < 0)
			r = SCE_DNAS_ERR_ID_FAILED;
		else if (dnas2_auth_read_id_block(desc) < 0)
			r = SCE_DNAS_ERR_ID_FAILED;
		else if (dnas2_auth_keyfile_read(data, 128, 512, handle) < 0)
			r = SCE_DNAS_ERR_ID_FAILED;
		else if (dnas2_auth_rsa_public_decrypt(data, 128, pubkey, 162, sig, 128, &len) < 0)
			r = SCE_DNAS_ERR_ID_FAILED;
		else
			r = dnas2_memcmp(desc + 24, sig + 28, 16) == 0;
	}
	handle = 0;
	for (m = 0; m < 40; m++)
		desc[m] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 128; m++)
		data[m] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 128; m++)
		sig[m] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 162; m++)
		pubkey[m] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/* Writes the file name of the data directory, creating the directory if needed; returns 0 or -1. */
int dnas2_auth_write_data_file(const char *name, void *buf, int len)
{
	int r;
	unsigned char desc[16];
	unsigned char blk[464];
	unsigned int i;
	unsigned char *w1, *w2;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_data_dir_name(desc) < 0 || (unsigned int)(r = dnas2_auth_exists(desc)) > 1
	    || (r == 0 && dnas2_auth_mkdir(desc) < 0)) {
		r = -1;
	} else {
		strcpy(blk, desc);
		strcat(blk, name);
		r = dnas2_auth_write_file(blk, buf, len);
	}
	w1 = blk;
	for (i = 0; i < 280; i++)
		w1[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	w2 = desc;
	for (i = 0; i < 16; i++)
		w2[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/* Reads the file name of the data directory, at most maxlen bytes, into buf; returns 0 or -1. */
int dnas2_auth_read_data_file(const char *name, char *buf, unsigned int maxlen, int *outlen)
{
	int r;
	unsigned char desc[16];
	unsigned char blk[464];
	unsigned int i;
	unsigned char *w1, *w2;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_data_dir_name(desc) < 0 || dnas2_auth_exists(desc) != 1) {
		r = -1;
	} else {
		strcpy(blk, desc);
		strcat(blk, name);
		r = dnas2_auth_read_file(blk, buf, maxlen, outlen);
	}
	w1 = blk;
	for (i = 0; i < 280; i++)
		w1[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	w2 = desc;
	for (i = 0; i < 16; i++)
		w2[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/* Removes the files of the data directory; returns 1, 0 if there is no directory, or -1. */
int dnas2_auth_erase_data_files(void)
{
	int r, ret;
	unsigned int i;
	unsigned char buf[16];
	unsigned char *w;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_data_dir_name(buf) < 0) {
		r = -1;
	} else {
		r = dnas2_auth_exists(buf);
		if ((unsigned int)r >= 2) {
			r = -1;
		} else if (r == 1) {
			ret = dnas2_auth_rmdir_all(buf);
			if (ret < 0)
				r = -1;
		}
	}
	w = buf;
	for (i = 0; i < 16; i++)
		w[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/* ------------------------------------------------------------------ *
 * File-local helpers.
 * ------------------------------------------------------------------ */

/* DES-decrypts the n blocks of the encrypted name enc into buf with the fixed name key. */
static int dnas2_auth_decrypt_name(void *enc, void *buf, int n)
{
	char key[8] = {
#include "../../../assets/dnas/dnas2_auth_identity_name_key.inc"
	};

	return dnas2_auth_des_ecb_decrypt(enc, key, buf, n);
}

/* Decrypts the PFS device that the partition is mounted on ("pfs0:", one block) into buf. */
static int dnas2_auth_mount_device(void *buf)
{
	char enc[8] = {
#include "../../../assets/dnas/dnas2_auth_identity_enc_mount_device.inc"
	};
	int r;

	SCE_DNAS_PROT_BEGIN();
	r = dnas2_auth_decrypt_name(enc, buf, 1);
	SCE_DNAS_PROT_END();
	return r;
}

/* Decrypts the name of the flag file ("/etc/access_flag25", three blocks) into buf. */
static int dnas2_auth_flag_file_name(void *buf)
{
	char enc[24] = {
#include "../../../assets/dnas/dnas2_auth_identity_enc_flag_file_name.inc"
	};
	int r;

	SCE_DNAS_PROT_BEGIN();
	r = dnas2_auth_decrypt_name(enc, buf, 3);
	SCE_DNAS_PROT_END();
	return r;
}

/* Decrypts the HDD partition ("hdd0:__net", two blocks) into buf: mounted on the PFS
 * device and opened as the key file. */
static int dnas2_auth_partition_name(void *buf)
{
	char enc[16] = {
#include "../../../assets/dnas/dnas2_auth_identity_enc_partition_name.inc"
	};
	int r;

	SCE_DNAS_PROT_BEGIN();
	r = dnas2_auth_decrypt_name(enc, buf, 2);
	SCE_DNAS_PROT_END();
	return r;
}

/* Decrypts the data directory ("/drdata/", two blocks) into buf. */
static int dnas2_auth_data_dir_name(void *buf)
{
	char enc[16] = {
#include "../../../assets/dnas/dnas2_auth_identity_enc_data_dir_name.inc"
	};
	int r;

	SCE_DNAS_PROT_BEGIN();
	r = dnas2_auth_decrypt_name(enc, buf, 2);
	SCE_DNAS_PROT_END();
	return r;
}

/* Decrypts the memory device ("/dev/mem", two blocks) into buf: mapped to read the
 * identity block. */
static int dnas2_auth_mem_device_name(void *buf)
{
	char enc[16] = {
#include "../../../assets/dnas/dnas2_auth_identity_enc_mem_device_name.inc"
	};
	int r;

	SCE_DNAS_PROT_BEGIN();
	r = dnas2_auth_decrypt_name(enc, buf, 2);
	SCE_DNAS_PROT_END();
	return r;
}

/* Opens the partition, seeks to off and reads n bytes;
 * then overwrites the name with random bytes. */
static int dnas2_auth_pfs_read(int off, void *dst, int n)
{
	char path[16];
	unsigned char *w;
	unsigned int i;
	int fd = -1;
	int r;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_partition_name(path) < 0) {
		r = -1;
	} else if ((fd = scepfsOpen(path, 1)) < 0) {
		r = -1;
	} else if (scepfsLseek(fd, off, 0) < 0) {
		r = -1;
	} else if (n != scepfsRead(fd, dst, n)) {
		r = -1;
	} else if (scepfsClose(fd) < 0) {
		r = -1;
	} else {
		fd = -1;
		r = n;
	}
	if (fd >= 0)
		scepfsClose(fd);
	w = (unsigned char *)path;
	for (i = 0; i < 16; i++)
		w[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/* Like dnas2_auth_pfs_read, but opens in mode 3 and writes. */
static int dnas2_auth_pfs_write(int off, const void *src, int n)
{
	char path[16];
	unsigned char *w;
	unsigned int i;
	int fd = -1;
	int r;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_partition_name(path) < 0) {
		r = -1;
	} else if ((fd = scepfsOpen(path, 3)) < 0) {
		r = -1;
	} else if (scepfsLseek(fd, off, 0) < 0) {
		r = -1;
	} else if (n != scepfsWrite(fd, src, n)) {
		r = -1;
	} else if (scepfsClose(fd) < 0) {
		r = -1;
	} else {
		fd = -1;
		r = n;
	}
	if (fd >= 0)
		scepfsClose(fd);
	w = (unsigned char *)path;
	for (i = 0; i < 16; i++)
		w[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/* Triple-DES-CBC encryption of count blocks: decrypts the three keys and the
 * IV into a 32-byte buffer, encrypts, then overwrites the buffer with random bytes. */
static int dnas2_auth_tdes_encrypt(void *in, void *out, unsigned int count)
{
	unsigned char buf[32];
	int r;
	int ret;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_des_ecb_encrypt(dnas2_tdes_key_src, dnas2_tdes_key_mask, buf, 4) < 0) {
		r = -1;
	} else {
		ret = dnas2_auth_tdes_cbc_encrypt(in, buf, buf + 8, buf + 16, out, buf + 24, count);
		r = (ret >= 0) ? 0 : -1;
	}
	DNAS2_P1_WIPE(buf, 32);
	SCE_DNAS_PROT_END();
	return r;
}

/* As dnas2_auth_tdes_encrypt, decrypting. */
static int dnas2_auth_tdes_decrypt(void *in, void *out, unsigned int count)
{
	unsigned char buf[32];
	int r;
	int ret;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_des_ecb_encrypt(dnas2_tdes_key_src, dnas2_tdes_key_mask, buf, 4) < 0) {
		r = -1;
	} else {
		ret = dnas2_auth_tdes_cbc_decrypt2(in, buf, buf + 8, buf + 16, out, buf + 24, count);
		r = (ret >= 0) ? 0 : -1;
	}
	DNAS2_P1_WIPE(buf, 32);
	SCE_DNAS_PROT_END();
	return r;
}

/* Reads n encrypted bytes at offset off of the file into the work buffer,
 * unpack them into a variable-length stack array, copies outlen bytes out and
 * overwrite both the array and the work buffer. */
static int dnas2_auth_keyfile_read(unsigned char *out, unsigned int outlen, unsigned int n, int off)
{
	unsigned char tmp[n];
	int r;
	unsigned int j;
	int i;
	unsigned char *q;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_pfs_read(off, dnas2_auth_buf512, n) < 0) {
		r = -1;
	} else if (dnas2_auth_tdes_decrypt(dnas2_auth_buf512, tmp, n >> 3) < 0) {
		r = -1;
	} else {
		for (j = 0; j < outlen; j++)
			out[j] = tmp[j];
		r = outlen;
	}
	for (i = 0; i < n; i++)
		tmp[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	q = dnas2_auth_buf512;
	for (i = 0; i < 512; i++)
		q[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/* Inverse of dnas2_auth_keyfile_read: copies inlen bytes into the array, packs them
 * into the work buffer and writes it to the file at offset off. */
static int dnas2_auth_keyfile_write(unsigned char *in, unsigned int inlen, unsigned int n, int off)
{
	unsigned char tmp[n];
	unsigned char *q;
	unsigned int j;
	int i;
	int r, ret;

	SCE_DNAS_PROT_BEGIN();
	q = dnas2_auth_buf512;
	for (j = 0; j < inlen; j++)
		tmp[j] = in[j];
	if (dnas2_auth_tdes_encrypt(tmp, q, n >> 3) < 0) {
		r = -1;
	} else {
		ret = dnas2_auth_pfs_write(off, q, n);
		if (ret < 0)
			r = -1;
		else
			r = inlen;
	}
	for (i = 0; i < n; i++)
		tmp[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	for (i = 0; i < 512; i++)
		q[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/* Decrypts the device name (in place) and the mount point,
 * then tries the mount up to 10 times incrementing dev[3]; finally
 * overwrite the name with random bytes. */
static int dnas2_auth_mount(unsigned char *dev)
{
	unsigned char path[16];
	unsigned char *w;
	unsigned int i;
	unsigned int t;
	int r;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_mount_device(dev) < 0) {
		r = -1;
	} else if (dnas2_auth_partition_name(path) < 0) {
		r = -1;
	} else {
		for (t = 0; t < 10; t++) {
			if (scepfsMount(dev, path, 2, 0, 0) >= 0)
				break;
			if (t == 9) {
				r = -1;
				goto out;
			}
			dev[3]++;
		}
		r = 0;
	}
out:
	w = path;
	for (i = 0; i < 16; i++)
		w[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/* Mounts and stats <mount><name>: 1 if it exists, 0 if not, -1 if mount or umount fail. */
static int dnas2_auth_exists(const char *name)
{
	iox_stat_t st;
	char path[16];
	char full[1200];
	char *w;
	char *q;
	unsigned int i;
	int r;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_mount((unsigned char *)path) < 0) {
		r = -1;
	} else {
		strcpy(full, path);
		strcat(full, name);
		if (scepfsGetstat(full, &st) < 0)
			r = (scepfsUmount(path) >= 0) ? 0 : -1;
		else
			r = (scepfsUmount(path) < 0) ? -1 : 1;
	}
	w = path;
	for (i = 0; i < 8; i++)
		w[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	q = full;
	for (i = 0; i < 1024; i++)
		q[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/* Mounts, creates or truncates <mount><name> (mode 0777) and writes len bytes. */
static int dnas2_auth_write_file(const char *name, void *buf, int len)
{
	char path[16];
	char full[1200];
	char *w;
	char *q;
	unsigned int i;
	int r, fd;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_mount((unsigned char *)path) < 0) {
		r = -1;
		goto wipe;
	}
	strcpy(full, path);
	strcat(full, name);
	fd = scepfsOpen(full, 1539, 511);
	if (fd < 0) {
		r = -1;
		goto umount;
	}
	if (len != 0) {
		if (len != scepfsWrite(fd, buf, len)) {
			r = -1;
			goto closeit;
		}
	}
	if (scepfsClose(fd) < 0) {
		r = -1;
		goto umount;
	}
	fd = -1;
	r = (scepfsUmount(path) >= 0) ? 0 : -1;
	goto wipe;
closeit:
	scepfsClose(fd);
umount:
	scepfsUmount(path);
wipe:
	w = path;
	for (i = 0; i < 8; i++)
		w[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	q = full;
	for (i = 0; i < 1024; i++)
		q[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/* Mounts, opens <mount><name>, sizes it with lseek(END), reads it all into buf
 * and unmounts. On any error buf[0] is cleared. */
static int dnas2_auth_read_file(const char *name, char *buf, unsigned int maxlen, int *outlen)
{
	char path[16];
	char full[1200];
	char *w;
	char *q;
	unsigned int i;
	int r, fd;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_mount((unsigned char *)path) < 0) {
		r = -1;
		goto err;
	}
	strcpy(full, path);
	strcat(full, name);
	fd = scepfsOpen(full, 1);
	if (fd < 0) {
		r = -1;
		goto umount;
	}
	*outlen = scepfsLseek(fd, 0, 2);
	if (maxlen < (unsigned int)*outlen) {
		r = -1;
		goto closeit;
	}
	if (scepfsLseek(fd, 0, 0) < 0) {
		r = -1;
		goto closeit;
	}
	if (*outlen != scepfsRead(fd, buf, *outlen)) {
		r = -1;
		goto closeit;
	}
	if (scepfsClose(fd) < 0) {
		r = -1;
		goto umount;
	}
	if (scepfsUmount(path) < 0) {
		r = -1;
		goto err;
	}
	r = 0;
	goto wipe;
closeit:
	scepfsClose(fd);
umount:
	scepfsUmount(path);
err:
	buf[0] = 0;
wipe:
	w = path;
	for (i = 0; i < 8; i++)
		w[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	q = full;
	for (i = 0; i < 1024; i++)
		q[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/* Mounts, builds <mount><name> and deletes the file; always unmounts and
 * overwrites both buffers (8 and 1024 bytes). */
static int dnas2_auth_remove(const char *name)
{
	char path[16];
	char full[1200];
	char *w;
	char *q;
	unsigned int i;
	int r, ret;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_mount((unsigned char *)path) < 0) {
		r = -1;
	} else {
		strcpy(full, path);
		strcat(full, name);
		if (scepfsRemove(full) < 0) {
			scepfsUmount(path);
			r = -1;
		} else {
			ret = scepfsUmount(path);
			r = (ret >= 0) ? 0 : -1;
		}
	}
	w = path;
	for (i = 0; i < 8; i++)
		w[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	q = full;
	for (i = 0; i < 1024; i++)
		q[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/* Like dnas2_auth_remove, but creates the directory (mode 0777). */
static int dnas2_auth_mkdir(const char *name)
{
	char path[16];
	char full[1200];
	char *w;
	char *q;
	unsigned int i;
	int r, ret;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_mount((unsigned char *)path) < 0) {
		r = -1;
	} else {
		strcpy(full, path);
		strcat(full, name);
		if (scepfsMkdir(full, 511) < 0) {
			scepfsUmount(path);
			r = -1;
		} else {
			ret = scepfsUmount(path);
			r = (ret >= 0) ? 0 : -1;
		}
	}
	w = path;
	for (i = 0; i < 8; i++)
		w[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	q = full;
	for (i = 0; i < 1024; i++)
		q[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/* Mounts, opens the directory <mount><name> and deletes every entry with
 * (mode & 0xf000) == 0x2000; unmounts and overwrites both buffers. */
static int dnas2_auth_rmdir_all(const char *name)
{
	iox_dirent_t de;
	char path[16];
	char full[1344];
	char *w;
	char *q;
	unsigned int i;
	int r, fd;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_mount((unsigned char *)path) < 0) {
		r = -1;
		goto wipe;
	}
	strcpy(full, path);
	strcat(full, name);
	fd = scepfsDopen(full);
	if (fd < 0) {
		r = -1;
		goto umount;
	}
	while (scepfsDread(fd, &de) > 0) {
		if ((de.stat.mode & 0xf000) != 0x2000)
			continue;
		strcpy(full, path);
		strcat(full, name);
		strcat(full, de.name);
		if (scepfsRemove(full) < 0) {
			r = -1;
			goto dclose;
		}
	}
	if (scepfsDclose(fd) < 0) {
		r = -1;
		goto umount;
	}
	fd = -1;
	r = (scepfsUmount(path) >= 0) ? 0 : -1;
	goto wipe;
dclose:
	scepfsDclose(fd);
umount:
	scepfsUmount(path);
wipe:
	w = path;
	for (i = 0; i < 8; i++)
		w[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	q = full;
	for (i = 0; i < 1024; i++)
		q[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

static int dnas2_memcmp(const unsigned char *a, const unsigned char *b, unsigned int n)
{
	unsigned int i;
	int r;

	SCE_DNAS_PROT_BEGIN();
	for (i = 0; i < n; i++) {
		if (a[i] < b[i]) {
			r = -1;
			goto out;
		}
		if (b[i] < a[i]) {
			r = 1;
			goto out;
		}
	}
	r = 0;
out:
	SCE_DNAS_PROT_END();
	return r;
}

/* Reads a big-endian 32-bit word. */
static void dnas2_be32_get(unsigned int *out, const unsigned char *p)
{
	*out = (p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
}

/* Decrypts a word of enc, reads it as a big-endian word into *out, wipes the buffer. */
static int dnas2_decrypt_offset(void *enc, unsigned int *out)
{
	unsigned char buf[16];
	unsigned char *w;
	int r;
	int i;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_auth_des_ecb_decrypt(enc, dnas2_offset_key, buf, 1) < 0) {
		r = -1;
	} else {
		dnas2_be32_get(out, buf);
		r = 0;
	}
	w = buf;
	for (i = 0; i < 8; i++)
		w[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}
