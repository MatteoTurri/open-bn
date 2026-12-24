/*
 * Sylpheed -- a GTK+ based, lightweight, and fast e-mail client
 * Copyright (C) 1999-2002 Hiroyuki Yamamoto
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 */
#line 1 "send.c"
#ifdef HAVE_CONFIG_H
#  include "config.h"
#endif

#include "defs.h"
#include "slib.h"
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include "intl.h"
#include "send.h"
#include "socket.h"
#include "smtp.h"
#include "folder.h"
#include "prefs_common.h"
#include "prefs_account.h"
#include "account.h"
#include "procmsg.h"
#include "procheader.h"
#include "utils.h"

#define SMTP_PORT	25
#if USE_SSL
#define SSMTP_PORT	465
#endif

static gint send_message_smtp		(PrefsAccount		*ac_prefs,
					 GSList			*to_list,
					 PFSFile		*fp);

static gint send_message_data		(SMTPSession		*session,
					 PFSFile		*fp,
					 gint			 size);

static SessionUIFunc send_ui_func;
static gpointer send_ui_func_data;
static SendQueryPasswordFunc send_query_password_func;
static gpointer send_query_password_func_data;

gint send_message(const gchar *file, PrefsAccount *ac_prefs, GSList *to_list)
{
	PFSFile *fp;
	gint val;

	g_return_val_if_fail(file != NULL, -1);
	g_return_val_if_fail(ac_prefs != NULL, -1);
	g_return_val_if_fail(to_list != NULL, -1);

	if ((fp = pfs_fopen(file, "rb")) == NULL) {
		FILE_OP_ERROR(file, "fopen");
		return -1;
	}

	val = send_message_smtp(ac_prefs, to_list, fp);

	pfs_fclose(fp);
	return val;
}

enum
{
	Q_SENDER     = 0,
	Q_SMTPSERVER = 1,
	Q_RECIPIENTS = 2,
	Q_ACCOUNT_ID = 3
};

gint send_message_queue(const gchar *file)
{
	static HeaderEntry qentry[] = {{"S:",   NULL, FALSE},
				       {"SSV:", NULL, FALSE},
				       {"R:",   NULL, FALSE},
				       {"AID:", NULL, FALSE},
				       {NULL,   NULL, FALSE}};
	PFSFile *fp;
	gint val = 0;
	gchar *from = NULL;
	gchar *server = NULL;
	GSList *to_list = NULL;
	gchar buf[BUFFSIZE];
	gint hnum;
	PrefsAccount *ac = NULL;

	g_return_val_if_fail(file != NULL, -1);

	if ((fp = pfs_fopen(file, "rb")) == NULL) {
		FILE_OP_ERROR(file, "fopen");
		return -1;
	}

	while ((hnum = procheader_get_one_field(buf, sizeof(buf), fp, qentry))
	       != -1) {
		gchar *p = buf + strlen(qentry[hnum].name);

		switch (hnum) {
		case Q_SENDER:
			if (!from) from = s_strdup(p);
			break;
		case Q_SMTPSERVER:
			if (!server) server = s_strdup(p);
			break;
		case Q_RECIPIENTS:
			to_list = address_list_append(to_list, p);
			break;
		case Q_ACCOUNT_ID:
			ac = account_find_from_id(atoi(p));
			break;
		default:
			break;
		}
	}

	if (!to_list || !from) {
		s_warning(_("Queued message header is broken.\n"));
		val = -1;
	} else {
		if (!ac) {
			ac = account_find_from_smtp_server(from, server);
			if (!ac) {
				s_warning(_("Account not found. "
					    "Using current account...\n"));
				ac = cur_account;
			}
		}

		if (ac)
			val = send_message_smtp(ac, to_list, fp);
		else {
			PrefsAccount tmp_ac;

			s_warning(_("Account not found.\n"));

			memset(&tmp_ac, 0, sizeof(PrefsAccount));
			tmp_ac.address = from;
			tmp_ac.smtp_server = server;
			tmp_ac.smtpport = SMTP_PORT;
			val = send_message_smtp(&tmp_ac, to_list, fp);
		}
	}

	slist_free_strings(to_list);
	s_slist_free(to_list);
	s_free(from);
	s_free(server);
	pfs_fclose(fp);

	return val;
}

#define SEND_EXIT_IF_NOTOK(f, s) \
{ \
	gint ok; \
 \
	if ((ok = (f)) != SM_OK) { \
		if (ok == SM_CANCEL) { \
			session_destroy(session); \
			return SEND_CANCELED; \
		} \
		log_warning("Error occurred while %s\n", s); \
		if (ok == SM_AUTHFAIL) { \
			log_warning(_("SMTP AUTH failed\n")); \
			if (ac_prefs->tmp_pass) { \
				s_free(ac_prefs->tmp_pass); \
				ac_prefs->tmp_pass = NULL; \
			} \
			if (ac_prefs->tmp_smtp_pass) { \
				s_free(ac_prefs->tmp_smtp_pass); \
				ac_prefs->tmp_smtp_pass = NULL; \
			} \
		} \
		if (smtp_quit(SMTP_SESSION(session)) != SM_OK) \
			log_warning(_("Error occurred while sending QUIT\n")); \
		session_destroy(session); \
		return -1; \
	} \
}



/* Returns 0, SEND_ERROR or SEND_CANCELED */
static gint send_message_smtp(PrefsAccount *ac_prefs, GSList *to_list,
			      PFSFile *fp)
{
	Session *session = NULL;
	gchar buf[BUFFSIZE];
	gushort port;
	gchar *domain;
	gchar *user = NULL;
	gchar *pass = NULL;
	GSList *cur;
	gint size;
	gint val;

	g_return_val_if_fail(ac_prefs != NULL, -1);
	g_return_val_if_fail(ac_prefs->address != NULL, -1);
	g_return_val_if_fail(ac_prefs->smtp_server != NULL, -1);
	g_return_val_if_fail(to_list != NULL, -1);
	g_return_val_if_fail(fp != NULL, -1);

	size = get_left_file_size(fp);
	if (size < 0) return -1;

#if USE_SSL
	port = ac_prefs->set_smtpport ? ac_prefs->smtpport :
		ac_prefs->ssl_smtp == SSL_TUNNEL ? SSMTP_PORT : SMTP_PORT;
#else
	port = ac_prefs->set_smtpport ? ac_prefs->smtpport : SMTP_PORT;
#endif
	domain = ac_prefs->set_domain ? ac_prefs->domain : NULL;

	if (ac_prefs->use_smtp_auth) {
		if (ac_prefs->smtp_userid) {
			user = ac_prefs->smtp_userid;
			if (ac_prefs->smtp_passwd)
				pass = ac_prefs->smtp_passwd;
			else if (ac_prefs->tmp_smtp_pass)
				pass = ac_prefs->tmp_smtp_pass;
			else {
				if (!send_query_password_func ||
				    !(pass = send_query_password_func
					(ac_prefs->smtp_server, user,
					 send_query_password_func_data)))
					pass = s_strdup("");
				ac_prefs->tmp_smtp_pass = pass;
			}
		} else {
			user = ac_prefs->userid;
			if (ac_prefs->passwd)
				pass = ac_prefs->passwd;
			else if (ac_prefs->tmp_pass)
				pass = ac_prefs->tmp_pass;
			else {
				if (!send_query_password_func ||
				    !(pass = send_query_password_func
					(ac_prefs->smtp_server, user,
					 send_query_password_func_data)))
					pass = s_strdup("");
				ac_prefs->tmp_pass = pass;
			}
		}
	}

	snprintf(buf, sizeof(buf), _("Connecting to SMTP server: %s ..."),
		 ac_prefs->smtp_server);
	log_message("%s\n", buf);

	session = smtp_session_new();
	session->ui_func = send_ui_func;
	session->data = send_ui_func_data;
	SMTP_SESSION(session)->total_bytes = size;

#if USE_SSL
	SEND_EXIT_IF_NOTOK
		(smtp_connect(SMTP_SESSION(session), ac_prefs->smtp_server,
			      port, domain, user, pass, ac_prefs->ssl_smtp),
		 "connecting to server");
#else
	SEND_EXIT_IF_NOTOK
		(smtp_connect(SMTP_SESSION(session), ac_prefs->smtp_server,
			      port, domain, user, pass),
		 "connecting to server");
#endif

	if (user) {
		SEND_EXIT_IF_NOTOK(smtp_auth(SMTP_SESSION(session),
					     ac_prefs->smtp_auth_type),
				   "authenticating");
	}

	SEND_EXIT_IF_NOTOK
		(smtp_from(SMTP_SESSION(session), ac_prefs->address),
		 "sending MAIL FROM");

	for (cur = to_list; cur != NULL; cur = cur->next)
		SEND_EXIT_IF_NOTOK(smtp_rcpt(SMTP_SESSION(session),
				   (gchar *)cur->data),
				   "sending RCPT TO");

	SEND_EXIT_IF_NOTOK(smtp_data(SMTP_SESSION(session)), "sending DATA");

	/* send main part */
	val = send_message_data(SMTP_SESSION(session), fp, size);
	if (val < 0) {
		if (val == SEND_ERROR)
			log_warning("Error occurred while sending data\n");
		session_destroy(session);
		return val;
	}

	SEND_EXIT_IF_NOTOK(smtp_eom(SMTP_SESSION(session)), "terminating data");
	SEND_EXIT_IF_NOTOK(smtp_quit(SMTP_SESSION(session)), "sending QUIT");

	session_destroy(session);

	return 0;
}

#undef SEND_EXIT_IF_NOTOK

#define SEND_EXIT_IF_ERROR(f) \
{ \
	if ((f) <= 0) return -1; \
}

#define SEND_UI_UPDATE() \
{ \
	if (SESSION(session)->ui_func && \
	    !SESSION(session)->ui_func(SESSION(session), SMTP_SEND_DATA)) \
		return SEND_CANCELED; \
}

#define SEND_UI_UPDATE_INTERVAL() \
{ \
	gettimeofday(&tv_cur, NULL); \
	if (tv_cur.tv_sec - tv_prev.tv_sec > 0 || \
	    tv_cur.tv_usec - tv_prev.tv_usec > UI_REFRESH_INTERVAL) { \
		SEND_UI_UPDATE(); \
		gettimeofday(&tv_prev, NULL); \
	} \
}

static gint send_message_data(SMTPSession *session, PFSFile *fp, gint size)
{
	gchar buf[BUFFSIZE];
	struct timeval tv_prev, tv_cur;

	gettimeofday(&tv_prev, NULL);

	/* output header part */
	while (pfs_fgets(buf, sizeof(buf), fp) != NULL) {
		session->sent_bytes += strlen(buf);
		strretchomp(buf);

		SEND_UI_UPDATE_INTERVAL();

		if (!s_strncasecmp(buf, "Bcc:", 4)) {
			gint next;

			for (;;) {
				next = pfs_fgetc(fp);
				if (next == EOF)
					break;
				else if (next != ' ' && next != '\t') {
					pfs_ungetc(next, fp);
					break;
				}
				if (pfs_fgets(buf, sizeof(buf), fp) == NULL)
					break;
				else {
					/* The blank and the rest of the line */
					gint bytes = session->sent_bytes + 1;

					session->sent_bytes =
						bytes + strlen(buf);
				}
			}
		} else {
			SEND_EXIT_IF_ERROR(sock_puts(SESSION(session)->sock, buf));
			if (buf[0] == '\0')
				break;
		}
	}

	/* output body part */
	while (pfs_fgets(buf, sizeof(buf), fp) != NULL) {
		session->sent_bytes += strlen(buf);
		strretchomp(buf);

		SEND_UI_UPDATE_INTERVAL();

		/* escape when a dot appears on the top */
		if (buf[0] == '.')
			SEND_EXIT_IF_ERROR(sock_write(SESSION(session)->sock, ".", 1));

		SEND_EXIT_IF_ERROR(sock_puts(SESSION(session)->sock, buf));
	}

	SEND_UI_UPDATE();

	return 0;
}

#undef SEND_EXIT_IF_ERROR
#undef SEND_UI_UPDATE
#undef SEND_UI_UPDATE_INTERVAL

void send_set_query_password_func(SendQueryPasswordFunc func, gpointer data)
{
	send_query_password_func = func;
	send_query_password_func_data = data;
}

void send_set_ui_func(SessionUIFunc func, gpointer data)
{
	send_ui_func = func;
	send_ui_func_data = data;
}
