/*
 * Sylpheed -- a GTK+ based, lightweight, and fast e-mail client
 * Copyright (C) 1999-2001 Hiroyuki Yamamoto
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

#ifndef __SEND_H__
#define __SEND_H__

#include "slib.h"

#include "prefs_account.h"
#include "session.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Returns a password that the library keeps, or NULL */
typedef gchar *(*SendQueryPasswordFunc)	(const gchar	*server,
					 const gchar	*user,
					 gpointer	 data);

/*
 * Results of send_message() and send_message_queue(), 0 when the message is
 * sent
 */
#define SEND_ERROR	-1
#define SEND_CANCELED	-2	/* the function of send_set_ui_func() returned FALSE */

gint send_message		(const gchar	*file,
				 PrefsAccount	*ac_prefs,
				 GSList		*to_list);
gint send_message_queue		(const gchar	*file);

void send_set_query_password_func(SendQueryPasswordFunc	 func,
				 gpointer		 data);
void send_set_ui_func		(SessionUIFunc	 func,
				 gpointer	 data);

#ifdef __cplusplus
}
#endif

#endif /* __SEND_H__ */
