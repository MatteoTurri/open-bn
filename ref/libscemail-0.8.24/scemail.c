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
#line 1 "scemail.c"
#ifdef HAVE_CONFIG_H
#  include "config.h"
#endif

#include "defs.h"
#include "slib.h"
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <time.h>

#include "intl.h"
#include "scemail.h"
#include "folder.h"
#include "prefs_common.h"
#include "account.h"
#include "utils.h"

#define PROG_VERSION	"libscemail version 0.8.24"

gchar *prog_version;
gchar *startup_dir;

gboolean debug_mode = FALSE;

#define MAKE_DIR_IF_NOT_EXIST(dir) \
{ \
	if (!is_dir_exist(dir)) { \
		if (is_file_exist(dir)) { \
			s_warning \
				(_("File `%s' already exists.\n" \
				   "Can't create folder."), \
				 dir); \
			return -1; \
		} \
		if (make_dir(dir) < 0) \
			return -1; \
	} \
}

gint scemail_init(void)
{
	gchar uidl_dir[PATH_MAX];

	prog_version = PROG_VERSION;
	startup_dir = get_current_dir();

	srandom(time(NULL));

	CHDIR_RETURN_VAL_IF_FAIL(get_home_dir(), 1);

	MAKE_DIR_IF_NOT_EXIST(get_rc_dir());
	MAKE_DIR_IF_NOT_EXIST(get_imap_cache_dir());
	MAKE_DIR_IF_NOT_EXIST(get_mime_tmp_dir());
	MAKE_DIR_IF_NOT_EXIST(get_tmp_dir());

	snprintf(uidl_dir, sizeof(uidl_dir), "%s%c" UIDL_DIR, get_rc_dir(),
		 G_DIR_SEPARATOR);
	MAKE_DIR_IF_NOT_EXIST(uidl_dir);

	/* Writing to a closed connection is an error, not the end */
	signal(SIGPIPE, SIG_IGN);

	return 0;
}

void scemail_will_exit(void)
{
	folder_write_list();
	prefs_common_save_config();
	account_save_config_all();
	close_log_file();
}
