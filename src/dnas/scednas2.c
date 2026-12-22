/*
 * sceDNAS2*: start of the DNAS2 module thread, sceDNAS2Init, the
 * sceDNAS2Auth* calls, Shutdown, Abort, GetStatus and the proxy settings.
 */

#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

#include "dnas_err.h"
#include "dnas1core.h"
#include "dnas/auth/identity.h"
#include "dnas_pwrap.h"
#include "scednas1_state.h"
#include "scednas2.h"

#include <string.h>
#include "dnas_prot.h"
#include "thread/scesema.h"

/* The DNAS state blob shared by the DNAS1 and DNAS2 code; the module-ready
   flag below is private to the sceDNAS2* functions of this file. */
sce_dnas1_state _sce_dnas1_common;
/* Library identification string. */
static char dnas2_libid[16] = "PsIIlibdnas2....";
static int g_dnas2Ready = 0;

/* Starts the module thread with default attributes (priority and stack size
 * are not applied), keeping its id in the common blob. */
static int DNAS2StartThread2(void *(*fn)(void *), int unused, int stackSize, int priority, void *arg)
{
	pthread_attr_t attr;
	int r;

	r = pthread_attr_init(&attr);
	if (r < 0) {
		perror("pthread_attr_init():");
		return r;
	}
	r = pthread_create(&_sce_dnas1_common.thread, &attr, fn, arg);
	if (r < 0) {
		perror("pthread_create:");
		goto destroy;
	}
	r = pthread_detach(_sce_dnas1_common.thread);
	if (r == 0)
		return 0;
	perror("pthread_detach:");
destroy:
	pthread_attr_destroy(&attr);
	return r;
}

/* The buffers of the core thread. The two for the message have a byte to spare. */
static unsigned char dnas2_hdrbuf[SCE_DNAS1_HTTP_HDR_SIZE];
static unsigned char dnas2_databuf[SCE_DNAS1_MSG_SIZE + 1];
/* Header and data buffer back to back. */
static unsigned char dnas2_workbuf[SCE_DNAS1_SEND_SIZE + 1];

static inline void dnas2_bzero(void *buf, unsigned int n)
{
	unsigned char *p = (unsigned char *)buf;
	unsigned int i;

	for (i = 0; i < n; i++)
		p[i] = 0;
}

/*
 * DNAS2InitSub, the body of sceDNAS2Init: validates the initial error code
 * (0, or negative down to the last reason of the server) and the ready
 * flag, clears the common blob, stores pass phrase and auth data, opens the auth
 * module (dnas2_auth_open), fills the netglue table, creates the eight core
 * semaphores, chooses the server, installs the three message buffers, makes the
 * state machine idle and starts the core thread, waiting for its result. On
 * error the thread and the semaphores already created are deleted.
 */
static int DNAS2InitSub(DNAS2InitConf *conf, int priority, int stackSize, int server, int err, int reserved, int unused)
{
	SemaParam sp;
	char *gate;
	char *ts;
	unsigned char *p;
	unsigned int i;
	int rc;
	int r;

	if (err < SCE_DNAS_ERR_NG_BASE - 255 || err > 0)
		return SCE_DNAS2_ERR_DEBUG_ERROR;
	if (g_dnas2Ready > 0)
		return SCE_DNAS2_ERR_ALREADY_INIT;

	p = (unsigned char *)&_sce_dnas1_common;
	for (i = 0; i < sizeof(_sce_dnas1_common); i++)
		p[i] = 0;
	g_dnas2Ready = 1;

	_sce_dnas1_set_pass_phrase(conf->pass_phrase);
	_sce_dnas1_set_auth_data(conf->auth_data);
	_sce_dnas1_common.unk_00418 = reserved;
	r = dnas2_auth_open(_sce_dnas1_common.auth_data);
	if (r < 0)
		return r;
	_sce_dnas1_common.action.word = (_sce_dnas1_common.action.word & ~1) | ((unsigned short)conf->line_type & 1);
	_sce_dnas2_init_netglue_table((void **)&_sce_dnas1_common.net);

	dnas2_bzero(&sp, sizeof(sp));
	sp.initCount = 0;
	sp.maxCount = 1;
	rc = sce_sema_createsema(&sp);
	_sce_dnas1_common.ready_sema = rc;
	if (rc < 0)
		goto rc_fail;
	dnas2_bzero(&sp, sizeof(sp));
	sp.initCount = 0;
	sp.maxCount = 1;
	rc = sce_sema_createsema(&sp);
	_sce_dnas1_common.wakeup_sema = rc;
	if (rc < 0)
		goto rc_fail;
	dnas2_bzero(&sp, sizeof(sp));
	sp.initCount = 0;
	sp.maxCount = 1;
	rc = sce_sema_createsema(&sp);
	_sce_dnas1_common.data_sema = rc;
	if (rc < 0)
		goto rc_fail;
	dnas2_bzero(&sp, sizeof(sp));
	sp.initCount = 1;
	sp.maxCount = 1;
	rc = sce_sema_createsema(&sp);
	_sce_dnas1_common.lock_sema = rc;
	if (rc < 0)
		goto rc_fail;
	dnas2_bzero(&sp, sizeof(sp));
	sp.initCount = 0;
	sp.maxCount = 1;
	rc = sce_sema_createsema(&sp);
	_sce_dnas1_common.exit_sema = rc;
	if (rc < 0)
		goto rc_fail;
	dnas2_bzero(&sp, sizeof(sp));
	sp.initCount = 0;
	sp.maxCount = 1;
	rc = sce_sema_createsema(&sp);
	_sce_dnas1_common.io_sema = rc;
	if (rc < 0)
		goto rc_fail;
	dnas2_bzero(&sp, sizeof(sp));
	sp.initCount = 0;
	sp.maxCount = 1;
	rc = sce_sema_createsema(&sp);
	_sce_dnas1_common.idle_sema = rc;
	if (rc < 0)
		goto rc_fail;
	dnas2_bzero(&sp, sizeof(sp));
	sp.initCount = 0;
	sp.maxCount = 1;
	rc = sce_sema_createsema(&sp);
	_sce_dnas1_common.abort_sema = rc;
	if (rc < 0)
		goto rc_fail;

	if (server > 0)
		_sce_dnas1_common.server_kind = server;
	if (err != 0)
		_sce_dnas1_common.debug_error = err;
	_sce_dnas1_common.proxy_enabled = 0;

	SCE_DNAS1_PROT_BEGIN();
	gate = SCE_DNAS_STR("gate1.jp.dnas.playstation.org");
	ts = SCE_DNAS_STR("ts01.jp.dnas.playstation.org");
	if (_sce_dnas1_common.server_kind > 0)
		strncpy(_sce_dnas1_common.server, ts, 512);
	else
		strncpy(_sce_dnas1_common.server, gate, 512);
	SCE_DNAS1_PROT_END();

	_sce_dnas1_common.hdr_buf = dnas2_hdrbuf;
	_sce_dnas1_common.data_buf = dnas2_databuf;
	_sce_dnas1_common.send_buf = dnas2_workbuf;
	if (_sce_dnas1_set_state(SCE_DNAS1_STATE_IDLE, -1, 0) < 0) {
		r = SCE_DNAS_ERR_IO;
		goto fail;
	}
	r = DNAS2StartThread2((void *(*)(void *))_sce_dnas1_core_loop, 0, stackSize, priority, 0);
	if (r < 0)
		goto fail;
	sce_sema_waitsema(_sce_dnas1_common.ready_sema);
	rc = _sce_dnas1_common.result;
	if (rc < 0)
		goto rc_fail;
	return 0;

rc_fail:
	r = rc;
fail:
	if (_sce_dnas1_common.thread != 0)
		pthread_cancel(_sce_dnas1_common.thread);
	if (_sce_dnas1_common.ready_sema > 0)
		sce_sema_deletesema(_sce_dnas1_common.ready_sema);
	if (_sce_dnas1_common.wakeup_sema > 0)
		sce_sema_deletesema(_sce_dnas1_common.wakeup_sema);
	if (_sce_dnas1_common.data_sema > 0)
		sce_sema_deletesema(_sce_dnas1_common.data_sema);
	if (_sce_dnas1_common.lock_sema > 0)
		sce_sema_deletesema(_sce_dnas1_common.lock_sema);
	if (_sce_dnas1_common.exit_sema > 0)
		sce_sema_deletesema(_sce_dnas1_common.exit_sema);
	if (_sce_dnas1_common.io_sema > 0)
		sce_sema_deletesema(_sce_dnas1_common.io_sema);
	if (_sce_dnas1_common.idle_sema > 0)
		sce_sema_deletesema(_sce_dnas1_common.idle_sema);
	if (_sce_dnas1_common.abort_sema > 0)
		sce_sema_deletesema(_sce_dnas1_common.abort_sema);
	return r;
}

/* Forwards to DNAS2InitSub, with zeros as 6th and 7th arguments. */
int sceDNAS2Init(DNAS2InitConf *conf, int priority, int stackSize, int server, int err)
{
	return DNAS2InitSub(conf, priority, stackSize, server, err, 0, 0);
}

int sceDNAS2AuthInstall(void)
{
	sce_dnas1_state *ctx = &_sce_dnas1_common;
	sce_dnas1_status *req = &_sce_dnas1_common.status;
	int r;

	if (g_dnas2Ready == 0)
		return SCE_DNAS2_ERR_NOT_INIT;

	r = dnas2_auth_has_access_flag();
	if (r > 0) {
		r = dnas2_auth_check_record();
		if (r < 0)
			return r;
		if (r == 0)
			return SCE_DNAS_ERR_HDD_BINDING;
	} else if (r < 0) {
		return r;
	}

	if (_sce_dnas1_core_in_sleep() == 0)
		return SCE_DNAS2_ERR_IN_COMM;

	ctx->action.bits.purpose = SCE_DNAS1_PURPOSE_INSTALL;
	ctx->action.bits.category = SCE_DNAS1_CATEGORY_NONE;

	r = dnas2_auth_has_access_flag();
	if (r > 0) {
		if (_sce_dnas1_common.mode & SCE_DNAS1_MODE_DIFFERENT_HDD)
			ctx->action.bits.registered = SCE_DNAS1_NOT_REGISTERED;
		else
			ctx->action.bits.registered = SCE_DNAS1_REGISTERED;
	} else {
		if (r != 0)
			return r;
		ctx->action.bits.registered = SCE_DNAS1_NOT_REGISTERED;
	}

	ctx->last = 1;
	sce_sema_waitsema(_sce_dnas1_common.lock_sema);
	req->code = SCE_DNAS2_STATUS_INSTALL;
	req->progress = SCE_DNAS2_PROGRESS_CONNECT;
	sce_sema_signalsema(_sce_dnas1_common.lock_sema);
	_sce_dnas1_core_wakeup();
	return 0;
}

int sceDNAS2AuthDataDownload(DNAS2DownloadReq *p)
{
	sce_dnas1_state *ctx = &_sce_dnas1_common;
	sce_dnas1_status *req = &_sce_dnas1_common.status;
	int r;

	if (g_dnas2Ready == 0)
		return SCE_DNAS2_ERR_NOT_INIT;

	r = dnas2_auth_has_access_flag();
	if (r > 0) {
		r = dnas2_auth_check_record();
		if (r < 0)
			return r;
		if (r == 0)
			return SCE_DNAS_ERR_HDD_BINDING;
	} else if (r < 0) {
		return r;
	}

	if (_sce_dnas1_core_in_sleep() == 0)
		return SCE_DNAS2_ERR_IN_COMM;

	if (p->slot > SCE_DNAS2_SLOT_MAX)
		return SCE_DNAS2_ERR_SLOT;

	ctx->dl_req = p;
	ctx->action.bits.purpose = SCE_DNAS1_PURPOSE_DOWNLOAD;
	ctx->action.bits.category = SCE_DNAS1_CATEGORY_DOWNLOAD;

	r = dnas2_auth_has_access_flag();
	if (r > 0) {
		if (_sce_dnas1_common.mode & SCE_DNAS1_MODE_DIFFERENT_HDD)
			ctx->action.bits.registered = SCE_DNAS1_NOT_REGISTERED;
		else
			ctx->action.bits.registered = SCE_DNAS1_REGISTERED;
	} else {
		if (r != 0)
			return r;
		ctx->action.bits.registered = SCE_DNAS1_NOT_REGISTERED;
	}

	ctx->last = 1;
	sce_sema_waitsema(_sce_dnas1_common.lock_sema);
	req->code = SCE_DNAS2_STATUS_DOWNLOAD;
	req->progress = SCE_DNAS2_PROGRESS_CONNECT;
	sce_sema_signalsema(_sce_dnas1_common.lock_sema);
	_sce_dnas1_core_wakeup();
	_sce_dnas1_incr_data_wait();
	return 0;
}

int sceDNAS2AuthDataDownload2(DNAS2DownloadReq *p, int last)
{
	sce_dnas1_state *ctx = &_sce_dnas1_common;
	sce_dnas1_status *req = &_sce_dnas1_common.status;
	int r;

	if (g_dnas2Ready == 0)
		return SCE_DNAS2_ERR_NOT_INIT;

	r = dnas2_auth_has_access_flag();
	if (r > 0) {
		r = dnas2_auth_check_record();
		if (r < 0)
			return r;
		if (r == 0)
			return SCE_DNAS_ERR_HDD_BINDING;
	} else if (r < 0) {
		return r;
	}

	if (_sce_dnas1_core_in_sleep() > 0) {
		if (p->slot > SCE_DNAS2_SLOT_MAX)
			return SCE_DNAS2_ERR_SLOT;

		ctx->dl_req = p;
		ctx->action.bits.purpose = SCE_DNAS1_PURPOSE_DOWNLOAD;
		ctx->action.bits.category = SCE_DNAS1_CATEGORY_DOWNLOAD;

		r = dnas2_auth_has_access_flag();
		if (r > 0) {
			if (_sce_dnas1_common.mode & SCE_DNAS1_MODE_DIFFERENT_HDD)
				ctx->action.bits.registered = SCE_DNAS1_NOT_REGISTERED;
			else
				ctx->action.bits.registered = SCE_DNAS1_REGISTERED;
		} else {
			if (r != 0)
				return r;
			ctx->action.bits.registered = SCE_DNAS1_NOT_REGISTERED;
		}

		ctx->last = last;
		sce_sema_waitsema(_sce_dnas1_common.lock_sema);
		req->code = SCE_DNAS2_STATUS_DOWNLOAD;
		req->progress = SCE_DNAS2_PROGRESS_CONNECT;
		sce_sema_signalsema(_sce_dnas1_common.lock_sema);
		_sce_dnas1_core_wakeup();
		_sce_dnas1_incr_data_wait();
	} else if (_sce_dnas1_core_in_data() > 0) {
		if (p->slot > SCE_DNAS2_SLOT_MAX)
			return SCE_DNAS2_ERR_SLOT;

		ctx->dl_req = p;
		ctx->action.bits.category = SCE_DNAS1_CATEGORY_DOWNLOAD;
		ctx->last = last;
		sce_sema_waitsema(_sce_dnas1_common.lock_sema);
		req->code = SCE_DNAS2_STATUS_DOWNLOAD;
		req->progress = SCE_DNAS2_PROGRESS_AUTHENTICATED;
		sce_sema_signalsema(_sce_dnas1_common.lock_sema);
		_sce_dnas1_incr_data_wait();
	} else {
		return SCE_DNAS2_ERR_IN_COMM;
	}
	return 0;
}

int sceDNAS2AuthGetUniqueID(void *p)
{
	sce_dnas1_state *ctx = &_sce_dnas1_common;
	sce_dnas1_status *req = &_sce_dnas1_common.status;
	int r;

	if (g_dnas2Ready == 0)
		return SCE_DNAS2_ERR_NOT_INIT;

	r = dnas2_auth_has_access_flag();
	if (r > 0) {
		r = dnas2_auth_check_record();
		if (r < 0)
			return r;
		if (r == 0)
			return SCE_DNAS_ERR_HDD_BINDING;
	} else if (r < 0) {
		return r;
	}

	if (_sce_dnas1_core_in_sleep() == 0)
		return SCE_DNAS2_ERR_IN_COMM;

	ctx->uid_buf = p;
	ctx->action.bits.purpose = SCE_DNAS1_PURPOSE_UNIQUE_ID;
	ctx->action.bits.category = SCE_DNAS1_CATEGORY_NONE;

	r = dnas2_auth_has_access_flag();
	if (r > 0) {
		if (_sce_dnas1_common.mode & SCE_DNAS1_MODE_DIFFERENT_HDD)
			ctx->action.bits.registered = SCE_DNAS1_NOT_REGISTERED;
		else
			ctx->action.bits.registered = SCE_DNAS1_REGISTERED;
	} else {
		if (r != 0)
			return r;
		ctx->action.bits.registered = SCE_DNAS1_NOT_REGISTERED;
	}

	ctx->last = 1;
	sce_sema_waitsema(_sce_dnas1_common.lock_sema);
	req->code = SCE_DNAS2_STATUS_UNIQUE_ID;
	req->progress = SCE_DNAS2_PROGRESS_CONNECT;
	sce_sema_signalsema(_sce_dnas1_common.lock_sema);
	_sce_dnas1_core_wakeup();
	_sce_dnas1_incr_data_wait();
	return 0;
}

/*
 * Closes the DNAS2 session: wakes the core, cancels its thread, deletes the eight
 * semaphores, then overwrites the whole context with random bytes before
 * clearing the ready flag.
 */
int sceDNAS2Shutdown(void)
{
	unsigned char *p;
	unsigned int i;
	int r;

	if (g_dnas2Ready == 0)
		return 0;

	if (_sce_dnas1_common.shutdown > 0)
		return 0;

	sce_sema_waitsema(_sce_dnas1_common.idle_sema);
	sce_sema_signalsema(_sce_dnas1_common.idle_sema);

	if (_sce_dnas1_core_in_sleep() == 0)
		return SCE_DNAS2_ERR_IN_COMM;

	_sce_dnas1_common.shutdown = 1;

	if (_sce_dnas1_core_in_sleep() > 0)
		_sce_dnas1_core_wakeup();
	else if (_sce_dnas1_core_in_data() > 0)
		_sce_dnas1_incr_data_wait();

	sce_sema_waitsema(_sce_dnas1_common.exit_sema);
	if (_sce_dnas1_common.thread != 0)
		pthread_cancel(_sce_dnas1_common.thread);
	dnas2_auth_close();

	r = sce_sema_deletesema(_sce_dnas1_common.ready_sema);
	if (r != _sce_dnas1_common.ready_sema)
		return r;
	r = sce_sema_deletesema(_sce_dnas1_common.wakeup_sema);
	if (r != _sce_dnas1_common.wakeup_sema)
		return r;
	r = sce_sema_deletesema(_sce_dnas1_common.data_sema);
	if (r != _sce_dnas1_common.data_sema)
		return r;
	r = sce_sema_deletesema(_sce_dnas1_common.lock_sema);
	if (r != _sce_dnas1_common.lock_sema)
		return r;
	r = sce_sema_deletesema(_sce_dnas1_common.exit_sema);
	if (r != _sce_dnas1_common.exit_sema)
		return r;
	r = sce_sema_deletesema(_sce_dnas1_common.io_sema);
	if (r != _sce_dnas1_common.io_sema)
		return r;
	r = sce_sema_deletesema(_sce_dnas1_common.idle_sema);
	if (r != _sce_dnas1_common.idle_sema)
		return r;
	r = sce_sema_deletesema(_sce_dnas1_common.abort_sema);
	if (r != _sce_dnas1_common.abort_sema)
		return r;

	p = (unsigned char *)&_sce_dnas1_common;
	for (i = 0; i < sizeof(_sce_dnas1_common); i++)
		p[i] = (unsigned char)(rand() / 2147483648.0 * 256.0);

	g_dnas2Ready = 0;
	return 0;
}

/*
 * If the core is sleeping or in data transfer, checks that both semaphores
 * still have waiters and raises abort; otherwise raises abort and wakes
 * the waiter (signalsema) if pollsema succeeds, or sends signal 17 to the
 * core thread.
 */
int sceDNAS2Abort(void)
{
	SemaParam st;
	int r;

	if (g_dnas2Ready == 0)
		return SCE_DNAS2_ERR_NOT_INIT;

	if (_sce_dnas1_core_in_sleep() <= 0 && _sce_dnas1_core_in_data() <= 0)
		goto notSleeping;

	r = ReferSemaStatus(_sce_dnas1_common.wakeup_sema, &st);
	if (r < 0)
		return r;
	if (st.currentCount == 0)
		return SCE_DNAS2_ERR_NOT_IN_COMM;
	r = ReferSemaStatus(_sce_dnas1_common.data_sema, &st);
	if (r < 0)
		return r;
	if (st.currentCount == 0)
		return SCE_DNAS2_ERR_NOT_IN_COMM;
	sce_sema_waitsema(_sce_dnas1_common.lock_sema);
	_sce_dnas1_common.abort = 1;
	sce_sema_signalsema(_sce_dnas1_common.lock_sema);
	return 0;

notSleeping:
	sce_sema_waitsema(_sce_dnas1_common.lock_sema);
	_sce_dnas1_common.abort = 1;
	sce_sema_signalsema(_sce_dnas1_common.lock_sema);
	if (sce_sema_pollsema(_sce_dnas1_common.io_sema) < 0)
		return 0;
	if (_sce_dnas1_common.in_connect <= 0) {
		pthread_kill(_sce_dnas1_common.thread, SIGUSR2);
		return 0;
	}
	sce_sema_signalsema(_sce_dnas1_common.abort_sema);
	return 0;
}

/* Copies the status of the request in flight to *out, leaving out->reserved as it was. */
int sceDNAS2GetStatus(DNAS2Status *out)
{
	unsigned char *dst;
	const unsigned char *src;
	int saved;
	unsigned int i;

	dst = (unsigned char *)out;
	saved = out->reserved;

	if (!g_dnas2Ready)
		return SCE_DNAS2_ERR_NOT_INIT;

	src = (unsigned char *)&_sce_dnas1_common.status;
	for (i = 0; i < 16; i++)
		dst[i] = src[i];

	out->reserved = saved;

	return 0;
}

/* Copy the proxy host name into the common block (512 bytes at +516). */
#define DNAS2_PROXY_SETHOST(h) \
    do { strncpy(_sce_dnas1_common.proxy_host, (h), 512); } while (0)

int sceDNAS2SetProxy(int enabled, char *hostIn, unsigned short port)
{
	if (!g_dnas2Ready)
		return SCE_DNAS2_ERR_NOT_INIT;

	if (enabled == 1) {
		DNAS2_PROXY_SETHOST(hostIn);
		_sce_dnas1_common.proxy_port = port;

		if (_sce_dnas1_common.proxy_host[511] != 0)
			return SCE_DNAS2_ERR_PROXY_HOST;

		_sce_dnas1_common.proxy_enabled = enabled;
	} else {
		_sce_dnas1_common.proxy_enabled = 0;
	}

	return 0;
}

int sceDNAS2GetProxy(int *enabledOut, char *hostOut, int maxLen, short *portOut)
{
	int val;

	if (!g_dnas2Ready)
		return SCE_DNAS2_ERR_NOT_INIT;

	val = _sce_dnas1_common.proxy_enabled;
	if (val != 0) {
		*enabledOut = val;
		strncpy(hostOut, _sce_dnas1_common.proxy_host, maxLen);
		*portOut = _sce_dnas1_common.proxy_port;
	} else {
		*enabledOut = 0;
	}

	return 0;
}
