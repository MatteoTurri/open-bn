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

#ifndef __DEFS_H__
#define __DEFS_H__

#define INBOX_DIR		"inbox"
#define OUTBOX_DIR		"sent"
#define QUEUE_DIR		"queue"
#define DRAFT_DIR		"draft"
#define TRASH_DIR		"trash"
#define RC_DIR			"mailconf"
#define IMAP_CACHE_DIR		"imapcache"
#define MIME_TMP_DIR		"mimetmp"
#define UIDL_DIR		"uidl"
#define COMMON_RC		"common.ini"
#define ACCOUNT_RC		"account.ini"
#define TMP_DIR			"tmp"
#define FOLDER_LIST		"folderlist.xml"
#define CACHE_FILE		"scemail_cache"
#define MARK_FILE		"scemail_mark"
#define CACHE_VERSION		17
#define MARK_VERSION		2

#define DEFAULT_SIGNATURE	".signature"

#define BUFFSIZE			8192

#ifndef MAXPATHLEN
#  define MAXPATHLEN			4095
#endif

#define SESSION_TIMEOUT			60	/* sec */
#define MAX_HISTORY_SIZE		16

#define UI_REFRESH_INTERVAL		50000	/* usec */

#endif /* __DEFS_H__ */
