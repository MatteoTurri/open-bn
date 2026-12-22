/*
 * DNAS1 message layer, sending side: builds the HTTP request of each
 * message type and sends it (_sce_dnas1_send_message).
 */

/* Locals that held secrets are overwritten with random bytes before return. */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "dnas_err.h"
#include "dnas_prot.h"
#include "dnas1core.h"
#include "dnas/auth/identity.h"
#include "scednas1_state.h"
#include "thread/scesema.h"
#include "dnas1msg.h"

struct dnas1_msg_hdr;
static int dnas1_put_header(int type, int last, void *ctx);
static int dnas1_put_connect(unsigned char *buf);
static int dnas1_put_answer(unsigned char *p);
static int dnas1_put_id_request(unsigned char *buf, void *msg);
static int dnas1_put_record(unsigned char *buf, void *msg);
static int dnas1_put_down_request(unsigned char *buf, void *msg);
static void dnas1_hdr_set_len(struct dnas1_msg_hdr *h, unsigned int v);
static int dnas1_build_http_header(int type, int len, unsigned char *buf);

static int dnas1_build_message(int type, unsigned char *msg, int last);

static void dnas1_put_type(int type, int last, unsigned char *p);

/* Writes into `buf` the path of the HTTP request to the DNAS server and
 * returns its length. It is the gateway path for the message type and the purpose,
 * or, if debug_error is one of the results of the server, the debug path that
 * names it (debug_fermat/...). SCE_DNAS_ERR_BAD_RESPONSE and SCE_DNAS_ERR_IO, errors of
 * the client, use the path of busy: dnas1_dispatch_message returns them when the reply is
 * DNAS1_MSG_NG. The results of a download and of an ID count only in a request of that
 * purpose. The codes below SCE_DNAS_ERR_NG_BASE - DNAS1_NG_TIMEOUT go to unknown_ng/ with
 * the reason in hex, except the one of DNAS1_NG_DIFFERENT_HDD; that one and any other code
 * are cleared. */
static int dnas1_build_uri(int type, char *buf)
{
	char *uri;
	int ng;
	unsigned char *np;
	unsigned int i;

	ng = 0;
	SCE_DNAS1_PROT_BEGIN();
	switch (_sce_dnas1_common.debug_error) {
	case SCE_DNAS_ERR_BUSY:
		uri = SCE_DNAS_STR("debug_fermat/ng/busy");
		goto copy;
	case SCE_DNAS_ERR_BEFORE_SERVICE:
		uri = SCE_DNAS_STR("debug_fermat/ng/before_dnas_service");
		goto copy;
	case SCE_DNAS_ERR_AFTER_SERVICE:
		uri = SCE_DNAS_STR("debug_fermat/ng/after_dnas_service");
		goto copy;
	case SCE_DNAS_ERR_SERVICE_FINISHED:
		uri = SCE_DNAS_STR("debug_fermat/ng/dnas_service_finished");
		goto copy;
	case SCE_DNAS_ERR_TIMEOUT:
		uri = SCE_DNAS_STR("debug_fermat/ng/timeout");
		goto copy;
	case SCE_DNAS_ERR_EXTERNAL:
		uri = SCE_DNAS_STR("debug_fermat/ng/external_error");
		goto copy;
	case SCE_DNAS_ERR_DIFFERENT_HDD:
		uri = SCE_DNAS_STR("debug_fermat/ng/different_hdd");
		goto copy;
	case SCE_DNAS_ERR_ALL_OK:
		uri = SCE_DNAS_STR("debug_fermat/ng/all_ok");
		goto copy;
	case SCE_DNAS_ERR_BAD_RESPONSE:
	case SCE_DNAS_ERR_IO:
		uri = SCE_DNAS_STR("debug_fermat/ng/busy");
		goto copy;
	case SCE_DNAS_ERR_DOWN_NOT_EXIST:
	case SCE_DNAS_ERR_DOWN_BEFORE_SERVICE:
	case SCE_DNAS_ERR_DOWN_SERVICE_FINISHED:
	case SCE_DNAS_ERR_DOWN_NOT_MODIFIED:
		if ((_sce_dnas1_common.action.word & (SCE_DNAS1_ACTION_PURPOSE(7) | SCE_DNAS1_ACTION_CATEGORY(7)))
		    != (SCE_DNAS1_ACTION_PURPOSE(SCE_DNAS1_PURPOSE_DOWNLOAD)
		        | SCE_DNAS1_ACTION_CATEGORY(SCE_DNAS1_CATEGORY_DOWNLOAD)))
			break;
		switch (_sce_dnas1_common.debug_error) {
		case SCE_DNAS_ERR_DOWN_NOT_EXIST:
			uri = SCE_DNAS_STR("debug_fermat/down_result/not_exist");
			goto copy;
		case SCE_DNAS_ERR_DOWN_BEFORE_SERVICE:
			uri = SCE_DNAS_STR("debug_fermat/down_result/before_service");
			goto copy;
		case SCE_DNAS_ERR_DOWN_SERVICE_FINISHED:
			uri = SCE_DNAS_STR("debug_fermat/down_result/service_finished");
			goto copy;
		case SCE_DNAS_ERR_DOWN_NOT_MODIFIED:
			uri = SCE_DNAS_STR("debug_fermat/down_result/not_modified");
			goto copy;
		}
		/* fall through */
	case SCE_DNAS_ERR_ID_NOT_REGISTERED:
	case SCE_DNAS_ERR_ID_INVALID_CATEGORY:
	case SCE_DNAS_ERR_ID_NOT_JOIN_IN_THIS_CATEGORY:
		if ((_sce_dnas1_common.action.word & SCE_DNAS1_ACTION_PURPOSE(7))
		    != SCE_DNAS1_ACTION_PURPOSE(SCE_DNAS1_PURPOSE_UNIQUE_ID))
			break;
		switch (_sce_dnas1_common.debug_error) {
		case SCE_DNAS_ERR_ID_NOT_REGISTERED:
			uri = SCE_DNAS_STR("debug_fermat/id_result/not_registered");
			goto copy;
		case SCE_DNAS_ERR_ID_INVALID_CATEGORY:
			uri = SCE_DNAS_STR("debug_fermat/id_result/invalid_category");
			goto copy;
		case SCE_DNAS_ERR_ID_NOT_JOIN_IN_THIS_CATEGORY:
			uri = SCE_DNAS_STR("debug_fermat/id_result/not_join_in_this_category");
			goto copy;
		}
		/* fall through */
	default:
		if (_sce_dnas1_common.debug_error >= SCE_DNAS_ERR_NG_BASE - DNAS1_NG_TIMEOUT
		    || _sce_dnas1_common.debug_error == SCE_DNAS_ERR_NG_BASE - DNAS1_NG_DIFFERENT_HDD) {
			_sce_dnas1_common.debug_error = 0;
			break;
		}
		uri = SCE_DNAS_STR("debug_fermat/ng/unknown_ng/");
		ng = 1;
		goto copy;
	case 0:
		break;
	}
	if (type == DNAS1_MSG_CONNECT) {
		if (_sce_dnas1_check_action_purpose(SCE_DNAS1_PURPOSE_DOWNLOAD) == 0)
			uri = SCE_DNAS_STR("gai-gw/v2.5_i-connect");
		else
			uri = SCE_DNAS_STR("gai-gw/v2.5_d-connect");
	} else
		uri = SCE_DNAS_STR("gai-gw/v2.5_others");
copy:
	strcpy(buf, uri);
	if (ng > 0)
		sprintf(buf + strlen(buf), "%02x", SCE_DNAS_ERR_NG_BASE - _sce_dnas1_common.debug_error);
	SCE_DNAS1_PROT_END();
	np = (unsigned char *)&uri;
	for (i = 0; i < 4; i++)
		np[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	np = (unsigned char *)&ng;
	for (i = 0; i < 4; i++)
		np[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	return strlen(buf);
}

/* Writes into `buf` the HTTP request line and headers: "POST /" + the path
 * from dnas1_build_uri + " HTTP/1.0", User-Agent, Content-Type and
 * Content-Length (`len`). Returns the length written. */
static int dnas1_build_http_header(int type, int len, unsigned char *buf)
{
	char num[16];
	int n;
	char *s;
	char *p;
	unsigned char *na;
	unsigned int ja;
	unsigned char *nb;
	unsigned int jb;
	unsigned char *nc;
	unsigned int jc;

	SCE_DNAS1_PROT_BEGIN();
	s = SCE_DNAS_STR("POST /");
	strcpy((char *)buf, s);
	p = (char *)buf + strlen(s);
	SCE_DNAS1_PROT_END();
	n = dnas1_build_uri(type, p);
	if (n < 0)
		return n;
	p += n;
	SCE_DNAS1_PROT_BEGIN();
	s = SCE_DNAS_STR(" HTTP/1.0\r\n");
	strcpy(p, s);
	p += strlen(s);
	s = SCE_DNAS_STR("User-Agent: open sesame asdfjkl\r\n");
	strcpy(p, s);
	p += strlen(s);
	s = SCE_DNAS_STR("Content-Type: image/gif\r\n");
	strcpy(p, s);
	p += strlen(s);
	s = SCE_DNAS_STR("Content-Length: ");
	strcpy(p, s);
	p += strlen(s);
	s = SCE_DNAS_STR("\r\n");
	sprintf(num, "%d%s", len, s);
	strcpy(p, num);
	n = strlen(num);
	p += n;
	strcpy(p, s);
	p += strlen(s);
	SCE_DNAS1_PROT_END();
	na = (unsigned char *)&n;
	for (ja = 0; ja < 4; ja++)
		na[ja] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	nb = (unsigned char *)num;
	for (jb = 0; jb < 16; jb++)
		nb[jb] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	nc = (unsigned char *)&s;
	for (jc = 0; jc < 4; jc++)
		nc[jc] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	return p - (char *)buf;
}

/* Writes the type of the message and the bit of the last exchange into the header at p. */
static void dnas1_put_type(int type, int last, unsigned char *p)
{
	struct dnas1_msg_bits *h = (struct dnas1_msg_bits *)(p + 2);
	unsigned int i;

	SCE_DNAS1_PROT_BEGIN();
	for (i = 0; i < 2; i++)
		((unsigned char *)h)[i] = 0;
	if (last != 0)
		h->last = 1;
	h->type = type & 0xf;
	SCE_DNAS1_PROT_END();
}

/* Writes the header of the message, without the length; returns its size. */
static int dnas1_put_header(int type, int last, void *ctx)
{
	_sce_dnas1_get_action_field(ctx);
	dnas1_put_type((int)type, (int)last, (unsigned char *)ctx);
	_sce_dnas1_get_session_id((char *)ctx + 4);
	return SCE_DNAS1_MSG_HDR_SIZE;
}

/* Body of DNAS1_MSG_CONNECT: version, pass phrase and identity of the console and, if a registration
 * was saved and the server did not refuse it, its record id and password. Returns the bytes emitted
 * or a negative error; if the test for the registration fails, it sets auth_result to 0 and returns 1,
 * not the error. */
static int dnas1_put_connect(unsigned char *buf)
{
	unsigned char tmp[16];
	unsigned char *p;
	unsigned char *q;
	unsigned char *q2;
	unsigned char *w;
	unsigned int i;
	int r;

	p = buf + _sce_dnas1_get_version((short *)buf);
	p += _sce_dnas1_get_pass_phrase(p);
	q = _sce_dnas1_common.auth_data;
	q2 = _sce_dnas1_common.identity;
	r = dnas2_auth_make_identity(q, q2);
	if (r < 0)
		return r;
	w = _sce_dnas1_common.identity;
	for (i = 0; i < SCE_DNAS1_IDENTITY_SIZE; i++)
		p[i] = w[i];
	p += r;
	r = dnas2_auth_has_access_flag();
	if (r < 0) {
		tmp[0] = 0;
		return _sce_dnas1_set_auth_result(tmp);
	}
	if (r <= 0)
		return p - buf;
	if ((_sce_dnas1_common.mode & SCE_DNAS1_MODE_DIFFERENT_HDD) != 0)
		return p - buf;
	r = dnas2_auth_read_record_id(p);
	if (r < 0)
		return r;
	p += r;
	r = dnas2_auth_read_password(p);
	if (r < 0)
		return r;
	p += r;
	return p - buf;
}

/* Body of DNAS1_MSG_ANSWER, made by dnas2_auth_answer_challenge, which also stores the new password. */
static int dnas1_put_answer(unsigned char *p)
{
	unsigned char *cur = p;
	unsigned char *b = _sce_dnas1_common.auth_data;
	int r;

	r = dnas2_auth_answer_challenge(b, _sce_dnas1_common.identity, _sce_dnas1_common.challenge, cur,
	    _sce_dnas1_common.password);
	if (r < 0)
		return r;
	cur += SCE_DNAS1_ANSWER_SIZE;
	return cur - p;
}

/* Body of DNAS1_MSG_DOWN_REQUEST: ID slot and date of the data that the console has. */
static int dnas1_put_down_request(unsigned char *buf, void *msg)
{
	unsigned char *p = buf;

	p += _sce_dnas1_get_down_IDslot((unsigned short *)buf);
	p += _sce_dnas1_get_lastdate(p, msg);
	return p - buf;
}

/* Body of DNAS1_MSG_ID_REQUEST: the category of the ID. */
static int dnas1_put_id_request(unsigned char *buf, void *msg)
{
	return _sce_dnas1_get_idreq_category((unsigned int *)buf);
}

/* Body of DNAS1_MSG_RECORD. */
static int dnas1_put_record(unsigned char *buf, void *msg)
{
	return _sce_dnas1_get_record_data(buf, msg);
}

/* Stores the message length, big-endian. */
static void dnas1_hdr_set_len(struct dnas1_msg_hdr *h, unsigned int v)
{
	h->len = (v >> 24) | ((v >> 8) & 0xff00) | ((v & 0xff00) << 8) | (v << 24);
}

/* Builds message `type` in data_buf: the common header,
 * then the body of the type (a type that is not a request is error SCE_DNAS_ERR_IO), then
 * the length in the header and the HTTP request (dnas1_build_http_header). */
static int dnas1_build_message(int type, unsigned char *msg, int last)
{
	int n;
	int b;
	int len;
	unsigned char *p;
	int ret;
	unsigned char *na;
	unsigned int ja;
	unsigned char *nb;
	unsigned int jb;
	unsigned char *nc;
	unsigned int jc;
	unsigned char *nd;
	unsigned int jd;

	b = 0;
	len = 0;
	p = _sce_dnas1_common.data_buf;
	n = dnas1_put_header(type, last, p);
	p += n;
	len += n;

	switch (type) {
	case DNAS1_MSG_CONNECT:
		b = dnas1_put_connect(p);
		if (b < 0) {
			ret = b;
			goto noise;
		}
		p += b;
		len += b;
		break;
	case DNAS1_MSG_ANSWER:
		b = dnas1_put_answer(p);
		if (b < 0) {
			ret = b;
			goto noise;
		}
		p += b;
		len += b;
		break;
	case DNAS1_MSG_DOWN_REQUEST:
		b = dnas1_put_down_request(p, msg);
		if (b < 0) {
			ret = b;
			goto noise;
		}
		p += b;
		len += b;
		break;
	case DNAS1_MSG_ID_REQUEST:
		b = dnas1_put_id_request(p, msg);
		if (b < 0) {
			ret = b;
			goto noise;
		}
		p += b;
		len += b;
		break;
	case DNAS1_MSG_RECORD:
		b = dnas1_put_record(p, msg);
		if (b < 0) {
			ret = b;
			goto noise;
		}
		p += b;
		len += b;
		break;
	default:
		ret = SCE_DNAS_ERR_IO;
		goto noise;
	}

	p = _sce_dnas1_common.data_buf;
	dnas1_hdr_set_len((struct dnas1_msg_hdr *)p, b);
	_sce_dnas1_common.data_len = n + b;
	b = dnas1_build_http_header(type, len, _sce_dnas1_common.hdr_buf);
	if (b < 0) {
		ret = b;
		goto noise;
	}
	_sce_dnas1_common.hdr_len = b;
	ret = b + len;

noise:
	na = (unsigned char *)&n;
	for (ja = 0; ja < 4; ja++)
		na[ja] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	nb = (unsigned char *)&b;
	for (jb = 0; jb < 4; jb++)
		nb[jb] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	nc = (unsigned char *)&len;
	for (jc = 0; jc < 4; jc++)
		nc[jc] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	nd = (unsigned char *)&p;
	for (jd = 0; jd < 4; jd++)
		nd[jd] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	return ret;
}

/* Builds message `type`, connects, sends header and body through the transport and
 * returns the bytes written; the buffers are wiped, and on error the connection is closed. */
int _sce_dnas1_send_message(int type, unsigned char *msg, int last)
{
	int ret;
	int i;
	int i2;
	unsigned char *src;
	unsigned char *dst;
	unsigned char *p;
	unsigned char *q;
	unsigned char *na;
	int ja;
	unsigned char *nb;
	unsigned int jb;
	unsigned char *nc;
	unsigned int jc;
	unsigned char *nd;
	int jd;
	unsigned char *ne;
	unsigned int je;
	unsigned char *nf;
	unsigned int jf;

	ret = dnas1_build_message(type, msg, last);
	if (ret < 0)
		return ret;
	if (_sce_dnas1_abort_called() > 0)
		return SCE_DNAS_ERR_ABORTED;
	sce_sema_signalsema(_sce_dnas1_common.io_sema);
	ret = _sce_dnas1_common.net.connect();
	sce_sema_pollsema(_sce_dnas1_common.io_sema);
	if (ret < 0)
		goto err;

	dst = _sce_dnas1_common.send_buf;
	src = _sce_dnas1_common.hdr_buf;
	for (i = 0; i < _sce_dnas1_common.hdr_len; i++)
		dst[i] = src[i];

	q = _sce_dnas1_common.data_buf;
	p = _sce_dnas1_common.send_buf + _sce_dnas1_common.hdr_len;
	_sce_dnas1_common.send_len = _sce_dnas1_common.hdr_len;
	for (i2 = 0; i2 < _sce_dnas1_common.data_len; i2++)
		p[i2] = q[i2];
	_sce_dnas1_common.send_len = _sce_dnas1_common.send_len + _sce_dnas1_common.data_len;

	na = _sce_dnas1_common.hdr_buf;
	for (ja = 0; ja < SCE_DNAS1_HTTP_HDR_SIZE; ja++)
		na[ja] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	nb = _sce_dnas1_common.data_buf;
	for (jb = 0; jb < SCE_DNAS1_MSG_SIZE; jb++)
		nb[jb] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);

	sce_sema_signalsema(_sce_dnas1_common.io_sema);
	ret = _sce_dnas1_common.net.write(_sce_dnas1_common.send_buf, _sce_dnas1_common.send_len,
	    _sce_dnas1_common.write_arg);
	sce_sema_pollsema(_sce_dnas1_common.io_sema);
	if (ret < 0)
		goto err;
	if (ret != _sce_dnas1_common.send_len) {
		ret = SCE_DNAS_ERR_IO;
		goto err;
	}
	nc = _sce_dnas1_common.send_buf;
	for (jc = 0; jc < SCE_DNAS1_SEND_SIZE; jc++)
		nc[jc] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	return ret;

err:
	nd = _sce_dnas1_common.hdr_buf;
	for (jd = 0; jd < SCE_DNAS1_HTTP_HDR_SIZE; jd++)
		nd[jd] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	ne = _sce_dnas1_common.data_buf;
	for (je = 0; je < SCE_DNAS1_MSG_SIZE; je++)
		ne[je] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	nf = _sce_dnas1_common.send_buf;
	for (jf = 0; jf < SCE_DNAS1_SEND_SIZE; jf++)
		nf[jf] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);
	sce_sema_signalsema(_sce_dnas1_common.io_sema);
	_sce_dnas1_common.net.disconnect();
	sce_sema_pollsema(_sce_dnas1_common.io_sema);
	return ret;
}
