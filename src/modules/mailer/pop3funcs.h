/*
 * The steps of a POP3 session: each function of libscemail does one and returns the next Pop3Phase, -1 at the end or
 * on error.
 */

#ifndef MAILER_POP3FUNCS_H
#define MAILER_POP3FUNCS_H

extern "C" {
#include "pop.h"
}

typedef int (*Pop3Func)(SockInfo *sock, void *data);

/* The initializer of an array indexed by Pop3Phase. */
#define POP3_FUNCS \
	{ \
		pop3_greeting_recv, \
		pop3_getauth_user_send, \
		pop3_getauth_user_recv, \
		pop3_getauth_pass_send, \
		pop3_getauth_pass_recv, \
		pop3_getauth_apop_send, \
		pop3_getauth_apop_recv, \
		pop3_getrange_stat_send, \
		pop3_getrange_stat_recv, \
		pop3_getrange_last_send, \
		pop3_getrange_last_recv, \
		pop3_getrange_uidl_send, \
		pop3_getrange_uidl_recv, \
		pop3_getsize_list_send, \
		pop3_getsize_list_recv, \
		pop3_retr_send, \
		pop3_retr_recv, \
		pop3_delete_send, \
		pop3_delete_recv, \
		pop3_logout_send, \
		pop3_logout_recv, \
	}

#endif
