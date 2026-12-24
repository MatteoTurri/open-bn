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

#line 1 "prefs_common.c"
#ifdef HAVE_CONFIG_H
#  include "config.h"
#endif

#include "defs.h"

#include "slib.h"

#include "intl.h"
#include "prefs.h"
#include "prefs_common.h"

PrefsCommon prefs_common;

static PrefParam param[] = {
	{"autochk_newmail", "2", &prefs_common.autochk_newmail, P_INT},
	{"autochk_interval", "10", &prefs_common.autochk_itv, P_INT},
	{"autochk_sound", "1", &prefs_common.autochk_sound, P_INT},
	{"outgoing_charset", "AUTO", &prefs_common.outgoing_charset, P_STRING},
	{"signature_separator", "-- ", &prefs_common.sig_sep, P_STRING},
	{"reply_with_quote", "1", &prefs_common.reply_with_quote, P_INT},
	{"reply_quote_mark", "> ", &prefs_common.quotemark, P_STRING},
	{"reply_quote_format", "On %d\\n%f wrote:\\n\\n%Q",
	 &prefs_common.quotefmt, P_STRING},
	{"forward_quote_mark", "> ", &prefs_common.fw_quotemark, P_STRING},
	{"forward_quote_format", "\\n\\nBegin forwarded message:\\n\\n?d{Date: %d\\n}"
	 "?f{From: %f\\n}"
	 "?t{To: %t\\n}"
	 "?c{Cc: %c\\n}"
	 "?n{Newsgroups: %n\\n}"
	 "?s{Subject: %s\\n}\\n\\n%M",
	 &prefs_common.fw_quotefmt, P_STRING},
	{"quote_with_name", "0", &prefs_common.quote_with_name, P_INT},
	{"quote_start_mark", "0", &prefs_common.quote_start_mark, P_INT},
	{"date_format", "%y/%m/%d(%a) %H:%M",
	 &prefs_common.date_format, P_STRING},

	{NULL, NULL, NULL, P_OTHER}
};

void prefs_common_read_config(void)
{
	prefs_read_config(param, "Common", COMMON_RC);
}

void prefs_common_save_config(void)
{
	prefs_save_config(param, "Common", COMMON_RC);
}

PrefsCommon *prefs_common_get_config(void)
{
	return &prefs_common;
}
