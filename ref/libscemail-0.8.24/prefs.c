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
#line 1 "prefs.c"
#ifdef HAVE_CONFIG_H
#  include "config.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#include "intl.h"
#include "prefs.h"
#include "utils.h"

typedef enum
{
	DUMMY_PARAM
} DummyEnum;




void prefs_read_config(PrefParam *param, const gchar *label,
		       const gchar *rcfile)
{
	PFSFile *fp;
	gchar buf[PREFSBUFSIZE];
	gchar *rcpath;
	gchar *block_label;

	g_return_if_fail(param != NULL);
	g_return_if_fail(label != NULL);
	g_return_if_fail(rcfile != NULL);

	debug_print(_("Reading configuration...\n"));

	prefs_set_default(param);

	rcpath = s_strconcat(get_rc_dir(), G_DIR_SEPARATOR_S, rcfile, NULL);
	if ((fp = pfs_fopen(rcpath, "rb")) == NULL) {
		if (ENOENT != errno) FILE_OP_ERROR(rcpath, "fopen");
		s_free(rcpath);
		return;
	}
	s_free(rcpath);

	block_label = s_strdup_printf("[%s]", label);

	/* search aiming block */
	while (pfs_fgets(buf, sizeof(buf), fp) != NULL) {
		gint val;

		val = strncmp(buf, block_label, strlen(block_label));
		if (val == 0) {
			debug_print(_("Found %s\n"), block_label);
			break;
		}
	}
	s_free(block_label);

	while (pfs_fgets(buf, sizeof(buf), fp) != NULL) {
		strretchomp(buf);
		/* reached next block */
		if (buf[0] == '[') break;

		prefs_config_parse_one_line(param, buf);
	}

	debug_print(_("Finished reading configuration.\n"));
	pfs_fclose(fp);
}

void prefs_config_parse_one_line(PrefParam *param, const gchar *buf)
{
	gint i;
	gint name_len;
	const gchar *value;

	for (i = 0; param[i].name != NULL; i++) {
		name_len = strlen(param[i].name);
		if (strncasecmp(buf, param[i].name, name_len))
			continue;
		if (buf[name_len] != '=')
			continue;
		value = buf + name_len + 1;
		/* debug_print("%s = %s\n", param[i].name, value); */

		switch (param[i].type) {
		case P_STRING:
			s_free(*((gchar **)param[i].data));
			*((gchar **)param[i].data) =
				*value ? s_strdup(value) : NULL;
			break;
		case P_INT:
			*((gint *)param[i].data) =
				(gint)atoi(value);
			break;
		case P_BOOL:
			*((gboolean *)param[i].data) =
				(*value == '0' || *value == '\0')
					? FALSE : TRUE;
			break;
		case P_ENUM:
			*((DummyEnum *)param[i].data) =
				(DummyEnum)atoi(value);
			break;
		case P_USHORT:
			*((gushort *)param[i].data) =
				(gushort)atoi(value);
			break;
		default:
			break;
		}
	}
}

#define TRY(func) \
if (!(func)) \
{ \
	s_warning(_("failed to write configuration to file\n")); \
	if (orig_fp) pfs_fclose(orig_fp); \
	prefs_write_close_revert(pfile); \
	s_free(rcpath); \
	s_free(block_label); \
	return; \
} \

void prefs_save_config(PrefParam *param, const gchar *label,
		       const gchar *rcfile)
{
	PFSFile *orig_fp;
	PrefFile *pfile;
	gchar *rcpath;
	gchar buf[PREFSBUFSIZE];
	gchar *block_label = NULL;
	gboolean block_matched = FALSE;

	g_return_if_fail(param != NULL);
	g_return_if_fail(label != NULL);
	g_return_if_fail(rcfile != NULL);

	rcpath = s_strconcat(get_rc_dir(), G_DIR_SEPARATOR_S, rcfile, NULL);
	if ((orig_fp = pfs_fopen(rcpath, "rb")) == NULL) {
		if (ENOENT != errno) FILE_OP_ERROR(rcpath, "fopen");
	}

	if ((pfile = prefs_write_open(rcpath)) == NULL) {
		s_warning(_("failed to write configuration to file\n"));
		if (orig_fp) pfs_fclose(orig_fp);
		s_free(rcpath);
		return;
	}

	block_label = s_strdup_printf("[%s]", label);

	/* search aiming block */
	if (orig_fp) {
		while (pfs_fgets(buf, sizeof(buf), orig_fp) != NULL) {
			gint val;

			val = strncmp(buf, block_label, strlen(block_label));
			if (val == 0) {
				debug_print(_("Found %s\n"), block_label);
				block_matched = TRUE;
				break;
			} else
				TRY(pfs_fputs(buf, pfile->fp) != EOF);
		}
	}

	TRY(pfs_fprintf(pfile->fp, "%s\n", block_label) > 0);
	s_free(block_label);
	block_label = NULL;

	/* write all param data to file */
	TRY(prefs_write_param(param, pfile->fp) == 0);

	if (block_matched) {
		while (pfs_fgets(buf, sizeof(buf), orig_fp) != NULL) {
			/* next block */
			if (buf[0] == '[') {
				TRY(pfs_fputc('\n', pfile->fp) != EOF &&
				    pfs_fputs(buf, pfile->fp)  != EOF);
				break;
			}
		}
		while (pfs_fgets(buf, sizeof(buf), orig_fp) != NULL)
			TRY(pfs_fputs(buf, pfile->fp) != EOF);
	}

	if (orig_fp) pfs_fclose(orig_fp);
	if (prefs_write_close(pfile) < 0)
		s_warning(_("failed to write configuration to file\n"));
	s_free(rcpath);

	debug_print(_("Configuration is saved.\n"));
}

gint prefs_write_param(PrefParam *param, PFSFile *fp)
{
	gint i;
	gchar buf[PREFSBUFSIZE];

	for (i = 0; param[i].name != NULL; i++) {
		switch (param[i].type) {
		case P_STRING:
			snprintf(buf, sizeof(buf), "%s=%s\n", param[i].name,
				   *((gchar **)param[i].data) ?
				   *((gchar **)param[i].data) : "");
			break;
		case P_INT:
			snprintf(buf, sizeof(buf), "%s=%d\n", param[i].name,
				   *((gint *)param[i].data));
			break;
		case P_BOOL:
			snprintf(buf, sizeof(buf), "%s=%d\n", param[i].name,
				   *((gboolean *)param[i].data));
			break;
		case P_ENUM:
			snprintf(buf, sizeof(buf), "%s=%d\n", param[i].name,
				   *((DummyEnum *)param[i].data));
			break;
		case P_USHORT:
			snprintf(buf, sizeof(buf), "%s=%d\n", param[i].name,
				   *((gushort *)param[i].data));
			break;
		default:
			buf[0] = '\0';
		}

		if (buf[0] != '\0') {
			if (pfs_fputs(buf, fp) == EOF) {
				perror("s_fputs");
				return -1;
			}
		}
	}

	return 0;
}

PrefFile *prefs_write_open(const gchar *path)
{
	PrefFile *pfile;
	gchar *tmppath;
	PFSFile *fp;

	g_return_val_if_fail(path != NULL, NULL);

	tmppath = s_strconcat(path, ".tmp", NULL);
	if ((fp = pfs_fopen(tmppath, "wb")) == NULL) {
		FILE_OP_ERROR(tmppath, "fopen");
		s_free(tmppath);
		return NULL;
	}

	if (change_file_mode_rw(fp, tmppath) < 0)
		if (ENOENT != errno) FILE_OP_ERROR(tmppath, "chmod");

	s_free(tmppath);

	pfile = g_new(PrefFile, 1);
	pfile->fp = fp;
	pfile->path = s_strdup(path);

	return pfile;
}

gint prefs_write_close(PrefFile *pfile)
{
	PFSFile *fp;
	gchar *path;
	gchar *tmppath;
	gchar *bakpath = NULL;

	g_return_val_if_fail(pfile != NULL, -1);

	fp = pfile->fp;
	path = pfile->path;
	s_free(pfile);

	tmppath = s_strconcat(path, ".tmp", NULL);
	if (pfs_fclose(fp) == EOF) {
		FILE_OP_ERROR(tmppath, "fclose");
		pfs_unlink(tmppath);
		s_free(path);
		s_free(tmppath);
		return -1;
	}

	if (is_file_exist(path)) {
		bakpath = s_strconcat(path, ".bak", NULL);
		if (pfs_rename(path, bakpath) < 0) {
			FILE_OP_ERROR(path, "rename");
			pfs_unlink(tmppath);
			s_free(path);
			s_free(tmppath);
			s_free(bakpath);
			return -1;
		}
	}

	if (pfs_rename(tmppath, path) < 0) {
		FILE_OP_ERROR(tmppath, "rename");
		pfs_unlink(tmppath);
		s_free(path);
		s_free(tmppath);
		s_free(bakpath);
		return -1;
	}

	s_free(path);
	s_free(tmppath);
	s_free(bakpath);
	return 0;
}

gint prefs_write_close_revert(PrefFile *pfile)
{
	gchar *tmppath;

	g_return_val_if_fail(pfile != NULL, -1);

	tmppath = s_strconcat(pfile->path, ".tmp", NULL);
	pfs_fclose(pfile->fp);
	if (pfs_unlink(tmppath) < 0) FILE_OP_ERROR(tmppath, "unlink");
	s_free(tmppath);
	s_free(pfile->path);
	s_free(pfile);

	return 0;
}

void prefs_set_default(PrefParam *param)
{
	gint i;

	g_return_if_fail(param != NULL);

	for (i = 0; param[i].name != NULL; i++) {
		if (!param[i].data) continue;

		switch (param[i].type) {
		case P_STRING:
			if (param[i].defval != NULL) {
				if (!strncasecmp(param[i].defval, "ENV_", 4))
					*((gchar **)param[i].data) =
						s_strdup(getenv(param[i].defval + 4));
				else if (param[i].defval[0] == '~')
					*((gchar **)param[i].data) =
						s_strconcat(get_home_dir(),
							    param[i].defval + 1,
							    NULL);
				else if (param[i].defval[0] != '\0')
					*((gchar **)param[i].data) =
						s_strdup(param[i].defval);
				else
					*((gchar **)param[i].data) = NULL;
			} else
				*((gchar **)param[i].data) = NULL;
			break;
		case P_INT:
			if (param[i].defval != NULL)
				*((gint *)param[i].data) =
					(gint)atoi(param[i].defval);
			else
				*((gint *)param[i].data) = 0;
			break;
		case P_BOOL:
			if (param[i].defval != NULL) {
				if (!strcasecmp(param[i].defval, "TRUE"))
					*((gboolean *)param[i].data) = TRUE;
				else
					*((gboolean *)param[i].data) =
						atoi(param[i].defval) ? TRUE : FALSE;
			} else
				*((gboolean *)param[i].data) = FALSE;
			break;
		case P_ENUM:
			if (param[i].defval != NULL)
				*((DummyEnum*)param[i].data) =
					(DummyEnum)atoi(param[i].defval);
			else
				*((DummyEnum *)param[i].data) = 0;
			break;
		case P_USHORT:
			if (param[i].defval != NULL)
				*((gushort *)param[i].data) =
					(gushort)atoi(param[i].defval);
			else
				*((gushort *)param[i].data) = 0;
			break;
		default:
			break;
		}
	}
}

void prefs_free(PrefParam *param)
{
	gint i;

	g_return_if_fail(param != NULL);

	for (i = 0; param[i].name != NULL; i++) {
		if (!param[i].data) continue;

		switch (param[i].type) {
		case P_STRING:
			s_free(*((gchar **)param[i].data));
			break;
		default:
			break;
		}
	}
}

void prefs_set_dialog(PrefParam *param)
{
	gint i;

	for (i = 0; param[i].name != NULL; i++) {
		if (param[i].widget_set_func)
			param[i].widget_set_func(&param[i]);
	}
}

void prefs_set_data_from_dialog(PrefParam *param)
{
	gint i;

	for (i = 0; param[i].name != NULL; i++) {
		if (param[i].data_set_func)
			param[i].data_set_func(&param[i]);
	}
}

void prefs_set_dialog_to_default(PrefParam *param)
{
	gint	   i;
	PrefParam  tmpparam;
	gchar	  *str_data = NULL;
	gint	   int_data;
	gushort    ushort_data;
	gboolean   bool_data;
	DummyEnum  enum_data;

	for (i = 0; param[i].name != NULL; i++) {
		if (!param[i].widget_set_func) continue;

		tmpparam = param[i];

		switch (tmpparam.type) {
		case P_STRING:
			if (tmpparam.defval) {
				if (!strncasecmp(tmpparam.defval, "ENV_", 4)) {
					str_data = s_strdup(getenv(param[i].defval + 4));
					tmpparam.data = &str_data;
					break;
				} else if (tmpparam.defval[0] == '~') {
					str_data =
						s_strconcat(get_home_dir(),
							    param[i].defval + 1,
							    NULL);
					tmpparam.data = &str_data;
					break;
				}
			}
			tmpparam.data = &tmpparam.defval;
			break;
		case P_INT:
			if (tmpparam.defval)
				int_data = atoi(tmpparam.defval);
			else
				int_data = 0;
			tmpparam.data = &int_data;
			break;
		case P_USHORT:
			if (tmpparam.defval)
				ushort_data = atoi(tmpparam.defval);
			else
				ushort_data = 0;
			tmpparam.data = &ushort_data;
			break;
		case P_BOOL:
			if (tmpparam.defval) {
				if (!strcasecmp(tmpparam.defval, "TRUE"))
					bool_data = TRUE;
				else
					bool_data = atoi(tmpparam.defval)
						? TRUE : FALSE;
			} else
				bool_data = FALSE;
			tmpparam.data = &bool_data;
			break;
		case P_ENUM:
			if (tmpparam.defval)
				enum_data = (DummyEnum)atoi(tmpparam.defval);
			else
				enum_data = 0;
			tmpparam.data = &enum_data;
			break;
		case P_OTHER:
			break;
		}
		tmpparam.widget_set_func(&tmpparam);
		s_free(str_data);
		str_data = NULL;
	}
}
