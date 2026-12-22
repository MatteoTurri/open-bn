/*
 * DNAS1 core: the client state machine (_sce_dnas1_core_loop), state
 * changes, and checks on the action block.
 */

#include <signal.h>
#include <stdlib.h>

#include "dnas_err.h"
#include "dnas1core.h"
#include "dnas1msg.h"
#include "dnas1recv.h"
#include "scednas1_state.h"
#include "scednas2.h"
#include "thread/scesema.h"

/* The sub_code of an operation of the given type that ended, with the verdicts of the server. */
static inline int dnas1_subcode(int type)
{
	return SCE_DNAS2_SUBCODE(type, _sce_dnas1_common.auth_result, _sce_dnas1_common.reg_result,
	           _sce_dnas1_common.inst_result)
	    & SCE_DNAS2_SUBCODE_MASK;
}

static void dnas1_sighandler(int sig)
{}

/* Clears the session id, takes idle_sema and makes the state machine idle: stopped if
 * `abort`, else with the result of the current state. */
static int dnas1_reset_state(int arg, int abort)
{
	unsigned char *p;
	unsigned int i;

	p = _sce_dnas1_common.session_id;
	for (i = 0; i < SCE_DNAS1_SESSION_ID_SIZE; i++)
		p[i] = 0;
	sce_sema_waitsema(_sce_dnas1_common.idle_sema);
	return _sce_dnas1_set_state(SCE_DNAS1_STATE_IDLE, abort ? -1 : _sce_dnas1_common.state, arg);
}

static void dnas1_shutdown(void)
{
	dnas1_reset_state(0, 1);
	sce_sema_pollsema(_sce_dnas1_common.data_sema);
	sce_sema_waitsema(_sce_dnas1_common.lock_sema);
	_sce_dnas1_common.abort = 0;
	sce_sema_signalsema(_sce_dnas1_common.lock_sema);
}

/* Moves to newstate and updates the status; returns -1 without changing the state if the current
 * one does not lead there (IDLE, ERROR and NET_ERROR can follow any state). Only
 * SCE_DNAS1_STATE_IDLE uses the other arguments: ended is the state whose outcome goes into the
 * status, or negative if the request was stopped, and arg the error of the two error states; a
 * state without an outcome is refused with -1. */
int _sce_dnas1_set_state(int newstate, int ended, int arg)
{
	sce_dnas1_status *st;
	int ret = 0;

	st = &_sce_dnas1_common.status;
	sce_sema_waitsema(_sce_dnas1_common.lock_sema);
	switch (newstate) {
	case SCE_DNAS1_STATE_IDLE:
		if (ended < 0) {
			st->code = SCE_DNAS2_STATUS_STOPPED;
			st->sub_code = 0;
		} else if (ended == SCE_DNAS1_STATE_ERROR || ended == SCE_DNAS1_STATE_NET_ERROR) {
			if (ended == SCE_DNAS1_STATE_ERROR)
				st->code = SCE_DNAS2_STATUS_ERROR;
			else if (ended == SCE_DNAS1_STATE_NET_ERROR)
				st->code = SCE_DNAS2_STATUS_NET_ERROR;
			st->sub_code = arg;
		} else {
			int type;

			switch (ended) {
			case SCE_DNAS1_STATE_RECV_AUTH_RESULT:
				type = SCE_DNAS2_TYPE_AUTH;
				st->code = SCE_DNAS2_STATUS_DONE;
				break;
			case SCE_DNAS1_STATE_RECV_RECORD_RESULT:
				type = SCE_DNAS2_TYPE_RECORD;
				st->code = SCE_DNAS2_STATUS_DONE;
				break;
			case SCE_DNAS1_STATE_RECV_DOWN_RESULT:
				type = SCE_DNAS2_TYPE_DOWNLOAD;
				st->code = SCE_DNAS2_STATUS_DONE;
				break;
			case SCE_DNAS1_STATE_RECV_ID_RESULT:
				type = SCE_DNAS2_TYPE_UNIQUE_ID;
				st->code = SCE_DNAS2_STATUS_DONE;
				break;
			default:
				ret = -1;
				goto out;
			}
			st->sub_code = dnas1_subcode(type);
		}
		st->progress = SCE_DNAS2_PROGRESS_NONE;
		break;
	case SCE_DNAS1_STATE_SEND_CONNECT:
		if (_sce_dnas1_common.state != SCE_DNAS1_STATE_IDLE) {
			ret = -1;
			goto out;
		}
		break;
	case SCE_DNAS1_STATE_RECV_CHALLENGE:
		if (_sce_dnas1_common.state != SCE_DNAS1_STATE_SEND_CONNECT) {
			ret = -1;
			goto out;
		}
		break;
	case SCE_DNAS1_STATE_SEND_ANSWER:
		if (_sce_dnas1_common.state != SCE_DNAS1_STATE_RECV_CHALLENGE) {
			ret = -1;
			goto out;
		}
		st->progress = SCE_DNAS2_PROGRESS_CHALLENGE;
		break;
	case SCE_DNAS1_STATE_RECV_AUTH_RESULT:
		if (_sce_dnas1_common.state != SCE_DNAS1_STATE_SEND_ANSWER) {
			ret = -1;
			goto out;
		}
		break;
	case SCE_DNAS1_STATE_SEND_DOWN_REQUEST:
		switch (_sce_dnas1_common.state) {
		case SCE_DNAS1_STATE_RECV_AUTH_RESULT:
			st->progress = SCE_DNAS2_PROGRESS_AUTHENTICATED;
			break;
		case SCE_DNAS1_STATE_RECV_DOWN_RESULT:
			st->code = SCE_DNAS2_STATUS_DATA_READY;
			st->progress = SCE_DNAS2_PROGRESS_DATA_READY;
			st->sub_code = dnas1_subcode(SCE_DNAS2_TYPE_DOWNLOAD);
			break;
		default:
			ret = -1;
			goto out;
		}
		break;
	case SCE_DNAS1_STATE_RECV_DOWN_RESULT:
		if (_sce_dnas1_common.state != SCE_DNAS1_STATE_SEND_DOWN_REQUEST) {
			ret = -1;
			goto out;
		}
		st->progress = SCE_DNAS2_PROGRESS_DOWNLOAD;
		break;
	case SCE_DNAS1_STATE_SEND_ID_REQUEST:
		if (_sce_dnas1_common.state != SCE_DNAS1_STATE_RECV_AUTH_RESULT) {
			ret = -1;
			goto out;
		}
		st->progress = SCE_DNAS2_PROGRESS_AUTHENTICATED;
		break;
	case SCE_DNAS1_STATE_RECV_ID_RESULT:
		if (_sce_dnas1_common.state != SCE_DNAS1_STATE_SEND_ID_REQUEST) {
			ret = -1;
			goto out;
		}
		st->progress = SCE_DNAS2_PROGRESS_UNIQUE_ID;
		break;
	case SCE_DNAS1_STATE_SEND_RECORD:
		if (_sce_dnas1_common.state != SCE_DNAS1_STATE_RECV_AUTH_RESULT) {
			ret = -1;
			goto out;
		}
		st->progress = SCE_DNAS2_PROGRESS_AUTHENTICATED;
		break;
	case SCE_DNAS1_STATE_RECV_RECORD_RESULT:
		if (_sce_dnas1_common.state != SCE_DNAS1_STATE_SEND_RECORD) {
			ret = -1;
			goto out;
		}
		st->progress = SCE_DNAS2_PROGRESS_RECORD;
		break;
	}
	_sce_dnas1_common.state = newstate;
out:
	sce_sema_signalsema(_sce_dnas1_common.lock_sema);
	return ret;
}

/* 1 if the core thread is idle, waiting for a wakeup. */
int _sce_dnas1_core_in_sleep(void)
{
	return _sce_dnas1_common.idle_waiters > 0;
}

/* 1 if the core thread is waiting for the next data step. */
int _sce_dnas1_core_in_data(void)
{
	return _sce_dnas1_common.data_waiters > 0;
}

/* Wakes the idle core thread. */
int _sce_dnas1_core_wakeup(void)
{
	sce_sema_signalsema(_sce_dnas1_common.wakeup_sema);
	return 0;
}

/* Lets the core thread waiting for data go on. */
int _sce_dnas1_incr_data_wait(void)
{
	sce_sema_signalsema(_sce_dnas1_common.data_sema);
	return 0;
}

/* Compares the "purpose" field (bits 11..13 of the first halfword of the
 * action block) with `purpose`, then overwrites the first two bytes of the
 * local copy with random bytes. */
int _sce_dnas1_check_action_purpose(int purpose)
{
	unsigned char buf[16];
	unsigned char *p;
	unsigned int i;
	int ret;
	int t;

	p = buf;
	_sce_dnas1_get_action_field(p);

	t = ((*(unsigned short *)p >> 11) & 7) ^ purpose;
	ret = t == 0;

	for (i = 0; i < 2; i++)
		p[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);

	return ret;
}

/* Same as _sce_dnas1_check_action_purpose on the "category" field (bits 8..10). */
static int dnas1_check_action_category(int category)
{
	unsigned char buf[16];
	unsigned char *p;
	unsigned int i;
	int ret;
	int t;

	p = buf;
	_sce_dnas1_get_action_field(p);

	t = ((*(unsigned short *)p >> 8) & 7) ^ category;
	ret = t == 0;

	for (i = 0; i < 2; i++)
		p[i] = (unsigned char)((double)rand() * (1.0 / 2147483648.0) * 256.0);

	return ret;
}

/* 1 if a shutdown was requested. */
static int dnas1_shutdown_called(void)
{
	return _sce_dnas1_common.shutdown > 0;
}

/* 1 if an abort was requested. */
int _sce_dnas1_abort_called(void)
{
	return _sce_dnas1_common.abort > 0;
}

/* Body of the core thread: installs the signal handler, runs the three setup
 * hooks, then drives the state machine (send and receive of each message
 * type) until it finishes, aborts or fails; the exit code goes to result. */
int _sce_dnas1_core_loop(void)
{
	struct sigaction act;
	struct sigaction oldact;
	int ret;
	int rc;
	unsigned char *p;
	unsigned int i;

	ret = 0;
	p = (unsigned char *)&act;
	for (i = 0; i < sizeof(act); i++)
		p[i] = 0;
	act.sa_handler = dnas1_sighandler;
	sigaction(SIGUSR2, &act, &oldact);

	rc = _sce_dnas1_common.net.ctx_new();
	if (rc < 0) {
		_sce_dnas1_common.result = rc;
		sce_sema_signalsema(_sce_dnas1_common.ready_sema);
		return rc;
	}
	rc = _sce_dnas1_common.net.set_host(_sce_dnas1_common.server, 443);
	if (rc < 0) {
		_sce_dnas1_common.result = rc;
		sce_sema_signalsema(_sce_dnas1_common.ready_sema);
		return rc;
	}
	rc = _sce_dnas1_common.net.set_flag(1);
	if (rc < 0) {
		_sce_dnas1_common.result = rc;
		sce_sema_signalsema(_sce_dnas1_common.ready_sema);
		return rc;
	}
	_sce_dnas1_common.core_started = 1;

	for (;;) {
		switch (_sce_dnas1_common.state) {
		case SCE_DNAS1_STATE_IDLE:
			sce_sema_waitsema(_sce_dnas1_common.lock_sema);
			_sce_dnas1_common.idle_waiters++;
			sce_sema_signalsema(_sce_dnas1_common.lock_sema);
			sce_sema_signalsema(_sce_dnas1_common.idle_sema);
			sce_sema_signalsema(_sce_dnas1_common.ready_sema);
			sce_sema_waitsema(_sce_dnas1_common.wakeup_sema);
			sce_sema_waitsema(_sce_dnas1_common.lock_sema);
			_sce_dnas1_common.idle_waiters--;
			sce_sema_signalsema(_sce_dnas1_common.lock_sema);
			if (dnas1_shutdown_called() > 0)
				goto finish;
			if (_sce_dnas1_abort_called() > 0)
				goto onabort;
			if (_sce_dnas1_set_state(SCE_DNAS1_STATE_SEND_CONNECT, 0, 0) < 0)
				goto onerr107;
			break;
		case SCE_DNAS1_STATE_SEND_CONNECT:
			ret = _sce_dnas1_send_message(DNAS1_MSG_CONNECT, 0, 0);
			if (ret == SCE_DNAS_ERR_ABORTED)
				goto onabort;
			if (ret < 0)
				goto onerr;
			if (_sce_dnas1_set_state(SCE_DNAS1_STATE_RECV_CHALLENGE, 0, 0) < 0)
				goto onerr107;
			break;
		case SCE_DNAS1_STATE_RECV_CHALLENGE:
			ret = _sce_dnas1_recv_message(DNAS1_MSG_CHALLENGE, 0, 0);
			if (ret == SCE_DNAS_ERR_ABORTED)
				goto onabort;
			if (ret == SCE_DNAS_ERR_ALL_OK) {
				if (_sce_dnas1_set_state(SCE_DNAS1_STATE_IDLE, SCE_DNAS1_STATE_RECV_AUTH_RESULT, 0) < 0)
					goto onerr107;
				_sce_dnas1_common.inst_result = 1;
				_sce_dnas1_common.auth_result = 1;
				_sce_dnas1_common.reg_result = 2;
				_sce_dnas1_common.status.sub_code = SCE_DNAS2_SUBCODE(SCE_DNAS2_TYPE_AUTH, 1, 2, 1);
				break;
			}
			if (ret == SCE_DNAS_ERR_DIFFERENT_HDD) {
				_sce_dnas1_common.state = SCE_DNAS1_STATE_IDLE;
				_sce_dnas1_common.action.word &= ~SCE_DNAS1_ACTION_REGISTERED(3);
				if (_sce_dnas1_set_state(SCE_DNAS1_STATE_SEND_CONNECT, 0, 0) < 0)
					goto onerr107;
				break;
			}
			if (ret < 0)
				goto onerr;
			if (_sce_dnas1_set_state(SCE_DNAS1_STATE_SEND_ANSWER, 0, 0) < 0)
				goto onerr107;
			break;
		case SCE_DNAS1_STATE_SEND_ANSWER:
			if (_sce_dnas1_check_action_purpose(SCE_DNAS1_PURPOSE_INSTALL) == 0
			    && _sce_dnas1_check_action_purpose(SCE_DNAS1_PURPOSE_NET_START) == 0)
				ret = _sce_dnas1_send_message(DNAS1_MSG_ANSWER, 0, 0);
			else
				ret = _sce_dnas1_send_message(DNAS1_MSG_ANSWER, 0, _sce_dnas1_common.last);
			if (ret == SCE_DNAS_ERR_ABORTED)
				goto onabort;
			if (ret < 0)
				goto onerr;
			if (_sce_dnas1_set_state(SCE_DNAS1_STATE_RECV_AUTH_RESULT, 0, 0) < 0)
				goto onerr107;
			break;
		case SCE_DNAS1_STATE_RECV_AUTH_RESULT:
			if (_sce_dnas1_check_action_purpose(SCE_DNAS1_PURPOSE_INSTALL) == 0
			    && _sce_dnas1_check_action_purpose(SCE_DNAS1_PURPOSE_NET_START) == 0)
				ret = _sce_dnas1_recv_message(DNAS1_MSG_AUTH_RESULT, 0, 0);
			else
				ret = _sce_dnas1_recv_message(DNAS1_MSG_AUTH_RESULT, 0, 1);
			if (ret == SCE_DNAS_ERR_ABORTED)
				goto onabort;
			if (ret < 0)
				goto onerr;
			if (_sce_dnas1_check_action_purpose(SCE_DNAS1_PURPOSE_INSTALL) > 0
			    || _sce_dnas1_check_action_purpose(SCE_DNAS1_PURPOSE_NET_START) > 0) {
				dnas1_reset_state(0, 0);
				break;
			}
			if (_sce_dnas1_check_action_purpose(SCE_DNAS1_PURPOSE_DOWNLOAD) > 0) {
				if (_sce_dnas1_set_state(SCE_DNAS1_STATE_SEND_DOWN_REQUEST, 0, 0) < 0)
					goto onerr107;
				break;
			}
			if (_sce_dnas1_check_action_purpose(SCE_DNAS1_PURPOSE_UNIQUE_ID) > 0) {
				if (_sce_dnas1_set_state(SCE_DNAS1_STATE_SEND_ID_REQUEST, 0, 0) < 0)
					goto onerr107;
				break;
			}
			if (_sce_dnas1_check_action_purpose(SCE_DNAS1_PURPOSE_RECORD) <= 0)
				break;
			if (_sce_dnas1_set_state(SCE_DNAS1_STATE_SEND_RECORD, 0, 0) < 0)
				goto onerr107;
			break;
		case SCE_DNAS1_STATE_SEND_DOWN_REQUEST:
			sce_sema_waitsema(_sce_dnas1_common.lock_sema);
			_sce_dnas1_common.data_waiters++;
			sce_sema_signalsema(_sce_dnas1_common.lock_sema);
			sce_sema_waitsema(_sce_dnas1_common.data_sema);
			sce_sema_waitsema(_sce_dnas1_common.lock_sema);
			_sce_dnas1_common.data_waiters--;
			sce_sema_signalsema(_sce_dnas1_common.lock_sema);
			if (dnas1_shutdown_called() > 0)
				goto finish;
			if (_sce_dnas1_abort_called() > 0)
				goto onabort;
			if (dnas1_check_action_category(SCE_DNAS1_CATEGORY_DOWNLOAD) == 0)
				break;
			ret = _sce_dnas1_send_message(DNAS1_MSG_DOWN_REQUEST, _sce_dnas1_common.dl_req,
			    _sce_dnas1_common.last);
			if (ret == SCE_DNAS_ERR_ABORTED)
				goto onabort;
			if (ret < 0)
				goto onerr;
			if (_sce_dnas1_set_state(SCE_DNAS1_STATE_RECV_DOWN_RESULT, 0, 0) < 0)
				goto onerr107;
			break;
		case SCE_DNAS1_STATE_RECV_DOWN_RESULT:
			ret = _sce_dnas1_recv_message(DNAS1_MSG_DOWN_RESULT, _sce_dnas1_common.dl_req,
			    _sce_dnas1_common.last);
			if (ret == SCE_DNAS_ERR_ABORTED)
				goto onabort;
			if (ret < 0)
				goto onerr;
			if (_sce_dnas1_common.last > 0) {
				dnas1_reset_state(0, 0);
				break;
			}
			if (_sce_dnas1_set_state(SCE_DNAS1_STATE_SEND_DOWN_REQUEST, 0, 0) < 0)
				goto onerr107;
			break;
		case SCE_DNAS1_STATE_SEND_ID_REQUEST:
			ret = _sce_dnas1_send_message(DNAS1_MSG_ID_REQUEST, _sce_dnas1_common.uid_buf, 1);
			if (ret == SCE_DNAS_ERR_ABORTED)
				goto onabort;
			if (ret < 0)
				goto onerr;
			if (_sce_dnas1_set_state(SCE_DNAS1_STATE_RECV_ID_RESULT, 0, 0) < 0)
				goto onerr107;
			break;
		case SCE_DNAS1_STATE_RECV_ID_RESULT:
			ret = _sce_dnas1_recv_message(DNAS1_MSG_ID_RESULT, _sce_dnas1_common.uid_buf, 1);
			if (ret == SCE_DNAS_ERR_ABORTED)
				goto onabort;
			if (ret < 0)
				goto onerr;
			dnas1_reset_state(0, 0);
			break;
		case SCE_DNAS1_STATE_SEND_RECORD:
			ret = _sce_dnas1_send_message(DNAS1_MSG_RECORD, _sce_dnas1_common.msg_param, 1);
			if (ret == SCE_DNAS_ERR_ABORTED)
				goto onabort;
			if (ret < 0)
				goto onerr;
			if (_sce_dnas1_set_state(SCE_DNAS1_STATE_RECV_RECORD_RESULT, 0, 0) < 0)
				goto onerr107;
			break;
		case SCE_DNAS1_STATE_RECV_RECORD_RESULT:
			ret = _sce_dnas1_recv_message(DNAS1_MSG_RECORD_RESULT, _sce_dnas1_common.msg_param, 1);
			if (ret == SCE_DNAS_ERR_ABORTED) {
				dnas1_shutdown();
				break;
			}
			if (ret < 0)
				goto onerr;
			dnas1_reset_state(0, 0);
			break;
		case SCE_DNAS1_STATE_UNUSED:
			break;
		case SCE_DNAS1_STATE_ERROR:
		case SCE_DNAS1_STATE_NET_ERROR:
			dnas1_reset_state(ret, 0);
			break;
		}
		continue;
onabort:
		dnas1_shutdown();
		continue;
onerr107:
		ret = SCE_DNAS_ERR_IO;
onerr:
		if (ret >= -699 && ret <= -600) /* an error of the network layer */
			_sce_dnas1_set_state(SCE_DNAS1_STATE_NET_ERROR, 0, 0);
		else if (ret <= SCE_DNAS_ERR_HEADER) /* the first of the codes of DNAS */
			_sce_dnas1_set_state(SCE_DNAS1_STATE_ERROR, 0, 0);
		else
			_sce_dnas1_set_state(SCE_DNAS1_STATE_NET_ERROR, 0, 0);
		continue;
	}
finish:
	rc = _sce_dnas1_common.net.cleanup();
	sce_sema_signalsema(_sce_dnas1_common.exit_sema);
	sigaction(SIGUSR2, &oldact, 0);
	return rc;
}
