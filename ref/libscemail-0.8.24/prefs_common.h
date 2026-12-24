/*
 * Sylpheed -- a GTK+ based, lightweight, and fast e-mail client
 * Copyright (C) 1999-2003 Hiroyuki Yamamoto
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

#ifndef __PREFS_COMMON_H__
#define __PREFS_COMMON_H__

#include "slib.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _PrefsCommon	PrefsCommon;

struct _PrefsCommon
{
	/* Receive */
	/* 0x00 */ gint autochk_newmail;
	/* 0x04 */ gint autochk_itv;
	/* 0x08 */ gint autochk_sound;

	/* Send */
	/* 0x0C */ gchar *outgoing_charset;

	/* Compose */
	/* 0x10 */ gchar *sig_sep;

	/* Quote */
	/* 0x14 */ gchar *quotemark;
	/* 0x18 */ gchar *quotefmt;
	/* 0x1C */ gchar *fw_quotemark;
	/* 0x20 */ gchar *fw_quotefmt;

	/* Display */
	/* 0x24 */ gchar *date_format;

	/* Quote */
	/* 0x28 */ gint reply_with_quote;
	/* 0x2C */ gint quote_with_name;
	/* 0x30 */ gint quote_start_mark;

	/* Message; not in the configuration file */
	/* 0x34 */ gint unk_34; /* no code uses it */
	/* 0x38 */ gchar *force_charset;
}; /* size = 0x3C */

extern PrefsCommon prefs_common;

void prefs_common_read_config	(void);
void prefs_common_save_config	(void);
PrefsCommon *prefs_common_get_config	(void);

#ifdef __cplusplus
}
#endif

#endif /* __PREFS_COMMON_H__ */
