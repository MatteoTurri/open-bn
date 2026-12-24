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

#line 1 "prefs_account.c"
#ifdef HAVE_CONFIG_H
#  include "config.h"
#endif

#include "defs.h"

#include "slib.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <errno.h>

#include "intl.h"
#include "prefs.h"
#include "prefs_account.h"
#include "account.h"
#include "utils.h"
#include "smtp.h"

static PrefsAccount tmp_ac_prefs;

static PrefParam param[] = {
	/* Basic */
	{"account_name", NULL, &tmp_ac_prefs.account_name, P_STRING,
	 NULL, NULL, NULL},

	{"is_default", "FALSE", &tmp_ac_prefs.is_default, P_BOOL,
	 NULL, NULL, NULL},

	{"name", NULL, &tmp_ac_prefs.name, P_STRING,
	 NULL, NULL, NULL},

	{"address", NULL, &tmp_ac_prefs.address, P_STRING,
	 NULL, NULL, NULL},

	{"organization", NULL, &tmp_ac_prefs.organization, P_STRING,
	 NULL, NULL, NULL},

	{"protocol", NULL, &tmp_ac_prefs.protocol, P_ENUM,
	 NULL, NULL, NULL},

	{"receive_server", NULL, &tmp_ac_prefs.recv_server, P_STRING,
	 NULL, NULL, NULL},

	{"smtp_server", NULL, &tmp_ac_prefs.smtp_server, P_STRING,
	 NULL, NULL, NULL},

	{"nntp_server", NULL, &tmp_ac_prefs.nntp_server, P_STRING,
	 NULL, NULL, NULL},

	{"use_nntp_auth", "FALSE", &tmp_ac_prefs.use_nntp_auth, P_BOOL,
	 NULL, NULL, NULL},

	{"user_id", "ENV_USER", &tmp_ac_prefs.userid, P_STRING,
	 NULL, NULL, NULL},

	{"password", NULL, &tmp_ac_prefs.passwd, P_STRING,
	 NULL, NULL, NULL},

	{"inbox", "inbox", &tmp_ac_prefs.inbox, P_STRING,
	 NULL, NULL, NULL},

	/* Receive */
	{"remove_mail", "TRUE", &tmp_ac_prefs.rmmail, P_BOOL,
	 NULL, NULL, NULL},

	{"message_leave_time", "0", &tmp_ac_prefs.msg_leave_time, P_INT,
	 NULL, NULL, NULL},

	{"get_all_mail", "FALSE", &tmp_ac_prefs.getall, P_BOOL,
	 NULL, NULL, NULL},

	{"enable_size_limit", "FALSE", &tmp_ac_prefs.enable_size_limit, P_BOOL,
	 NULL, NULL, NULL},
	{"size_limit", "1024", &tmp_ac_prefs.size_limit, P_INT,
	 NULL, NULL, NULL},

	{"filter_on_receive", "TRUE", &tmp_ac_prefs.filter_on_recv, P_BOOL,
	 NULL, NULL, NULL},

	{"receive_at_get_all", "TRUE", &tmp_ac_prefs.recv_at_getall, P_BOOL,
	 NULL, NULL, NULL},

	/* Send */
	{"add_date", "TRUE", &tmp_ac_prefs.add_date, P_BOOL,
	 NULL, NULL, NULL},

	{"generate_msgid", "TRUE", &tmp_ac_prefs.gen_msgid, P_BOOL,
	 NULL, NULL, NULL},

	{"add_custom_header", "FALSE", &tmp_ac_prefs.add_customhdr, P_BOOL,
	 NULL, NULL, NULL},

	{"use_smtp_auth", "FALSE", &tmp_ac_prefs.use_smtp_auth, P_BOOL,
	 NULL, NULL, NULL},

	{"smtp_auth_method", "0", &tmp_ac_prefs.smtp_auth_type, P_ENUM,
	 NULL, NULL, NULL},

	{"smtp_user_id", NULL, &tmp_ac_prefs.smtp_userid, P_STRING,
	 NULL, NULL, NULL},
	{"smtp_password", NULL, &tmp_ac_prefs.smtp_passwd, P_STRING,
	 NULL, NULL, NULL},

	{"pop_before_smtp", "0", &tmp_ac_prefs.pop_before_smtp, P_INT,
	 NULL, NULL, NULL},

	/* Compose */
	{"signature_path", "~/.signature", &tmp_ac_prefs.sig_path, P_STRING,
	 NULL, NULL, NULL},

	{"signature_type", "0", &tmp_ac_prefs.signature_type, P_INT,
	 NULL, NULL, NULL},

	{"signature_text", NULL, &tmp_ac_prefs.signature_text, P_STRING,
	 NULL, NULL, NULL},

	{"set_autocc", "FALSE", &tmp_ac_prefs.set_autocc, P_BOOL,
	 NULL, NULL, NULL},

	{"auto_cc", NULL, &tmp_ac_prefs.auto_cc, P_STRING,
	 NULL, NULL, NULL},

	{"set_autobcc", "FALSE", &tmp_ac_prefs.set_autobcc, P_BOOL,
	 NULL, NULL, NULL},

	{"auto_bcc", NULL, &tmp_ac_prefs.auto_bcc, P_STRING,
	 NULL, NULL, NULL},

	{"set_autoreplyto", "FALSE", &tmp_ac_prefs.set_autoreplyto, P_BOOL,
	 NULL, NULL, NULL},

	{"auto_replyto", NULL, &tmp_ac_prefs.auto_replyto, P_STRING,
	 NULL, NULL, NULL},

	/* Advanced */
	{"set_smtpport", "FALSE", &tmp_ac_prefs.set_smtpport, P_BOOL,
	 NULL, NULL, NULL},

	{"smtp_port", "25", &tmp_ac_prefs.smtpport, P_USHORT,
	 NULL, NULL, NULL},

	{"set_popport", "FALSE", &tmp_ac_prefs.set_popport, P_BOOL,
	 NULL, NULL, NULL},

	{"pop_port", "110", &tmp_ac_prefs.popport, P_USHORT,
	 NULL, NULL, NULL},

	{"set_imapport", "FALSE", &tmp_ac_prefs.set_imapport, P_BOOL,
	 NULL, NULL, NULL},

	{"imap_port", "143", &tmp_ac_prefs.imapport, P_USHORT,
	 NULL, NULL, NULL},

	{"set_nntpport", "FALSE", &tmp_ac_prefs.set_nntpport, P_BOOL,
	 NULL, NULL, NULL},

	{"nntp_port", "119", &tmp_ac_prefs.nntpport, P_USHORT,
	 NULL, NULL, NULL},

	{"set_domain", "FALSE", &tmp_ac_prefs.set_domain, P_BOOL,
	 NULL, NULL, NULL},

	{"domain", NULL, &tmp_ac_prefs.domain, P_STRING,
	 NULL, NULL, NULL},

	{"imap_directory", NULL, &tmp_ac_prefs.imap_dir, P_STRING,
	 NULL, NULL, NULL},

	{"set_sent_folder", "FALSE", &tmp_ac_prefs.set_sent_folder, P_BOOL,
	 NULL, NULL, NULL},

	{"sent_folder", NULL, &tmp_ac_prefs.sent_folder, P_STRING,
	 NULL, NULL, NULL},

	{"set_draft_folder", "FALSE", &tmp_ac_prefs.set_draft_folder, P_BOOL,
	 NULL, NULL, NULL},

	{"draft_folder", NULL, &tmp_ac_prefs.draft_folder, P_STRING,
	 NULL, NULL, NULL},

	{"set_trash_folder", "FALSE", &tmp_ac_prefs.set_trash_folder, P_BOOL,
	 NULL, NULL, NULL},

	{"trash_folder", NULL, &tmp_ac_prefs.trash_folder, P_STRING,
	 NULL, NULL, NULL},

	{NULL, NULL, NULL, P_OTHER, NULL, NULL, NULL}
};

static gint prefs_account_get_new_id		(void);

PrefsAccount *prefs_account_new(void)
{
	PrefsAccount *ac_prefs;

	ac_prefs = g_new0(PrefsAccount, 1);
	memset(&tmp_ac_prefs, 0, sizeof(PrefsAccount));
	prefs_set_default(param);
	*ac_prefs = tmp_ac_prefs;
	ac_prefs->account_id = prefs_account_get_new_id();

	return ac_prefs;
}

/*
 * Reads the section of an account. The passwords are encrypted in the file.
 *
 * ac_prefs: the account to fill
 * label:    the name of the section, "Account: " and the id
 *
 * Returns 0 or the PREFS_ACCOUNT_BAD_ flags of what is wrong.
 */
gint prefs_account_read_config(PrefsAccount *ac_prefs, const gchar *label)
{
	const gchar *p = label;
	gchar buf[128];	/* NOTE: bug: up to 130 bytes are written */
	gint id;
	gint ret = 0;

	g_return_val_if_fail(ac_prefs != NULL, PREFS_ACCOUNT_BAD_ARGUMENT);
	g_return_val_if_fail(label != NULL, PREFS_ACCOUNT_BAD_ARGUMENT);

	memset(&tmp_ac_prefs, 0, sizeof(PrefsAccount));
	prefs_read_config(param, label, ACCOUNT_RC);
	*ac_prefs = tmp_ac_prefs;

	if (tmp_ac_prefs.passwd) {
		if (decrypt_string(buf, tmp_ac_prefs.passwd) < 0) {
			ret |= PREFS_ACCOUNT_BAD_PASSWD;
			s_free(ac_prefs->passwd);
			ac_prefs->passwd = NULL;
		} else {
			s_free(ac_prefs->passwd);
			ac_prefs->passwd = s_strdup(buf);
		}
	}
	if (tmp_ac_prefs.smtp_passwd) {
		if (decrypt_string(buf, tmp_ac_prefs.smtp_passwd) < 0) {
			ret |= PREFS_ACCOUNT_BAD_SMTP_PASSWD;
			s_free(ac_prefs->smtp_passwd);
			ac_prefs->smtp_passwd = NULL;
		} else {
			s_free(ac_prefs->smtp_passwd);
			ac_prefs->smtp_passwd = s_strdup(buf);
		}
	}

	while (*p && !isdigit(*p)) p++;
	id = atoi(p);
	if (id < 0) s_warning("wrong account id: %d\n", id);
	ac_prefs->account_id = id;

	return ret;
}

void prefs_account_save_config_all(GList *account_list)
{
	GList *cur;
	gchar *rcpath;
	PrefFile *pfile;
	/* enough up to 189 characters; the pages take at most 120 */
	gchar passwd[256];
	gchar smtp_passwd[256];

	rcpath = s_strconcat(get_rc_dir(), G_DIR_SEPARATOR_S, ACCOUNT_RC, NULL);
	if ((pfile = prefs_write_open(rcpath)) == NULL) {
		s_free(rcpath);
		return;
	}
	s_free(rcpath);

	for (cur = account_list; cur != NULL; cur = cur->next) {
		tmp_ac_prefs = *(PrefsAccount *)cur->data;
		if (tmp_ac_prefs.passwd) {
			encrypt_string(passwd, tmp_ac_prefs.passwd);
			tmp_ac_prefs.passwd = passwd;
		}
		if (tmp_ac_prefs.smtp_passwd) {
			encrypt_string(smtp_passwd, tmp_ac_prefs.smtp_passwd);
			tmp_ac_prefs.smtp_passwd = smtp_passwd;
		}
		if (pfs_fprintf(pfile->fp, "[Account: %d]\n",
				tmp_ac_prefs.account_id) <= 0 ||
		    prefs_write_param(param, pfile->fp) < 0) {
			s_warning(_("failed to write configuration to file\n"));
			prefs_write_close_revert(pfile);
			return;
		}
		if (cur->next) {
			if (pfs_fputc('\n', pfile->fp) == EOF) {
				FILE_OP_ERROR(rcpath, "fputc");
				prefs_write_close_revert(pfile);
				return;
			}
		}
	}

	if (prefs_write_close(pfile) < 0)
		s_warning(_("failed to write configuration to file\n"));
}

void prefs_account_free(PrefsAccount *ac_prefs)
{
	if (!ac_prefs) return;

	tmp_ac_prefs = *ac_prefs;
	prefs_free(param);
}

static gint prefs_account_get_new_id(void)
{
	GList *ac_list;
	PrefsAccount *ac;
	static gint last_id = 0;

	for (ac_list = account_get_list(); ac_list != NULL;
	     ac_list = ac_list->next) {
		ac = (PrefsAccount *)ac_list->data;
		if (last_id < ac->account_id)
			last_id = ac->account_id;
	}

	return last_id + 1;
}
