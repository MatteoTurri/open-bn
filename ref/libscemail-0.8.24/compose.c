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
#line 1 "compose.c"
#ifdef HAVE_CONFIG_H
#  include "config.h"
#endif

#include "defs.h"
#include "slib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <time.h>

#include "intl.h"
#include "compose.h"
#include "procmsg.h"
#include "procheader.h"
#include "procmime.h"
#include "base64.h"
#include "codeconv.h"
#include "utils.h"

#define B64_LINE_SIZE		57
#define B64_BUFFSIZE		77

#define MAX_REFERENCES_LEN	999
#define MAX_XMAILER_LEN		63

static void compose_generate_msgid	(gchar		*buf,
					 gint		 len,
					 const gchar	*from);
static gint compose_parse_header	(MsgInfo	*msginfo,
					 ComposeMode	 mode,
					 gchar	       **inreplyto,
					 gchar	       **references);
static gchar *compose_parse_references	(const gchar	*ref,
					 const gchar	*msgid);
static GSList *compose_get_attach_files	(MsgInfo	*msginfo);
static gint compose_write_attach	(GString	*str,
					 GSList		*attach_files,
					 const gchar	*boundary);
static void compose_attach_info_free	(AttachInfo	*ainfo);

static gchar xmailer_str[MAX_XMAILER_LEN + 1];

/* Adds a header line to str; name ends with ": ". */
#define PUT_HEADER(name, value) \
{ \
	conv_encode_header(buf, sizeof(buf), value, strlen(name)); \
	s_strchomp(buf); \
	s_string_append(str, name); \
	s_string_append(str, buf); \
	s_string_append(str, "\n"); \
}



/*
 * Builds a message in *mailmsg, which compose_free_mailmsg() frees. The text
 * is in the current charset. msginfo is the message answered, forwarded or
 * edited again, or NULL.
 */
gint compose_build_mailmsg(gchar **mailmsg, const gchar *to, const gchar *cc,
			   const gchar *bcc, const gchar *reply_to,
			   const gchar *from, const gchar *subject,
			   const gchar *body, MsgInfo *msginfo,
			   ComposeMode mode)
{
	GString *str;
	GSList *attach_files = NULL;
	gchar buf[BUFFSIZE];
	gchar *inreplyto;
	gchar *references;
	gchar *boundary = NULL;

	g_return_val_if_fail(mailmsg != NULL, -1);
	g_return_val_if_fail(to != NULL, -1);
	g_return_val_if_fail(from != NULL, -1);

	str = s_string_new("");
	if (!str)
		return -1;

	/* Date */
	get_rfc822_date(buf, sizeof(buf));
	s_string_append(str, "Date: ");
	s_string_append(str, buf);
	s_string_append(str, "\n");

	/* From */
	PUT_HEADER("From: ", from);

	/* To */
	PUT_HEADER("To: ", to);

	/* Cc */
	if (cc)
		PUT_HEADER("Cc: ", cc);

	/* Bcc */
	if (bcc)
		PUT_HEADER("Bcc: ", bcc);

	/* Subject */
	if (subject)
		PUT_HEADER("Subject: ", subject);

	/* Message-ID */
	compose_generate_msgid(buf, sizeof(buf), from);
	s_string_append(str, "Message-Id: ");
	s_string_append(str, "<");
	s_string_append(str, buf);
	s_string_append(str, ">\n");

	if (msginfo && mode != COMPOSE_NEW) {
		/* NOTE: bug: inreplyto and references are never freed */
		if (compose_parse_header(msginfo, mode, &inreplyto,
					 &references) == 0) {
			/* In-Reply-To */
			if (inreplyto) {
				snprintf(buf, sizeof(buf),
					   "In-Reply-To: <%s>\n", inreplyto);
				s_string_append(str, buf);
			}
			/* References */
			if (references) {
				snprintf(buf, sizeof(buf),
					   "References: %s\n", references);
				s_string_append(str, buf);
			}
		}
		if (mode == COMPOSE_FORWARD)
			attach_files = compose_get_attach_files(msginfo);
	}

	/* Reply-To */
	if (reply_to)
		PUT_HEADER("Reply-To: ", reply_to);

	/* X-Mailer */
	if (*xmailer_str != '\0')
		PUT_HEADER("X-Mailer: ", xmailer_str);

	/* MIME */
	s_string_append(str, "Mime-Version: 1.0\n");
	if (attach_files) {
		get_rfc822_date(buf, sizeof(buf));
		subst_char(buf, ' ', '_');
		subst_char(buf, ',', '_');
		/* NOTE: bug: boundary is never freed */
		boundary = s_strdup_printf("Multipart_%s_%08x",
					   buf, (guint)random());
		snprintf(buf, sizeof(buf),
			   "Content-Type: multipart/mixed;\n"
			   " boundary=\"%s\"\n", boundary);
		s_string_append(str, buf);
	} else {
		snprintf(buf, sizeof(buf),
			   "Content-Type: text/plain; charset=%s\n",
			   conv_get_outgoing_charset_str());
		s_string_append(str, buf);
		s_string_append(str, "Content-Transfer-Encoding: 7bit\n");
	}

	/* separator between header and body */
	s_string_append(str, "\n");

	if (attach_files) {
		s_string_append(str, "This is a multi-part message in MIME format.\n");
		s_string_append(str, "\n--");
		s_string_append(str, boundary);
		s_string_append(str, "\n");
		snprintf(buf, sizeof(buf),
			   "Content-Type: text/plain; charset=%s\n",
			   conv_get_outgoing_charset_str());
		s_string_append(str, buf);
		s_string_append(str, "Content-Transfer-Encoding: 7bit\n");
		s_string_append(str, "\n");
	}

	/* write body */
	if (body) {
		const gchar *src_codeset;
		const gchar *out_codeset;
		gchar *conv_body;

		src_codeset = conv_get_current_charset_str();
		out_codeset = conv_get_outgoing_charset_str();
		conv_body = conv_codeset_strdup(body, src_codeset, out_codeset);
		if (!conv_body) {
			s_warning("Can't convert body.\n");
			s_string_free(str, TRUE);
			return -1;
		}
		s_string_append(str, conv_body);
		s_free(conv_body);
		if (str->len > 0 && str->str[str->len - 1] != '\n')
			s_string_append(str, "\n");
	}

	if (attach_files) {
		GSList *cur;

		compose_write_attach(str, attach_files, boundary);
		for (cur = attach_files; cur != NULL; cur = cur->next)
			compose_attach_info_free((AttachInfo *)cur->data);
		s_slist_free(attach_files);
	}

	*mailmsg = str->str;
	s_string_free(str, FALSE);

	return 0;
}

void compose_free_mailmsg(gchar *mailmsg)
{
	s_free(mailmsg);
}

/* Sets the value of the X-Mailer header; returns -1 if it is too long. */
gint compose_set_xmailer(const gchar *xmailer)
{
	if (!xmailer || strlen(xmailer) > MAX_XMAILER_LEN)
		return -1;

	strcpy(xmailer_str, xmailer);

	return 0;
}





static void compose_generate_msgid(gchar *buf, gint len, const gchar *from)
{
	struct tm *lt;
	time_t t;
	gchar *addr;

	g_return_if_fail(from != NULL);

	t = get_current_time();
	lt = localtime(&t);
	addr = s_strdup(from);
	extract_address(addr);
	if (!strchr(addr, '@')) {
		gchar *tmp;

		tmp = s_strconcat(addr, "@", get_domain_name(), NULL);
		s_free(addr);
		addr = tmp;
	}

	snprintf(buf, len, "%04d%02d%02d%02d%02d%02d.%08x.%s",
		   lt->tm_year + 1900, lt->tm_mon + 1,
		   lt->tm_mday, lt->tm_hour,
		   lt->tm_min, lt->tm_sec,
		   (guint)random(), addr);

	s_free(addr);
}

static gint compose_parse_header(MsgInfo *msginfo, ComposeMode mode,
				 gchar **inreplyto, gchar **references)
{
	static HeaderEntry hentry[] = {{"References:",	NULL, FALSE},
				       {NULL,		NULL, FALSE}};

	PFSFile *fp;

	g_return_val_if_fail(msginfo != NULL, -1);

	*inreplyto = NULL;	/* without the "<" and ">" */
	*references = NULL;

	if (mode == COMPOSE_NEW || mode == COMPOSE_FORWARD) return 0;

	if ((fp = procmsg_open_message(msginfo)) == NULL) return -1;
	procheader_get_header_fields(fp, hentry);
	pfs_fclose(fp);

	if (hentry[0].body != NULL) {
		if (mode == COMPOSE_REEDIT)
			*references = hentry[0].body;
		else {
			*references = compose_parse_references
				(hentry[0].body, msginfo->msgid);
			s_free(hentry[0].body);
		}
		hentry[0].body = NULL;
	}

	if (mode == COMPOSE_REEDIT && msginfo->inreplyto)
		*inreplyto = s_strdup(msginfo->inreplyto);
	else if (mode == COMPOSE_REPLY &&
		 msginfo->msgid && *msginfo->msgid) {
		*inreplyto = s_strdup(msginfo->msgid);

		if (!*references) {
			if (msginfo->inreplyto && *msginfo->inreplyto)
				*references =
					s_strdup_printf("<%s>\n\t<%s>",
							msginfo->inreplyto,
							msginfo->msgid);
			else
				*references =
					s_strconcat("<", msginfo->msgid, ">",
						    NULL);
		}
	}

	return 0;
}

static gchar *compose_parse_references(const gchar *ref, const gchar *msgid)
{
	GSList *ref_id_list, *cur;
	GString *new_ref;
	gchar *new_ref_str;

	ref_id_list = references_list_append(NULL, ref);
	if (!ref_id_list) return NULL;
	if (msgid && *msgid)
		ref_id_list = s_slist_append(ref_id_list, s_strdup(msgid));

	for (;;) {
		gint len = 0;

		for (cur = ref_id_list; cur != NULL; cur = cur->next)
			/* "<" + Message-ID + ">" + CR+LF+TAB */
			len += strlen((gchar *)cur->data) + 5;

		if (len > MAX_REFERENCES_LEN) {
			/* remove second message-ID */
			if (ref_id_list && ref_id_list->next &&
			    ref_id_list->next->next) {
				s_free(ref_id_list->next->data);
				ref_id_list = s_slist_remove
					(ref_id_list, ref_id_list->next->data);
			} else {
				slist_free_strings(ref_id_list);
				s_slist_free(ref_id_list);
				return NULL;
			}
		} else
			break;
	}

	new_ref = s_string_new("");
	for (cur = ref_id_list; cur != NULL; cur = cur->next) {
		if (new_ref->len > 0)
			s_string_append(new_ref, "\n\t");
		s_string_append_c(new_ref, '<');
		s_string_append(new_ref, (gchar *)cur->data);
		s_string_append_c(new_ref, '>');
	}

	slist_free_strings(ref_id_list);
	s_slist_free(ref_id_list);

	new_ref_str = new_ref->str;
	s_string_free(new_ref, FALSE);

	return new_ref_str;
}


#define IS_FIRST_PART_TEXT(info) \
	((info->mime_type == MIME_TEXT || info->mime_type == MIME_TEXT_HTML) || \
	 (info->mime_type == MIME_MULTIPART && info->content_type && \
	  !strcasecmp(info->content_type, "multipart/alternative") && \
	  (info->children && \
	   (info->children->mime_type == MIME_TEXT || \
	    info->children->mime_type == MIME_TEXT_HTML))))

/* Extracts the attachments of msginfo to files, as a list of AttachInfo. */
static GSList *compose_get_attach_files(MsgInfo *msginfo)
{
	GSList *attach_files = NULL;
	MimeInfo *mimeinfo;
	MimeInfo *child;
	gchar *infile, *outfile;
	AttachInfo *ainfo;
	off_t size;

	g_return_val_if_fail(msginfo != NULL, NULL);

	mimeinfo = procmime_scan_message(msginfo);
	if (!mimeinfo) return NULL;
	child = mimeinfo->children;
	if (!child || IS_FIRST_PART_TEXT(mimeinfo)) {
		procmime_mimeinfo_free_all(mimeinfo);
		return NULL;
	}

	/* skip first text (presumably message body) */
	if (IS_FIRST_PART_TEXT(child))
		child = child->next;

	infile = procmsg_get_message_file_path(msginfo);

	while (child != NULL) {
		if (child->children || child->mime_type == MIME_MULTIPART) {
			child = procmime_mimeinfo_next(child);
			continue;
		}

		/* NOTE: bug: outfile is never freed */
		outfile = procmime_get_tmp_file_name(child);
		if (procmime_get_part(outfile, infile, child) < 0) {
			s_warning("Can't get the part of multipart message.");
			child = child->next;
			continue;
		}

		size = get_file_size(outfile);
		if (size <= 0) {
			pfs_unlink(outfile);
			child = child->next;
			continue;
		}

		ainfo = g_new0(AttachInfo, 1);
		ainfo->file = s_strdup(outfile);
		if (child->content_type)
			ainfo->content_type = s_strdup(child->content_type);
		else
			ainfo->content_type =
				s_strdup("application/octet-stream");
		if (!s_strncasecmp(ainfo->content_type, "text", 4))
			ainfo->encoding =
				procmime_get_encoding_for_file(outfile);
		else if (!s_strcasecmp(ainfo->content_type,
				       "message/rfc822")) {
			if (procmime_get_encoding_for_file(outfile)
			    == ENC_7BIT)
				ainfo->encoding = ENC_7BIT;
			else
				ainfo->encoding = ENC_8BIT;
		} else
			ainfo->encoding = ENC_BASE64;
		ainfo->name = s_strdup(child->filename ? child->filename
				       : child->name);
		ainfo->size = size;
		attach_files = s_slist_append(attach_files, ainfo);
		/* NOTE: bug: the parts after a nested multipart are left out */
		child = child->next;
	}

	s_free(infile);
	procmime_mimeinfo_free_all(mimeinfo);

	return attach_files;
}
#undef IS_FIRST_PART_TEXT

static gint compose_write_attach(GString *str, GSList *attach_files,
				 const gchar *boundary)
{
	GSList *cur;
	AttachInfo *ainfo;
	PFSFile *attach_fp;
	gchar buf[BUFFSIZE];
	gint len;

	g_return_val_if_fail(str != NULL, -1);
	g_return_val_if_fail(attach_files != NULL, -1);

	for (cur = attach_files; cur != NULL; cur = cur->next) {
		ainfo = (AttachInfo *)cur->data;

		if ((attach_fp = pfs_fopen(ainfo->file, "rb")) == NULL) {
			s_warning("Can't open file %s\n", ainfo->file);
			continue;
		}

		s_string_append(str, "\n--");
		s_string_append(str, boundary);
		s_string_append(str, "\n");

		if (!strcmp2(ainfo->content_type, "message/rfc822")) {
			s_string_append(str, "Content-Type: ");
			s_string_append(str, ainfo->content_type);
			s_string_append(str, "\n");
			s_string_append(str, "Content-Disposition: inline\n");
		} else {
			s_string_append(str, "Content-Type: ");
			s_string_append(str, ainfo->content_type);
			if (ainfo->name) {
				conv_encode_header(buf, sizeof(buf),
						   ainfo->name, 12);
				s_string_append(str, ";\n name=\"");
				s_string_append(str, buf);
				s_string_append(str, "\"");
			}
			s_string_append(str, "\n");
			s_string_append(str, "Content-Disposition: attachment");
			if (ainfo->name) {
				s_string_append(str, ";\n filename=\"");
				s_string_append(str, buf);
				s_string_append(str, "\"");
			}
			s_string_append(str, "\n");
		}

		s_string_append(str, "Content-Transfer-Encoding: ");
		s_string_append(str, procmime_get_encoding_str(ainfo->encoding));
		s_string_append(str, "\n\n");

		if (ainfo->encoding == ENC_BASE64) {
			gchar inbuf[B64_LINE_SIZE], outbuf[B64_BUFFSIZE];

			while ((len = pfs_fread(inbuf, sizeof(gchar),
						B64_LINE_SIZE, attach_fp))
			       == B64_LINE_SIZE) {
				base64_encode(outbuf, inbuf, B64_LINE_SIZE);
				s_string_append(str, outbuf);
				s_string_append(str, "\n");
			}
			if (len > 0 && len < B64_LINE_SIZE) {
				base64_encode(outbuf, inbuf, len);
				s_string_append(str, outbuf);
				s_string_append(str, "\n");
			}
		} else {
			while (pfs_fgets(buf, sizeof(buf), attach_fp) != NULL) {
				strcrchomp(buf);
				s_string_append(str, buf);
			}
		}

		pfs_fclose(attach_fp);
	}

	snprintf(buf, sizeof(buf), "\n--%s--\n", boundary);
	s_string_append(str, buf);

	return 0;
}

static void compose_attach_info_free(AttachInfo *ainfo)
{
	if (ainfo->file) {
		pfs_unlink(ainfo->file);
		s_free(ainfo->file);
	}
	s_free(ainfo->content_type);
	s_free(ainfo->name);
	s_free(ainfo);
}
