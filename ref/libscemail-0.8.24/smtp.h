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

#ifndef __SMTP_H__
#define __SMTP_H__

#include "slib.h"

#include "socket.h"
#include "session.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _SMTPSession	SMTPSession;

#define SMTP_SESSION(obj)	((SMTPSession *)obj)

#define MSGBUFSIZE		8192

#define	SM_OK			0
#define	SM_ERROR		128
#define	SM_UNRECOVERABLE	129
#define SM_AUTHFAIL		130
#define SM_CANCEL		255

#define	ESMTP_8BITMIME		0x01
#define	ESMTP_SIZE		0x02
#define	ESMTP_ETRN		0x04

typedef enum
{
	SMTPAUTH_LOGIN      = 1 << 0,
	SMTPAUTH_CRAM_MD5   = 1 << 1,
	SMTPAUTH_DIGEST_MD5 = 1 << 2
} SMTPAuthType;

typedef enum
{
	SMTP_CONNECT,
	SMTP_HELO,
	SMTP_EHLO,
	SMTP_STARTTLS,
	SMTP_FROM,
	SMTP_AUTH,
	SMTP_RCPT,
	SMTP_DATA,
	SMTP_SEND_DATA,
	SMTP_EOM,
	SMTP_RSET,
	SMTP_QUIT,
	N_SMTP_PHASE
} SMTPPhase;

struct _SMTPSession
{
	Session session;

	SMTPAuthType avail_auth_type;
	gchar *user;
	gchar *pass;

	/* of the message */
	gint total_bytes;
	gint sent_bytes;
};

Session *smtp_session_new	(void);
void smtp_session_destroy	(Session	*session);

gint smtp_connect		(SMTPSession	*session,
				 const gchar	*server,
				 gushort	 port,
				 const gchar	*domain,
				 const gchar	*user,
				 const gchar	*pass);

gint smtp_from			(SMTPSession	*session,
				 const gchar	*from);
gint smtp_auth			(SMTPSession	*session,
				 SMTPAuthType	 forced_auth_type);

gint smtp_ehlo			(SMTPSession	*session,
				 const gchar	*hostname,
				 SMTPAuthType	*avail_auth_type);

gint smtp_helo			(SMTPSession	*session,
				 const gchar	*hostname);
gint smtp_rcpt			(SMTPSession	*session,
				 const gchar	*to);
gint smtp_data			(SMTPSession	*session);
gint smtp_rset			(SMTPSession	*session);
gint smtp_quit			(SMTPSession	*session);
gint smtp_eom			(SMTPSession	*session);

#ifdef __cplusplus
}
#endif

#endif /* __SMTP_H__ */
