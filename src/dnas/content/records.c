/*
 * DNAS2 content module (12): one-time initialization and derivation of the session
 * keys. Bodies run inside self-modifying regions bounded by
 * SCE_DNAS_PROT_BEGIN/END (dnas_prot.h).
 */
#define SCE_DNAS2_SHIM dnas2_content_shim	/* module protection shim, see dnas_prot.h */
#include <fcntl.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "dnas/dnas_err.h"
#include "dnas/dnas_prot.h"
#include "des.h"
#include "identity.h"
#include "records.h"
#include "slots.h"
#include "rand.h"

/* file-local helpers defined below */
static int dnas2_decrypt_offset(void *enc, unsigned int *out);

/* DES-decrypts the n blocks of the encrypted name enc into buf with the fixed name key. */
static int dnas2_content_decrypt_name(void *enc, void *buf, int n)
{
	char key[8] = {
#include "../../../assets/dnas/dnas2_content_records_name_key.inc"
	};

	return dnas2_content_des_ecb_decrypt(enc, key, buf, n);
}

/* Decrypts the memory device ("/dev/mem", two blocks) into buf: mapped to read the
 * identity block. */
static int dnas2_content_mem_device_name(void *buf)
{
	char enc[16] = {
#include "../../../assets/dnas/dnas2_content_records_enc_mem_device_name.inc"
	};
	int r;

	SCE_DNAS_PROT_BEGIN();
	r = dnas2_content_decrypt_name(enc, buf, 2);
	SCE_DNAS_PROT_END();
	return r;
}

/* Initializes the module once (dnas2_content_rand_seed). */
int dnas2_content_init(void)
{
	SCE_DNAS_PROT_BEGIN();
	if (dnas2_content_opened == 0) {
		dnas2_content_rand_seed();
		dnas2_content_opened = 1;
	}
	SCE_DNAS_PROT_END();
	return 0;
}

/* Unprotected entry point of dnas2_content_close. */
int dnas2_content_close_entry(void)
{
	return dnas2_content_close();
}

/* Unprotected entry point of dnas2_content_has_access_flag. */
int dnas2_content_has_access_flag_entry(void)
{
	return dnas2_content_has_access_flag();
}

/* Unprotected entry point of dnas2_content_read_record_id. */
int dnas2_content_read_record_id_entry(void *p)
{
	return dnas2_content_read_record_id((unsigned char *)p);
}

/* Unprotected entry point of dnas2_content_check_record. */
int dnas2_content_check_record_entry(void)
{
	return dnas2_content_check_record();
}

/* Key material of dnas2_content_derive_seed_key: key and IV of the last step, key and IV
 * of the step-key schedule, encrypted chain of steps. */
static const unsigned char dnas2_blkrec_last_key[8] = {
#include "../../../assets/dnas/dnas2_content_records_blkrec_last_key.inc"
};
static const unsigned char dnas2_blkrec_last_iv[8] = {
#include "../../../assets/dnas/dnas2_content_records_blkrec_last_iv.inc"
};
static const unsigned char dnas2_blkrec_sched_key[8] = {
#include "../../../assets/dnas/dnas2_content_records_blkrec_sched_key.inc"
};
static const unsigned char dnas2_blkrec_sched_iv[8] = {
#include "../../../assets/dnas/dnas2_content_records_blkrec_sched_iv.inc"
};
static const unsigned char dnas2_blkrec_chain[8] = {
#include "../../../assets/dnas/dnas2_content_records_blkrec_chain.inc"
};

static __inline__ void dnas2_cp11(unsigned char *d, const unsigned char *s, int n)
{
	int i;

	for (i = 0; i < n; i++)
		d[i] = s[i];
}

static int dnas2_content_read_id_block(void *arg);
static int dnas2_content_walk_chain(unsigned char *sched, void *rec, void *lastKey, void *lastIv,
    const unsigned char *chain, unsigned char *blob, void *id);

/*
 * Derives 32 bytes, a key and its IV, from the 128 bytes at blk, 32 bytes of slot 3 of the identity block and the
 * record id: lays them out in a 168-byte record, runs it through a chain of DES-CBC encryptions and decryptions and
 * takes its last 32 bytes. Returns 0, SCE_DNAS2_ERR_NOT_INIT if the module is not open, or SCE_DNAS_ERR_ID_FAILED.
 */
int dnas2_content_derive_seed_key(unsigned char *blk, unsigned char *out)
{
	int r;
	unsigned char lastKey[16];
	unsigned char lastIv[16];
	unsigned char schedKey[16];
	unsigned char schedIv[16];
	unsigned char chain[16];
	unsigned char encChain[16];
	unsigned char rec[176];
	unsigned char sched[128];
	unsigned char blob[64];
	unsigned char id[16];
	unsigned int m;
	const unsigned char *src;

	src = dnas2_blkrec_last_key;
	memcpy(lastKey, src, 8);
	src = dnas2_blkrec_last_iv;
	memcpy(lastIv, src, 8);
	src = dnas2_blkrec_sched_key;
	memcpy(schedKey, src, 8);
	src = dnas2_blkrec_sched_iv;
	memcpy(schedIv, src, 8);
	src = dnas2_blkrec_chain;
	memcpy(encChain, src, 8);
	SCE_DNAS_PROT_BEGIN();
	if (dnas2_content_opened != 1) {
		r = SCE_DNAS2_ERR_NOT_INIT;
	} else if (dnas2_content_decrypt_name(encChain, chain, 1) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else if (dnas2_content_read_id_block(blob) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else if (dnas2_content_read_record_id(id) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else {
		dnas2_cp11(rec, blk, 32);
		dnas2_cp11(rec + 32, id, 4);
		dnas2_cp11(rec + 36, blk + 32, 32);
		dnas2_cp11(rec + 68, blob + 24, 32);
		dnas2_cp11(rec + 100, blk + 64, 32);
		dnas2_cp11(rec + 132, id, 4);
		dnas2_cp11(rec + 136, blk + 96, 32);
		if (dnas2_content_des_cbc_encrypt(blk, schedKey, sched, schedIv, 16) < 0) {
			r = SCE_DNAS_ERR_ID_FAILED;
		} else if (dnas2_content_walk_chain(sched, rec, lastKey, lastIv, chain, blob, id) < 0) {
			r = SCE_DNAS_ERR_ID_FAILED;
		} else {
			dnas2_cp11(out, rec + 136, 32);
			r = 0;
		}
	}
	for (m = 0; m < 168; m++)
		rec[m] = (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 128; m++)
		sched[m] = (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 56; m++)
		blob[m] = (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 4; m++)
		id[m] = (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 8; m++)
		chain[m] = (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/* Same, for dnas2_content_derive_console_key. */
static const unsigned char dnas2_idrec_last_key[8] = {
#include "../../../assets/dnas/dnas2_content_records_idrec_last_key.inc"
};
static const unsigned char dnas2_idrec_last_iv[8] = {
#include "../../../assets/dnas/dnas2_content_records_idrec_last_iv.inc"
};
static const unsigned char dnas2_idrec_sched_key[8] = {
#include "../../../assets/dnas/dnas2_content_records_idrec_sched_key.inc"
};
static const unsigned char dnas2_idrec_sched_iv[8] = {
#include "../../../assets/dnas/dnas2_content_records_idrec_sched_iv.inc"
};
static const unsigned char dnas2_idrec_chain[8] = {
#include "../../../assets/dnas/dnas2_content_records_idrec_chain.inc"
};

/*
 * As dnas2_content_derive_seed_key, only from the slot and the record id: the key depends only on the console and its
 * registration.
 */
int dnas2_content_derive_console_key(unsigned char *out)
{
	int r;
	unsigned char lastKey[16];
	unsigned char lastIv[16];
	unsigned char schedKey[16];
	unsigned char schedIv[16];
	unsigned char chain[16];
	unsigned char encChain[16];
	unsigned char rec[176];
	unsigned char sched[128];
	unsigned char blob[64];
	unsigned char id[16];
	unsigned int m;
	const unsigned char *src;

	src = dnas2_idrec_last_key;
	memcpy(lastKey, src, 8);
	src = dnas2_idrec_last_iv;
	memcpy(lastIv, src, 8);
	src = dnas2_idrec_sched_key;
	memcpy(schedKey, src, 8);
	src = dnas2_idrec_sched_iv;
	memcpy(schedIv, src, 8);
	src = dnas2_idrec_chain;
	memcpy(encChain, src, 8);
	SCE_DNAS_PROT_BEGIN();
	if (dnas2_content_opened != 1) {
		r = SCE_DNAS2_ERR_NOT_INIT;
	} else if (dnas2_content_decrypt_name(encChain, chain, 1) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else if (dnas2_content_read_id_block(blob) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else if (dnas2_content_read_record_id(id) < 0) {
		r = SCE_DNAS_ERR_ID_FAILED;
	} else {
		dnas2_cp11(rec, id, 2);
		dnas2_cp11(rec + 2, blob + 24, 4);
		dnas2_cp11(rec + 6, id + 2, 2);
		dnas2_cp11(rec + 8, blob + 28, 4);
		dnas2_cp11(rec + 12, id + 3, 1);
		dnas2_cp11(rec + 13, blob + 32, 4);
		dnas2_cp11(rec + 17, id + 2, 1);
		dnas2_cp11(rec + 18, blob + 36, 4);
		dnas2_cp11(rec + 22, id + 1, 1);
		dnas2_cp11(rec + 23, blob + 40, 4);
		dnas2_cp11(rec + 27, id, 1);
		dnas2_cp11(rec + 28, blob + 44, 4);
		dnas2_cp11(rec + 32, id, 4);
		dnas2_cp11(rec + 36, blob + 48, 4);
		dnas2_cp11(rec + 40, id + 2, 2);
		dnas2_cp11(rec + 42, blob + 52, 4);
		dnas2_cp11(rec + 46, blob + 24, 32);
		dnas2_cp11(rec + 78, id, 4);
		dnas2_cp11(rec + 82, rec + 40, 40);
		dnas2_cp11(rec + 122, rec, 40);
		dnas2_cp11(rec + 162, blob + 32, 6);
		if (dnas2_content_des_cbc_encrypt(rec, schedKey, sched, schedIv, 16) < 0) {
			r = SCE_DNAS_ERR_ID_FAILED;
		} else if (dnas2_content_walk_chain(sched, rec, lastKey, lastIv, chain, blob, id) < 0) {
			r = SCE_DNAS_ERR_ID_FAILED;
		} else {
			dnas2_cp11(out, rec + 136, 32);
			r = 0;
		}
	}
	for (m = 0; m < 168; m++)
		rec[m] = (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 128; m++)
		sched[m] = (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 56; m++)
		blob[m] = (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 4; m++)
		id[m] = (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
	for (m = 0; m < 8; m++)
		chain[m] = (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
	SCE_DNAS_PROT_END();
	return r;
}

/* Two DES keys: the first, encrypted with the second, decrypts the pointer to
 * the identity block. */
static const unsigned char dnas2_ptr_keys[16] = {
#include "../../../assets/dnas/dnas2_content_records_ptr_keys.inc"
};
/* Device offset to map and offset in the map of the encrypted pointer to the
 * identity block, DES-encrypted (one block each). */
static unsigned char dnas2_enc_map_off[8] = {
#include "../../../assets/dnas/dnas2_content_records_enc_map_off.inc"
};
static unsigned char dnas2_enc_ptr_off[8] = {
#include "../../../assets/dnas/dnas2_content_records_enc_ptr_off.inc"
};

static int dnas2_content_read_id_block(void *arg)
{
	int r;
	unsigned char path[16];
	unsigned char key[16];
	unsigned char ptrKey[16];
	unsigned char ptrBuf[16];
	int off1;
	int off2;
	int fd;
	unsigned char *map;
	int i;
	unsigned int z;
	unsigned int off;
	unsigned char *ptrKeys, *encPtr, *ptr;
	const unsigned char *keySrc;

	fd = -1;
	map = 0;
	keySrc = dnas2_ptr_keys;
	memcpy(key, keySrc, 16);
	SCE_DNAS_PROT_BEGIN();
	if (dnas2_decrypt_offset(dnas2_enc_map_off, &off1) < 0) {
		r = -1;
	} else if (dnas2_decrypt_offset(dnas2_enc_ptr_off, &off2) < 0) {
		r = -1;
	} else if (dnas2_content_mem_device_name(path) < 0) {
		r = -1;
	} else if ((fd = open((const char *)path, O_RDWR)) < 0) {
		r = -1;
	} else if ((map = (unsigned char *)mmap(0, 0x200000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, off1)) == 0) {
		r = -1;
	} else {
		ptrKeys = key;
		encPtr = map + off2;
		if (dnas2_content_des_ecb_encrypt(ptrKeys, key + 8, ptrKey, 1) < 0) {
			r = -1;
		} else if (dnas2_content_des_ecb_decrypt(encPtr, ptrKey, ptrBuf, 1) < 0) {
			r = -1;
		} else {
			off = *(unsigned int *)ptrBuf ^ *(unsigned int *)(ptrBuf + 4);
			for (i = 0; i < 16; i++)
				ptrKeys[i] =
				    (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
			i = 0;
			ptr = map + off;
			for (; i < 8; i++)
				ptrKey[i] =
				    (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
			for (i = 0; i < 8; i++)
				ptrBuf[i] =
				    (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
			if (dnas2_content_decode_slot3(arg, ptr, 256, 16384) < 0) {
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
		path[z] = (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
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
 * Runs rec through a chain of DES-CBC steps (chain[state] is the next state, 0 is the last). States 0 to 3 encrypt rec
 * and 4 to 7 decrypt it, with the IV and the key at sched[state]; before that, state 0 decrypts it and state 5 encrypts
 * it with a key and an IV from blob. At the end rec is encrypted with lastKey and lastIv. Returns 0, or -1 at the first
 * error.
 */
static int dnas2_content_walk_chain(unsigned char *sched, void *rec, void *lastKey, void *lastIv,
    const unsigned char *chain, unsigned char *blob, void *id)
{
	int state;
	int r;

	SCE_DNAS_PROT_BEGIN();
	state = chain[0];
loop:
	{
		switch (state) {
		case 0:
			r = dnas2_content_des_cbc_decrypt2(rec, blob + 40, rec, blob + 32, 21);
			if (r < 0) {
				state = -1;
				goto out;
			}
		case 1:
		case 2:
		case 3:
			r = dnas2_content_des_cbc_encrypt(rec, sched + ((state << 4) + 8), rec, sched + (state << 4),
			    21);
			if (r < 0) {
				state = -1;
				goto out;
			}
			break;
		case 5:
			r = dnas2_content_des_cbc_encrypt(rec, blob + 32, rec, blob + 24, 21);
			if (r < 0) {
				state = -1;
				goto out;
			}
		case 4:
		case 6:
		case 7:
			r = dnas2_content_des_cbc_decrypt2(rec, sched + ((state << 4) + 8), rec, sched + (state << 4),
			    21);
			if (r < 0) {
				state = -1;
				goto out;
			}
			break;
		}
		if (state == 0)
			goto done;
		state = chain[state];
		goto loop;
	}
done:
	r = dnas2_content_des_cbc_encrypt(rec, lastKey, rec, lastIv, 21);
	state = (r < 0) ? -1 : 0;
out:
	SCE_DNAS_PROT_END();
	return state;
}

/* Unprotected entry point of dnas2_content_read_data_file. */
int dnas2_content_read_data_file_entry(const char *name, char *buf, unsigned int maxlen, int *outlen)
{
	return dnas2_content_read_data_file(name, buf, maxlen, outlen);
}

static void dnas2_be32_get(unsigned int *out, const unsigned char *p)
{
	*out = (p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
}

/* DES key of the encrypted offsets. */
static unsigned char dnas2_offset_key[8] = {
#include "../../../assets/dnas/dnas2_content_records_offset_key.inc"
};

/* Decrypts a word with the module DES key, reads it as a big-endian word into *out, wipes the buffer. */
static int dnas2_decrypt_offset(void *enc, unsigned int *out)
{
	unsigned char buf[16];
	unsigned char *w;
	int r;
	int i;

	SCE_DNAS_PROT_BEGIN();
	if (dnas2_content_des_ecb_decrypt(enc, dnas2_offset_key, buf, 1) < 0) {
		r = -1;
	} else {
		dnas2_be32_get(out, buf);
		w = buf;
		for (i = 0; i < 8; i++)
			w[i] = (unsigned char)((double)dnas2_content_rand() * (1.0 / 2147483648.0) * 256.0);
		r = 0;
	}
	SCE_DNAS_PROT_END();
	return r;
}
