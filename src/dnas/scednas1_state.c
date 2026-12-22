/*
 * DNAS1 state accessors: getters and setters on the fields of
 * _sce_dnas1_common. The bodies run
 * inside self-modifying regions bounded by SCE_DNAS1_PROT_BEGIN/END. Each
 * accessor returns the number of bytes it copied.
 */

#include "dnas_err.h"
#include "dnas1msg.h"
#include "scednas1_state.h"
#include "dnas_prot.h"

/* Writes the version of the protocol, 2.5: 00 02 00 05. */
int _sce_dnas1_get_version(short *out)
{
	out[0] = 0x0200;
	out[1] = 0x0500;
	return 4;
}

/* --- password / pass phrase --------------------------------------------- */

/* Stores the 16-byte password. */
int _sce_dnas1_keep_password(unsigned char *p)
{
	unsigned int i;
	unsigned char *dst;

	SCE_DNAS1_PROT_BEGIN();
	dst = _sce_dnas1_common.password;
	for (i = 0; i < SCE_DNAS1_PASSWORD_SIZE; i++)
		dst[i] = p[i];
	SCE_DNAS1_PROT_END();
	return SCE_DNAS1_PASSWORD_SIZE;
}

/* Copies out the 8-byte pass phrase. */
int _sce_dnas1_get_pass_phrase(unsigned char *p)
{
	unsigned int i;
	unsigned char *src;

	SCE_DNAS1_PROT_BEGIN();
	src = _sce_dnas1_common.pass_phrase;
	for (i = 0; i < SCE_DNAS2_PASS_PHRASE_SIZE; i++)
		p[i] = src[i];
	SCE_DNAS1_PROT_END();
	return SCE_DNAS2_PASS_PHRASE_SIZE;
}

/* Stores the 8-byte pass phrase. */
int _sce_dnas1_set_pass_phrase(unsigned char *p)
{
	unsigned int i;
	unsigned char *dst = _sce_dnas1_common.pass_phrase;

	SCE_DNAS1_PROT_BEGIN();
	for (i = 0; i < SCE_DNAS2_PASS_PHRASE_SIZE; i++)
		dst[i] = p[i];
	SCE_DNAS1_PROT_END();
	return SCE_DNAS2_PASS_PHRASE_SIZE;
}

/* --- authentication data --- */

/* Stores the 64 KB authentication data. */
int _sce_dnas1_set_auth_data(unsigned char *p)
{
	unsigned int i;
	unsigned char *dst = _sce_dnas1_common.auth_data;

	SCE_DNAS1_PROT_BEGIN();
	for (i = 0; i < SCE_DNAS2_AUTH_DATA_SIZE; i++)
		dst[i] = p[i];
	SCE_DNAS1_PROT_END();
	return SCE_DNAS2_AUTH_DATA_SIZE;
}

/* Copies out the 32-byte session id. */
int _sce_dnas1_get_session_id(unsigned char *p)
{
	unsigned int i;
	unsigned char *src;

	SCE_DNAS1_PROT_BEGIN();
	src = _sce_dnas1_common.session_id;
	for (i = 0; i < SCE_DNAS1_SESSION_ID_SIZE; i++)
		p[i] = src[i];
	SCE_DNAS1_PROT_END();
	return SCE_DNAS1_SESSION_ID_SIZE;
}

/* Stores the 32-byte session id. */
int _sce_dnas1_set_session_id(unsigned char *p)
{
	unsigned int i;
	unsigned char *dst;

	SCE_DNAS1_PROT_BEGIN();
	dst = _sce_dnas1_common.session_id;
	for (i = 0; i < SCE_DNAS1_SESSION_ID_SIZE; i++)
		dst[i] = p[i];
	SCE_DNAS1_PROT_END();
	return SCE_DNAS1_SESSION_ID_SIZE;
}

/* --- one-byte verdicts --- */

/* Stores the one-byte authentication verdict. */
int _sce_dnas1_set_auth_result(unsigned char *p)
{
	SCE_DNAS1_PROT_BEGIN();
	_sce_dnas1_common.auth_result = *p;
	SCE_DNAS1_PROT_END();
	return 1;
}

/* Stores the 288-byte challenge. */
int _sce_dnas1_set_challenge(unsigned char *p)
{
	unsigned int i;
	unsigned char *dst;

	SCE_DNAS1_PROT_BEGIN();
	dst = _sce_dnas1_common.challenge;
	for (i = 0; i < SCE_DNAS1_CHALLENGE_SIZE; i++)
		dst[i] = p[i];
	SCE_DNAS1_PROT_END();
	return SCE_DNAS1_CHALLENGE_SIZE;
}

/* Stores the one-byte registration verdict. */
int _sce_dnas1_set_reg_result(unsigned char *p)
{
	SCE_DNAS1_PROT_BEGIN();
	_sce_dnas1_common.reg_result = *p;
	SCE_DNAS1_PROT_END();
	return 1;
}

/* Stores the one-byte install verdict. */
int _sce_dnas1_set_inst_result(unsigned char *p)
{
	SCE_DNAS1_PROT_BEGIN();
	_sce_dnas1_common.inst_result = *p;
	SCE_DNAS1_PROT_END();
	return 1;
}

/* Stores the one-byte download verdict. */
int _sce_dnas1_set_down_result(unsigned char *p)
{
	SCE_DNAS1_PROT_BEGIN();
	_sce_dnas1_common.down_result = *p;
	SCE_DNAS1_PROT_END();
	return 1;
}

/* --- action field / slot / category --- */

/* Copies out the 2-byte action field. */
int _sce_dnas1_get_action_field(unsigned char *p)
{
	int i;
	unsigned char *src;

	SCE_DNAS1_PROT_BEGIN();
	src = (unsigned char *)&_sce_dnas1_common.action;
	for (i = 0; i < 2; i++)
		p[i] = src[i];
	SCE_DNAS1_PROT_END();
	return 2;
}

/* Reads the big-endian download ID slot through dl_req. */
int _sce_dnas1_get_down_IDslot(unsigned short *p)
{
	unsigned short v;

	SCE_DNAS1_PROT_BEGIN();
	v = *(unsigned short *)_sce_dnas1_common.dl_req;
	*p = (unsigned short)((v >> 8) | ((v & 0xff) << 8));
	SCE_DNAS1_PROT_END();
	return 2;
}

/* --- date of the data of a download (DNAS2DownloadReq.last_date) --- */

/* Copies out the last_date of the request `blk`. */
int _sce_dnas1_get_lastdate(unsigned char *p, unsigned char *blk)
{
	int i;
	unsigned char *src;

	SCE_DNAS1_PROT_BEGIN();
	src = ((DNAS2DownloadReq *)blk)->last_date;
	for (i = 0; i < SCE_DNAS2_DATE_SIZE; i++)
		p[i] = src[i];
	SCE_DNAS1_PROT_END();
	return SCE_DNAS2_DATE_SIZE;
}

/* Stores the date of the data received into the request `blk`. */
int _sce_dnas1_set_lastdate(unsigned char *p, unsigned char *blk)
{
	int i;
	unsigned char *dst;

	SCE_DNAS1_PROT_BEGIN();
	dst = ((DNAS2DownloadReq *)blk)->last_date;
	for (i = 0; i < SCE_DNAS2_DATE_SIZE; i++)
		dst[i] = p[i];
	SCE_DNAS1_PROT_END();
	return SCE_DNAS2_DATE_SIZE;
}

/* Stores the big-endian size at `p` in *io->downdata_size; SCE_DNAS_ERR_BAD_RESPONSE if it is 0
 * or above 32 KB. */
int _sce_dnas1_set_downdata_size(unsigned char *p, sce_dnas1_io *io)
{
	unsigned char buf[4];
	unsigned int i, k;
	unsigned int n, v;
	int ret;
	unsigned char *b1;
	unsigned int max = SCE_DNAS1_DATA_MAX;

	SCE_DNAS1_PROT_BEGIN();
	ret = 4;
	b1 = buf;
	for (i = 0; i < 4; i++)
		b1[i] = p[i];
	v = *(unsigned int *)buf;
	n = (v >> 24) | ((v >> 8) & 0xff00) | ((v & 0xff00) << 8) | (v << 24);
	*(unsigned int *)buf = n;
	if (n == 0 || n > max) {
		ret = SCE_DNAS_ERR_BAD_RESPONSE;
	} else {
		unsigned char *q = (unsigned char *)io->downdata_size;
		for (k = 0; k < 4; k++)
			q[k] = buf[k];
	}
	SCE_DNAS1_PROT_END();
	return ret;
}

/* Copies *io->downdata_size bytes into io->downdata. */
int _sce_dnas1_set_downdata(unsigned char *p, sce_dnas1_io *io)
{
	int i;
	int n;
	unsigned char *q;

	SCE_DNAS1_PROT_BEGIN();
	i = 0;
	n = *io->downdata_size;
	q = io->downdata;
	if (n > 0) {
		do {
			q[i] = p[i];
			i++;
		} while (i < n);
	}
	SCE_DNAS1_PROT_END();
	return n;
}

/* Reads the big-endian ID request category through uid_buf. */
int _sce_dnas1_get_idreq_category(unsigned int *p)
{
	unsigned int v;

	SCE_DNAS1_PROT_BEGIN();
	v = *(unsigned int *)_sce_dnas1_common.uid_buf;
	*p = (v >> 24) | ((v >> 8) & 0xff00) | ((v & 0xff00) << 8) | (v << 24);
	SCE_DNAS1_PROT_END();
	return 4;
}

/* --- record ------------------------------------------------------------- */

/* Copies a 128-byte record from `src`. */
int _sce_dnas1_get_record_data(unsigned char *p, unsigned char *src)
{
	unsigned int i;

	SCE_DNAS1_PROT_BEGIN();
	for (i = 0; i < SCE_DNAS1_RECORD_SIZE; i++)
		p[i] = src[i];
	SCE_DNAS1_PROT_END();
	return SCE_DNAS1_RECORD_SIZE;
}

/* Stores the one-byte ID verdict. */
int _sce_dnas1_set_id_result(unsigned char *p)
{
	SCE_DNAS1_PROT_BEGIN();
	_sce_dnas1_common.id_result = *p;
	SCE_DNAS1_PROT_END();
	return 1;
}

/* Stores the one-byte record verdict. */
int _sce_dnas1_set_record_result(unsigned char *p)
{
	SCE_DNAS1_PROT_BEGIN();
	_sce_dnas1_common.record_result = *p;
	SCE_DNAS1_PROT_END();
	return 1;
}

/* --- ID / downdata sizes and buffers --- */

/* Stores the big-endian size at `p` in *io->id_size; SCE_DNAS_ERR_BAD_RESPONSE if it is 0 or
 * above 32 KB. */
int _sce_dnas1_set_id_size(unsigned char *p, sce_dnas1_io *io)
{
	unsigned char buf[4];
	unsigned int i, k;
	unsigned int n, v;
	int ret;
	unsigned char *b1;
	unsigned int max = SCE_DNAS1_DATA_MAX;

	SCE_DNAS1_PROT_BEGIN();
	ret = 4;
	b1 = buf;
	for (i = 0; i < 4; i++)
		b1[i] = p[i];
	v = *(unsigned int *)buf;
	n = (v >> 24) | ((v >> 8) & 0xff00) | ((v & 0xff00) << 8) | (v << 24);
	*(unsigned int *)buf = n;
	if (n == 0 || n > max) {
		ret = SCE_DNAS_ERR_BAD_RESPONSE;
	} else {
		unsigned char *q = (unsigned char *)io->id_size;
		for (k = 0; k < 4; k++)
			q[k] = buf[k];
	}
	SCE_DNAS1_PROT_END();
	return ret;
}

/* Copies *io->id_size bytes into io->id. */
int _sce_dnas1_set_id(unsigned char *p, sce_dnas1_io *io)
{
	int i;
	int n;
	unsigned char *q;

	SCE_DNAS1_PROT_BEGIN();
	i = 0;
	n = *io->id_size;
	q = io->id;
	if (n > 0) {
		do {
			q[i] = p[i];
			i++;
		} while (i < n);
	}
	SCE_DNAS1_PROT_END();
	return n;
}

/* --- error code translation --- */

/* Translates the reason of DNAS1_MSG_NG into an error code in *out. */
int _sce_dnas1_set_ng_reason(unsigned char *p, int *out)
{
	unsigned char buf[4];
	unsigned int i;
	unsigned char *b1;

	SCE_DNAS1_PROT_BEGIN();
	b1 = buf;
	for (i = 0; i < 1; i++)
		b1[i] = p[i];
	switch (buf[0]) {
	case DNAS1_NG_EXTERNAL_ERROR:
		*out = SCE_DNAS_ERR_EXTERNAL;
		break;
	case DNAS1_NG_BUSY:
		*out = SCE_DNAS_ERR_BUSY;
		break;
	case DNAS1_NG_BEFORE_SERVICE:
		*out = SCE_DNAS_ERR_BEFORE_SERVICE;
		break;
	case DNAS1_NG_AFTER_SERVICE:
		*out = SCE_DNAS_ERR_AFTER_SERVICE;
		break;
	case DNAS1_NG_SERVICE_FINISHED:
		*out = SCE_DNAS_ERR_SERVICE_FINISHED;
		break;
	case DNAS1_NG_TIMEOUT:
		*out = SCE_DNAS_ERR_TIMEOUT;
		break;
	case DNAS1_NG_ALL_OK:
		*out = SCE_DNAS_ERR_ALL_OK;
		break;
	case DNAS1_NG_DIFFERENT_HDD:
		if (!(_sce_dnas1_common.mode & SCE_DNAS1_MODE_DIFFERENT_HDD)) {
			*out = SCE_DNAS_ERR_DIFFERENT_HDD;
			_sce_dnas1_common.mode |= SCE_DNAS1_MODE_DIFFERENT_HDD;
			break;
		}
		/* fall through */
	default:
		*out = SCE_DNAS_ERR_NG_BASE - buf[0];
		break;
	}
	SCE_DNAS1_PROT_END();
	return 1;
}
