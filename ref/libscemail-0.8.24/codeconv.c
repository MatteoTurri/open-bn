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
#line 1 "codeconv.c"
#ifdef HAVE_CONFIG_H
#  include "config.h"
#endif

#include "slib.h"
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>

#include "intl.h"
#include "codeconv.h"
#include "unmime.h"
#include "base64.h"
#include "utils.h"
#include "prefs_common.h"

typedef enum
{
	JIS_ASCII,
	JIS_KANJI,
	JIS_HWKANA,
	JIS_AUXKANJI
} JISState;

#define SUBST_CHAR	'_'
#define ESC		'\033'

/* The longest character of UTF-8 for a code of UCS-2 */
#define UTF8_MB_MAX	3

#define iseuckanji(c) \
	(((c) & 0xff) >= 0xa1 && ((c) & 0xff) <= 0xfe)
#define iseuchwkana1(c) \
	(((c) & 0xff) == 0x8e)
#define iseuchwkana2(c) \
	(((c) & 0xff) >= 0xa1 && ((c) & 0xff) <= 0xdf)
#define iseucaux(c) \
	(((c) & 0xff) == 0x8f)
#define isunprintableeuckanji(c) \
	(((c) & 0xff) >= 0xa9 && ((c) & 0xff) <= 0xaf)
#define issjiskanji1(c) \
	((((c) & 0xff) >= 0x81 && ((c) & 0xff) <= 0x9f) || \
	 (((c) & 0xff) >= 0xe0 && ((c) & 0xff) <= 0xfc))
#define issjiskanji2(c) \
	((((c) & 0xff) >= 0x40 && ((c) & 0xff) <= 0x7e) || \
	 (((c) & 0xff) >= 0x80 && ((c) & 0xff) <= 0xfc))
#define issjishwkana(c) \
	(((c) & 0xff) >= 0xa1 && ((c) & 0xff) <= 0xdf)

#define K_IN()				\
	if (state != JIS_KANJI) {	\
		*out++ = ESC;		\
		*out++ = '$';		\
		*out++ = 'B';		\
		state = JIS_KANJI;	\
	}

#define K_OUT()				\
	if (state != JIS_ASCII) {	\
		*out++ = ESC;		\
		*out++ = '(';		\
		*out++ = 'B';		\
		state = JIS_ASCII;	\
	}

#define HW_IN()				\
	if (state != JIS_HWKANA) {	\
		*out++ = ESC;		\
		*out++ = '(';		\
		*out++ = 'I';		\
		state = JIS_HWKANA;	\
	}

#define AUX_IN()			\
	if (state != JIS_AUXKANJI) {	\
		*out++ = ESC;		\
		*out++ = '$';		\
		*out++ = '(';		\
		*out++ = 'D';		\
		state = JIS_AUXKANJI;	\
	}

/* A table of 65536 codes, stored as bytes, the low one first. */
typedef union {
	guint8  bytes[0x10000 * 2];
	guint16 code[0x10000];
} CodeTable;

/*
 * JIS X 0208, with the extensions of code page 932, to UCS-2 and back; 0 if
 * there is no character. In both the JIS codes below 0x100 are ASCII and the
 * single-byte kana (0xa1 - 0xdf).
 */
static CodeTable jis_ucs2_table = {{
#include "../../assets/modules/mailer/jis_to_ucs2.inc"
}};

static CodeTable ucs2_jis_table = {{
#include "../../assets/modules/mailer/ucs2_to_jis.inc"
}};

void conv_jistoeuc(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	const guchar *in = inbuf;
	guchar *out = outbuf;
	JISState state = JIS_ASCII;

	while (*in != '\0') {
		if (*in == ESC) {
			in++;
			if (*in == '$') {
				if (*(in + 1) == '@' || *(in + 1) == 'B') {
					state = JIS_KANJI;
					in += 2;
				} else if (*(in + 1) == '(' &&
					   *(in + 2) == 'D') {
					state = JIS_AUXKANJI;
					in += 3;
				} else {
					/* unknown escape sequence */
					state = JIS_ASCII;
				}
			} else if (*in == '(') {
				if (*(in + 1) == 'B' || *(in + 1) == 'J') {
					state = JIS_ASCII;
					in += 2;
				} else if (*(in + 1) == 'I') {
					state = JIS_HWKANA;
					in += 2;
				} else {
					/* unknown escape sequence */
					state = JIS_ASCII;
				}
			} else {
				/* unknown escape sequence */
				state = JIS_ASCII;
			}
		} else if (*in == 0x0e) {
			state = JIS_HWKANA;
			in++;
		} else if (*in == 0x0f) {
			state = JIS_ASCII;
			in++;
		} else {
			switch (state) {
			case JIS_ASCII:
				*out++ = *in++;
				break;
			case JIS_KANJI:
				*out++ = *in++ | 0x80;
				if (*in == '\0') break;
				*out++ = *in++ | 0x80;
				break;
			case JIS_HWKANA:
				*out++ = 0x8e;
				*out++ = *in++ | 0x80;
				break;
			case JIS_AUXKANJI:
				*out++ = 0x8f;
				*out++ = *in++ | 0x80;
				if (*in == '\0') break;
				*out++ = *in++ | 0x80;
				break;
			}
		}
	}

	*out = '\0';
}

void conv_euctojis(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	const guchar *in = inbuf;
	guchar *out = outbuf;
	JISState state = JIS_ASCII;

	while (*in != '\0') {
		if (isascii(*in)) {
			K_OUT();
			*out++ = *in++;
		} else if (iseuckanji(*in)) {
			if (iseuckanji(*(in + 1))) {
				K_IN();
				*out++ = *in++ & 0x7f;
				*out++ = *in++ & 0x7f;
			} else {
				K_OUT();
				*out++ = SUBST_CHAR;
				in++;
				if (*in != '\0' && !isascii(*in)) {
					*out++ = SUBST_CHAR;
					in++;
				}
			}
		} else if (iseuchwkana1(*in)) {
			in++;
			if (iseuchwkana2(*in)) {
				HW_IN();
				*out++ = *in++ & 0x7f;
			} else {
				K_OUT();
				if (*in != '\0' && !isascii(*in)) {
					*out++ = SUBST_CHAR;
					in++;
				}
			}
		} else if (iseucaux(*in)) {
			in++;
			if (iseuckanji(*in) && iseuckanji(*(in + 1))) {
				AUX_IN();
				*out++ = *in++ & 0x7f;
				*out++ = *in++ & 0x7f;
			} else {
				K_OUT();
				if (*in != '\0' && !isascii(*in)) {
					*out++ = SUBST_CHAR;
					in++;
					if (*in != '\0' && !isascii(*in)) {
						*out++ = SUBST_CHAR;
						in++;
					}
				}
			}
		} else {
			K_OUT();
			*out++ = SUBST_CHAR;
			in++;
		}
	}

	K_OUT();
	*out = '\0';
}

void conv_sjistoeuc(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	const guchar *in = inbuf;
	guchar *out = outbuf;

	while (*in != '\0') {
		if (isascii(*in)) {
			*out++ = *in++;
		} else if (issjiskanji1(*in)) {
			if (issjiskanji2(*(in + 1))) {
				guchar out1 = *in;
				guchar out2 = *(in + 1);
				guchar row;

				row = out1 < 0xa0 ? 0x70 : 0xb0;
				if (out2 < 0x9f) {
					out1 = (out1 - row) * 2 - 1;
					out2 -= out2 > 0x7f ? 0x20 : 0x1f;
				} else {
					out1 = (out1 - row) * 2;
					out2 -= 0x7e;
				}

				*out++ = out1 | 0x80;
				*out++ = out2 | 0x80;
				in += 2;
			} else {
				*out++ = SUBST_CHAR;
				in++;
				if (*in != '\0' && !isascii(*in)) {
					*out++ = SUBST_CHAR;
					in++;
				}
			}
		} else if (issjishwkana(*in)) {
			*out++ = 0x8e;
			*out++ = *in++;
		} else {
			*out++ = SUBST_CHAR;
			in++;
		}
	}

	*out = '\0';
}

void conv_anytoeuc(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	switch (conv_guess_encoding(inbuf)) {
	case C_ISO_2022_JP:
		conv_jistoeuc(outbuf, outlen, inbuf);
		break;
	case C_SHIFT_JIS:
		conv_sjistoeuc(outbuf, outlen, inbuf);
		break;
	default:
		strncpy2(outbuf, inbuf, outlen);
		break;
	}
}

void conv_anytojis(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	switch (conv_guess_encoding(inbuf)) {
	case C_EUC_JP:
		conv_euctojis(outbuf, outlen, inbuf);
		break;
	case C_UTF_8:
		conv_utf8tojis(outbuf, outlen, inbuf);
		break;
	default:
		strncpy2(outbuf, inbuf, outlen);
		break;
	}
}

/* Returns the length of the character. */
static gint conv_ucs2toutf8(guchar *outbuf, guint16 ucs2)
{
	if (ucs2 < 0x80) {
		outbuf[0] = ucs2;
		return 1;
	} else if (ucs2 >= 0x80 && ucs2 <= 0x7ff) {
		outbuf[0] = 0xc0 | (ucs2 >> 6);
		outbuf[1] = 0x80 | (ucs2 & 0x3f);
		return 2;
	} else {
		outbuf[0] = 0xe0 | (ucs2 >> 12);
		outbuf[1] = 0x80 | ((ucs2 >> 6) & 0x3f);
		outbuf[2] = 0x80 | (ucs2 & 0x3f);
		return 3;
	}
}

/* The marks of the voiced (dakuten) and of the semi-voiced (handakuten) kana */
#define JIS_HWDAKUTEN		0x5e
#define JIS_HWHANDAKUTEN	0x5f

/*
 * Converts a single-byte kana to JIS X 0208. sound_sym is the byte after it: a
 * sound mark is joined with the kana if there is a character for the two.
 * Returns the number of bytes used, 0 if jis_code is not a kana.
 */
static gint conv_jis_hantozen(guchar *outbuf, guchar jis_code, guchar sound_sym)
{
	static guint16 h2z_tbl[] = {
		/* 0x20 - 0x2f */
		0x0000, 0x2123, 0x2156, 0x2157, 0x2122, 0x2126, 0x2572, 0x2521,
		0x2523, 0x2525, 0x2527, 0x2529, 0x2563, 0x2565, 0x2567, 0x2543,
		/* 0x30 - 0x3f */
		0x213c, 0x2522, 0x2524, 0x2526, 0x2528, 0x252a, 0x252b, 0x252d,
		0x252f, 0x2531, 0x2533, 0x2535, 0x2537, 0x2539, 0x253b, 0x253d,
		/* 0x40 - 0x4f */
		0x253f, 0x2541, 0x2544, 0x2546, 0x2548, 0x254a, 0x254b, 0x254c,
		0x254d, 0x254e, 0x254f, 0x2552, 0x2555, 0x2558, 0x255b, 0x255e,
		/* 0x50 - 0x5f */
		0x255f, 0x2560, 0x2561, 0x2562, 0x2564, 0x2566, 0x2568, 0x2569,
		0x256a, 0x256b, 0x256c, 0x256d, 0x256f, 0x2573, 0x212b, 0x212c
	};

	static guint16 dakuten_tbl[] = {
		/* 0x30 - 0x3f */
		0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x252c, 0x252e,
		0x2530, 0x2532, 0x2534, 0x2536, 0x2538, 0x253a, 0x253c, 0x253e,
		/* 0x40 - 0x4f */
		0x2540, 0x2542, 0x2545, 0x2547, 0x2549, 0x0000, 0x0000, 0x0000,
		0x0000, 0x0000, 0x2550, 0x2553, 0x2556, 0x2559, 0x255c, 0x0000
	};

	static guint16 handakuten_tbl[] = {
		/* 0x4a - 0x4e */
		0x2551, 0x2554, 0x2557, 0x255a, 0x255d
	};

	guint16 out_code;

	jis_code &= 0x7f;
	sound_sym &= 0x7f;

	if (jis_code < 0x21 || jis_code > 0x5f)
		return 0;

	if (sound_sym == JIS_HWDAKUTEN &&
	    jis_code >= 0x36 && jis_code <= 0x4e) {
		out_code = dakuten_tbl[jis_code - 0x30];
		if (out_code != 0) {
			*outbuf = out_code >> 8;
			*(outbuf + 1) = out_code & 0xff;
			return 2;
		}
	}

	if (sound_sym == JIS_HWHANDAKUTEN &&
	    jis_code >= 0x4a && jis_code <= 0x4e) {
		out_code = handakuten_tbl[jis_code - 0x4a];
		*outbuf = out_code >> 8;
		*(outbuf + 1) = out_code & 0xff;
		return 2;
	}

	out_code = h2z_tbl[jis_code - 0x20];
	*outbuf = out_code >> 8;
	*(outbuf + 1) = out_code & 0xff;
	return 1;
}

void conv_jistoutf8(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	const guchar *in = inbuf;
	guchar *out = outbuf;
	JISState state = JIS_ASCII;
	guchar utf8[4];
	guchar kana[2];
	gint len;

	while (*in != '\0') {
		if (*in == ESC) {
			in++;
			if (*in == '$') {
				if (*(in + 1) == '@' || *(in + 1) == 'B') {
					state = JIS_KANJI;
					in += 2;
				} else if (*(in + 1) == '(' &&
					   *(in + 2) == 'D') {
					state = JIS_AUXKANJI;
					in += 3;
				} else {
					/* unknown escape sequence */
					state = JIS_ASCII;
				}
			} else if (*in == '(') {
				if (*(in + 1) == 'B' || *(in + 1) == 'J') {
					state = JIS_ASCII;
					in += 2;
				} else if (*(in + 1) == 'I') {
					state = JIS_HWKANA;
					in += 2;
				} else {
					/* unknown escape sequence */
					state = JIS_ASCII;
				}
			} else {
				/* unknown escape sequence */
				state = JIS_ASCII;
			}
		} else if (*in == 0x0e) {
			state = JIS_HWKANA;
			in++;
		} else if (*in == 0x0f) {
			state = JIS_ASCII;
			in++;
		} else {
			guint16 jis = 0;

			switch (state) {
			case JIS_ASCII:
				*out++ = *in++ & 0x7f;
				break;
			case JIS_KANJI:
				if (*(in + 1) == '\0') {
					in++;
					break;
				}
				jis = (*in << 8) | *(in + 1);
				in += 2;
				break;
			case JIS_HWKANA:
				len = conv_jis_hantozen(kana, *in, *(in + 1));
				if (len == 0) {
					in++;
					break;
				}
				in += len;
				jis = (kana[0] << 8) | kana[1];
				break;
			case JIS_AUXKANJI:
				in++;
				if (*in != '\0') in++;
				break;
			}

			if (jis) {
				guint16 ucs2 = jis_ucs2_table.code[jis];

				if (ucs2) {
					len = conv_ucs2toutf8(utf8, ucs2);
					memcpy(out, utf8, len);
					out += len;
				}
			}
		}
	}

	*out = '\0';
}

void conv_utf8tojis(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	const guchar *in = inbuf;
	guchar *out = outbuf;
	JISState state = JIS_ASCII;

	while (*in != '\0') {
		guint16 ucs2 = 0;

		switch (conv_utf8_mblen(in, UTF8_MB_MAX)) {
		case 1:
			ucs2 = *in;
			in++;
			break;
		case 2:
			ucs2 = ((*in & 0x1f) << 6) | (*(in + 1) & 0x3f);
			in += 2;
			break;
		case 3:
			ucs2 = ((*in & 0x0f) << 12) |
				((*(in + 1) & 0x3f) << 6) |
				(*(in + 2) & 0x3f);
			in += 3;
			break;
		default:
			in++;
			break;
		}

		if (ucs2) {
			guint16 jis = ucs2_jis_table.code[ucs2];

			if (!jis) continue;	/* NOTE: bug: a character that JIS does not have is dropped, without SUBST_CHAR */

			if (jis >= 0xa1 && jis <= 0xdf) {
				guchar kanji[2];

				conv_jis_hantozen(kanji, jis, 0);
				K_IN();
				*out++ = kanji[0];
				*out++ = kanji[1];
			} else if (jis < 0x100) {
				K_OUT();
				*out++ = jis;
			} else {
				K_IN();
				*out++ = (jis >> 8) & 0x7f;
				*out++ = jis & 0x7f;
			}
		} else {
			K_OUT();
			*out++ = SUBST_CHAR;
		}
	}

	K_OUT();
	*out = '\0';
}

void conv_sjistoutf8(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	gchar *buf;
	gint buflen;

	buflen = strlen(inbuf) * 2 + 1;
	buf = s_malloc(buflen);
	conv_sjistoeuc(buf, buflen, inbuf);
	conv_euctoutf8(outbuf, outlen, buf);
	s_free(buf);
}

void conv_euctoutf8(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	const guchar *in = inbuf;
	guchar *out = outbuf;
	guchar kanji[2];
	guchar utf8[4];
	guint16 jis;
	guint16 ucs2;
	gint len;

	while (*in != '\0') {
		if (isascii(*in)) {
			*out++ = *in++;
		} else if (iseuckanji(*in)) {
			if (iseuckanji(*(in + 1))) {
				jis = ((*in & 0x7f) << 8) | (*(in + 1) & 0x7f);
				ucs2 = jis_ucs2_table.code[jis];
				if (ucs2) {
					len = conv_ucs2toutf8(utf8, ucs2);
					memcpy(out, utf8, len);
					out += len;
				}
				in += 2;
			} else {
				*out++ = SUBST_CHAR;
				in++;
				if (*in != '\0' && !isascii(*in)) {
					*out++ = SUBST_CHAR;
					in++;
				}
			}
		} else if (iseuchwkana1(*in)) {
			if (iseuchwkana2(*(in + 1))) {
				if (iseuchwkana1(*(in + 2)) &&
				    iseuchwkana2(*(in + 3)))
					len = conv_jis_hantozen
						(kanji, *(in + 1), *(in + 3));
				else
					len = conv_jis_hantozen
						(kanji, *(in + 1), 0);
				if (len == 0) {
					in += 2;
					continue;
				}
				in += len * 2;
				jis = (kanji[0] << 8) | kanji[1];
				ucs2 = jis_ucs2_table.code[jis];
				if (ucs2) {
					len = conv_ucs2toutf8(utf8, ucs2);
					memcpy(out, utf8, len);
					out += len;
				}
			} else {
				in++;
				if (*in != '\0' && !isascii(*in)) {
					*out++ = SUBST_CHAR;
					in++;
				}
			}
		} else if (iseucaux(*in)) {
			in++;
			if (iseuckanji(*in) && iseuckanji(*(in + 1))) {
				in += 2;
			} else {
				if (*in != '\0' && !isascii(*in)) {
					*out++ = SUBST_CHAR;
					in++;
					if (*in != '\0' && !isascii(*in)) {
						*out++ = SUBST_CHAR;
						in++;
					}
				}
			}
		} else {
			*out++ = SUBST_CHAR;
			in++;
		}
	}

	*out = '\0';
}

void conv_anytoutf8(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	switch (conv_guess_encoding(inbuf)) {
	case C_ISO_2022_JP:
		conv_jistoutf8(outbuf, outlen, inbuf);
		break;
	case C_SHIFT_JIS:
		conv_sjistoutf8(outbuf, outlen, inbuf);
		break;
	case C_EUC_JP:
		conv_euctoutf8(outbuf, outlen, inbuf);
		break;
	default:
		strncpy2(outbuf, inbuf, outlen);
		break;
	}
}

/*
 * Returns the length of the UTF-8 character at str, or -1 if it is not valid
 * or longer than maxlen. The codes above 0xffff (4 bytes) are not valid.
 */
gint conv_utf8_mblen(const gchar *str, gint maxlen)
{
	const guchar *p = str;

	if (!str)
		return 0;

	/* ASCII */
	if (*str >= 0)
		return 1;

	if ((*p & 0xe0) == 0xc0) {
		if ((*(p + 1) & 0xc0) == 0x80)
			return (guint)maxlen < 2 ? -1 : 2;
		return -1;
	}
	if ((*p & 0xf0) == 0xe0) {
		if ((*(p + 1) & 0xc0) == 0x80 && (*(p + 2) & 0xc0) == 0x80)
			return (guint)maxlen < 3 ? -1 : 3;
		return -1;
	}

	return -1;
}

void conv_unreadable_eucjp(gchar *str)
{
	register guchar *p = str;

	while (*p != '\0') {
		if (isascii(*p)) {
			/* convert CR+LF -> LF */
			if (*p == '\r' && *(p + 1) == '\n')
				memmove(p, p + 1, strlen(p));
			/* printable 7 bit code */
			p++;
		} else if (iseuckanji(*p)) {
			if (iseuckanji(*(p + 1)) && !isunprintableeuckanji(*p))
				/* printable euc-jp code */
				p += 2;
			else {
				/* substitute unprintable code */
				*p++ = SUBST_CHAR;
				if (*p != '\0') {
					if (isascii(*p))
						p++;
					else
						*p++ = SUBST_CHAR;
				}
			}
		} else if (iseuchwkana1(*p)) {
			if (iseuchwkana2(*(p + 1)))
				/* euc-jp hankaku kana */
				p += 2;
			else
				*p++ = SUBST_CHAR;
		} else if (iseucaux(*p)) {
			if (iseuckanji(*(p + 1)) && iseuckanji(*(p + 2))) {
				/* auxiliary kanji */
				p += 3;
			} else
				*p++ = SUBST_CHAR;
		} else
			/* substitute unprintable 1 byte code */
			*p++ = SUBST_CHAR;
	}
}

void conv_unreadable_8bit(gchar *str)
{
	register guchar *p = str;

	while (*p != '\0') {
		/* convert CR+LF -> LF */
		if (*p == '\r' && *(p + 1) == '\n')
			memmove(p, p + 1, strlen(p));
		else if (!isascii(*p)) *p = SUBST_CHAR;
		p++;
	}
}

void conv_unreadable_latin(gchar *str)
{
	register guchar *p = str;

	while (*p != '\0') {
		/* convert CR+LF -> LF */
		if (*p == '\r' && *(p + 1) == '\n')
			memmove(p, p + 1, strlen(p));
		else if ((*p & 0xff) >= 0x80 && (*p & 0xff) <= 0x9f)
			*p = SUBST_CHAR;
		p++;
	}
}

#define NCV	'\0'

void conv_mb_alnum(gchar *str)
{
	static guchar char_tbl[] = {
		/* 0xa0 - 0xaf */
		NCV, ' ', NCV, NCV, ',', '.', NCV, ':',
		';', '?', '!', NCV, NCV, NCV, NCV, NCV,
		/* 0xb0 - 0xbf */
		NCV, NCV, NCV, NCV, NCV, NCV, NCV, NCV,
		NCV, NCV, NCV, NCV, NCV, NCV, NCV, NCV,
		/* 0xc0 - 0xcf */
		NCV, NCV, NCV, NCV, NCV, NCV, NCV, NCV,
		NCV, NCV, '(', ')', NCV, NCV, '[', ']',
		/* 0xd0 - 0xdf */
		'{', '}', NCV, NCV, NCV, NCV, NCV, NCV,
		NCV, NCV, NCV, NCV, '+', '-', NCV, NCV,
		/* 0xe0 - 0xef */
		NCV, '=', NCV, '<', '>', NCV, NCV, NCV,
		NCV, NCV, NCV, NCV, NCV, NCV, NCV, NCV
	};

	register guchar *p = str;
	register gint len;

	len = strlen(str);

	while (len > 1) {
		if (*p == 0xa3) {
			register guchar ch = *(p + 1);

			if (ch >= 0xb0 && ch <= 0xfa) {
				/* [a-zA-Z] */
				*p = ch & 0x7f;
				p++;
				len--;
				memmove(p, p + 1, len);
				len--;
			} else  {
				p += 2;
				len -= 2;
			}
		} else if (*p == 0xa1) {
			register guchar ch = *(p + 1);

			if (ch >= 0xa0 && ch <= 0xef &&
			    NCV != char_tbl[ch - 0xa0]) {
				*p = char_tbl[ch - 0xa0];
				p++;
				len--;
				memmove(p, p + 1, len);
				len--;
			} else {
				p += 2;
				len -= 2;
			}
		} else if (iseuckanji(*p)) {
			p += 2;
			len -= 2;
		} else {
			p++;
			len--;
		}
	}
}

CharSet conv_guess_encoding(const gchar *str)	/* NOTE: bug: does not know UTF-8, which is taken for Shift_JIS or EUC */
{
	const guchar *p = str;
	CharSet guessed = C_US_ASCII;

	while (*p != '\0') {
		if (*p == ESC && (*(p + 1) == '$' || *(p + 1) == '(')) {
			if (guessed == C_US_ASCII)
				return C_ISO_2022_JP;
			p += 2;
		} else if (isascii(*p)) {
			p++;
		} else if (iseuckanji(*p) && iseuckanji(*(p + 1))) {
			if (*p >= 0xfd && *p <= 0xfe)
				return C_EUC_JP;
			else if (guessed == C_SHIFT_JIS) {
				if ((issjiskanji1(*p) &&
				     issjiskanji2(*(p + 1))) ||
				    issjishwkana(*p))
					guessed = C_SHIFT_JIS;
				else
					guessed = C_EUC_JP;
			} else
				guessed = C_EUC_JP;
			p += 2;
		} else if (issjiskanji1(*p) && issjiskanji2(*(p + 1))) {
			if (iseuchwkana1(*p) && iseuchwkana2(*(p + 1)))
				guessed = C_SHIFT_JIS;
			else
				return C_SHIFT_JIS;
			p += 2;
		} else if (issjishwkana(*p)) {
			guessed = C_SHIFT_JIS;
			p++;
		} else {
			p++;
		}
	}

	return guessed;
}

void conv_jistodisp(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	conv_jistoutf8(outbuf, outlen, inbuf);
}

void conv_sjistodisp(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	conv_sjistoutf8(outbuf, outlen, inbuf);
}

void conv_euctodisp(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	conv_euctoutf8(outbuf, outlen, inbuf);
}

void conv_anytodisp(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	conv_anytoutf8(outbuf, outlen, inbuf);
}

void conv_ustodisp(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	strncpy2(outbuf, inbuf, outlen);
	conv_unreadable_8bit(outbuf);
}

void conv_latintodisp(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	strncpy2(outbuf, inbuf, outlen);
	conv_unreadable_latin(outbuf);
}

void conv_noconv(gchar *outbuf, gint outlen, const gchar *inbuf)
{
	strncpy2(outbuf, inbuf, outlen);
}

CodeConverter *conv_code_converter_new(const gchar *charset)
{
	CodeConverter *conv;

	conv = g_new0(CodeConverter, 1);
	conv->code_conv_func = conv_get_code_conv_func(charset);
	conv->charset_str = s_strdup(charset);
	conv->charset = conv_get_charset_from_str(charset);

	return conv;
}

void conv_code_converter_destroy(CodeConverter *conv)
{
	s_free(conv->charset_str);
	s_free(conv);
}

gint conv_convert(CodeConverter *conv, gchar *outbuf, gint outlen,
		  const gchar *inbuf)
{
	conv->code_conv_func(outbuf, outlen, inbuf);

	return 0;
}

gchar *conv_codeset_strdup(const gchar *inbuf,
			   const gchar *src_codeset, const gchar *dest_codeset)
{
	gchar *buf;
	size_t len;
	CharSet src_charset = C_AUTO, dest_charset = C_AUTO;

	if (!dest_codeset) {
		CodeConvFunc func;

		func = conv_get_code_conv_func(src_codeset);
		if (func != conv_noconv) {
			len = strlen(inbuf) * 3 + 1;
			buf = s_malloc(len);
			if (!buf) return NULL;
			func(buf, len, inbuf);
			buf = s_realloc(buf, strlen(buf) + 1);
			return buf;
		}
	}

	/* don't convert if src and dest codeset are identical */
	if (src_codeset && dest_codeset &&
	    !strcasecmp(src_codeset, dest_codeset))
		return s_strdup(inbuf);

	if (src_codeset) {
		if (!strcasecmp(src_codeset, CS_UTF_8))
			src_charset = C_UTF_8;
		else if (!strcasecmp(src_codeset, CS_EUC_JP) ||
			 !strcasecmp(src_codeset, CS_EUCJP))
			src_charset = C_EUC_JP;
		else if (!strcasecmp(src_codeset, CS_SHIFT_JIS) ||
			 !strcasecmp(src_codeset, CS_SHIFT__JIS) ||
			 !strcasecmp(src_codeset, CS_SJIS))
			src_charset = C_SHIFT_JIS;
		else if (!strcasecmp(src_codeset, CS_ISO_2022_JP))
			src_charset = C_ISO_2022_JP;
	}
	if (dest_codeset) {
		if (!strcasecmp(dest_codeset, CS_UTF_8))
			dest_charset = C_UTF_8;
		else if (!strcasecmp(dest_codeset, CS_EUC_JP) ||
			 !strcasecmp(dest_codeset, CS_EUCJP))
			dest_charset = C_EUC_JP;
		else if (!strcasecmp(dest_codeset, CS_SHIFT_JIS) ||
			 !strcasecmp(dest_codeset, CS_SHIFT__JIS) ||
			 !strcasecmp(dest_codeset, CS_SJIS))
			dest_charset = C_SHIFT_JIS;
		else if (!strcasecmp(dest_codeset, CS_ISO_2022_JP))
			dest_charset = C_ISO_2022_JP;
	}

	len = strlen(inbuf) * 3 + 1;	/* NOTE: bug: 2 bytes short for UTF-8 characters of 2 bytes to ISO-2022-JP */
	buf = s_malloc(len);
	if (!buf) return NULL;

	if (src_charset == C_UTF_8 && dest_charset == C_ISO_2022_JP)
		conv_utf8tojis(buf, len, inbuf);
	else if (src_charset == C_ISO_2022_JP && dest_charset == C_UTF_8)
		conv_jistoutf8(buf, len, inbuf);
	else if (src_charset == C_EUC_JP && dest_charset == C_UTF_8)
		conv_euctoutf8(buf, len, inbuf);
	else if (src_charset == C_EUC_JP && dest_charset == C_ISO_2022_JP)
		conv_euctojis(buf, len, inbuf);
	else if (src_charset == C_ISO_2022_JP && dest_charset == C_EUC_JP)
		conv_jistoeuc(buf, len, inbuf);
	else if (dest_charset == C_ISO_2022_JP)
		conv_anytojis(buf, len, inbuf);
	else
		strcpy(buf, inbuf);

	buf = s_realloc(buf, strlen(buf) + 1);

	return buf;
}

CodeConvFunc conv_get_code_conv_func(const gchar *charset)
{
	CodeConvFunc code_conv;
	CharSet cur_charset;

	if (!charset) {
		cur_charset = conv_get_current_charset();
		if (cur_charset == C_UTF_8 || cur_charset == C_EUC_JP ||
		    cur_charset == C_SHIFT_JIS)
			return conv_anytodisp;
		else
			return conv_noconv;
	}

	if (!strcasecmp(charset, CS_ISO_2022_JP) ||
	    !strcasecmp(charset, CS_ISO_2022_JP_2))
		code_conv = conv_jistodisp;
	else if (!strcasecmp(charset, CS_US_ASCII))
		code_conv = conv_ustodisp;
	else if (!strncasecmp(charset, CS_ISO_8859_1, 10))
		code_conv = conv_latintodisp;
	else if (!strncasecmp(charset, "ISO-8859-", 9))
		code_conv = conv_latintodisp;
	else if (!strcasecmp(charset, CS_SHIFT_JIS) ||
		 !strcasecmp(charset, "SHIFT-JIS")  ||
		 !strcasecmp(charset, "SJIS")       ||
		 !strcasecmp(charset, "X-SJIS"))
		code_conv = conv_sjistodisp;
	else if (!strcasecmp(charset, CS_EUC_JP) ||
		 !strcasecmp(charset, CS_EUCJP))
		code_conv = conv_euctodisp;
	else
		code_conv = conv_noconv;

	return code_conv;
}

static const struct {
	CharSet charset;
	gchar *const name;
} charsets[] = {
	{C_US_ASCII,		CS_US_ASCII},
	{C_US_ASCII,		CS_ANSI_X3_4_1968},
	{C_UTF_8,		CS_UTF_8},
	{C_ISO_8859_1,		CS_ISO_8859_1},
	{C_ISO_8859_2,		CS_ISO_8859_2},
	{C_ISO_8859_4,		CS_ISO_8859_4},
	{C_ISO_8859_5,		CS_ISO_8859_5},
	{C_ISO_8859_7,		CS_ISO_8859_7},
	{C_ISO_8859_8,		CS_ISO_8859_8},
	{C_ISO_8859_9,		CS_ISO_8859_9},
	{C_ISO_8859_11,		CS_ISO_8859_11},
	{C_ISO_8859_13,		CS_ISO_8859_13},
	{C_ISO_8859_15,		CS_ISO_8859_15},
	{C_BALTIC,		CS_BALTIC},
	{C_CP1251,		CS_CP1251},
	{C_WINDOWS_1251,	CS_WINDOWS_1251},
	{C_KOI8_R,		CS_KOI8_R},
	{C_KOI8_U,		CS_KOI8_U},
	{C_ISO_2022_JP,		CS_ISO_2022_JP},
	{C_ISO_2022_JP_2,	CS_ISO_2022_JP_2},
	{C_EUC_JP,		CS_EUC_JP},
	{C_EUC_JP,		CS_EUCJP},
	{C_SHIFT_JIS,		CS_SHIFT_JIS},
	{C_ISO_2022_KR,		CS_ISO_2022_KR},
	{C_EUC_KR,		CS_EUC_KR},
	{C_ISO_2022_CN,		CS_ISO_2022_CN},
	{C_EUC_CN,		CS_EUC_CN},
	{C_GB2312,		CS_GB2312},
	{C_EUC_TW,		CS_EUC_TW},
	{C_BIG5,		CS_BIG5},
	{C_TIS_620,		CS_TIS_620},
	{C_WINDOWS_874,		CS_WINDOWS_874},
};

#if !HAVE_LIBJCONV
static const struct {
	gchar *const locale;
	CharSet charset;
} locale_table[] = {
	{"ja_JP.eucJP"	, C_EUC_JP},
	{"ja_JP.ujis"	, C_EUC_JP},
	{"ja_JP.EUC"	, C_EUC_JP},
	{"ja_JP.SJIS"	, C_SHIFT_JIS},
	{"ja_JP.JIS"	, C_ISO_2022_JP},
	{"ja_JP"	, C_EUC_JP},
	{"ko_KR"	, C_EUC_KR},
	{"zh_CN.GB2312"	, C_GB2312},
	{"zh_CN"	, C_GB2312},
	{"zh_TW.eucTW"	, C_EUC_TW},
	{"zh_TW.Big5"	, C_BIG5},
	{"zh_TW"	, C_BIG5},

	{"ru_RU.KOI8-R"	, C_KOI8_R},
	{"ru_RU.CP1251"	, C_CP1251},

	{"en_US"	, C_ISO_8859_1},
	{"ca_ES"	, C_ISO_8859_1},
	{"da_DK"	, C_ISO_8859_1},
	{"de_DE"	, C_ISO_8859_1},
	{"nl_NL"	, C_ISO_8859_1},
	{"et_EE"	, C_ISO_8859_1},
	{"fi_FI"	, C_ISO_8859_1},
	{"fr_FR"	, C_ISO_8859_1},
	{"is_IS"	, C_ISO_8859_1},
	{"it_IT"	, C_ISO_8859_1},
	{"no_NO"	, C_ISO_8859_1},
	{"pt_PT"	, C_ISO_8859_1},
	{"pt_BR"	, C_ISO_8859_1},
	{"es_ES"	, C_ISO_8859_1},
	{"sv_SE"	, C_ISO_8859_1},

	{"hr_HR"	, C_ISO_8859_2},
	{"hu_HU"	, C_ISO_8859_2},
	{"pl_PL"	, C_ISO_8859_2},
	{"ro_RO"	, C_ISO_8859_2},
	{"sk_SK"	, C_ISO_8859_2},
	{"sl_SI"	, C_ISO_8859_2},
	{"ru_RU"	, C_ISO_8859_5},
	{"el_GR"	, C_ISO_8859_7},
	{"iw_IL"	, C_ISO_8859_8},
	{"tr_TR"	, C_ISO_8859_9},

	{"th_TH"	, C_TIS_620},
	/* {"th_TH"	, C_WINDOWS_874}, */
	/* {"th_TH"	, C_ISO_8859_11}, */

	{"lt_LT.iso88594"	, C_ISO_8859_4},
	{"lt_LT.ISO8859-4"	, C_ISO_8859_4},
	{"lt_LT.ISO_8859-4"	, C_ISO_8859_4},
	{"lt_LT"		, C_ISO_8859_13},
	{"lv_LV"		, C_ISO_8859_13},

	{"C"			, C_US_ASCII},
	{"POSIX"		, C_US_ASCII},
	{"ANSI_X3.4-1968"	, C_US_ASCII},
};
#endif /* !HAVE_LIBJCONV */

const gchar *conv_get_charset_str(CharSet charset)
{
	gint i;

	for (i = 0; i < sizeof(charsets) / sizeof(charsets[0]); i++) {
		if (charsets[i].charset == charset)
			return charsets[i].name;
	}

	return NULL;
}

CharSet conv_get_charset_from_str(const gchar *charset)
{
	gint i;

	if (!charset) return C_AUTO;

	for (i = 0; i < sizeof(charsets) / sizeof(charsets[0]); i++) {
		if (!strcasecmp(charsets[i].name, charset))
			return charsets[i].charset;
	}

	return C_AUTO;
}

CharSet conv_get_current_charset(void)
{
	return C_UTF_8;
}

const gchar *conv_get_current_charset_str(void)
{
	static const gchar *codeset = NULL;

	if (!codeset)
		codeset = conv_get_charset_str(conv_get_current_charset());

	return codeset ? codeset : "US-ASCII";
}

CharSet conv_get_outgoing_charset(void)
{
	return C_ISO_2022_JP;
}

const gchar *conv_get_outgoing_charset_str(void)
{
	CharSet out_charset;
	const gchar *str;

	if (prefs_common.outgoing_charset) {
		if (!isalpha(prefs_common.outgoing_charset[0])) {
			s_free(prefs_common.outgoing_charset);
			prefs_common.outgoing_charset = s_strdup(CS_AUTO);
		} else if (strcmp(prefs_common.outgoing_charset, CS_AUTO) != 0)
			return prefs_common.outgoing_charset;
	}

	out_charset = conv_get_outgoing_charset();
	str = conv_get_charset_str(out_charset);

	return str ? str : "US-ASCII";
}

const gchar *conv_get_current_locale(void)
{
	return "ja_JP.UTF-8";
}

void conv_unmime_header_overwrite(gchar *str)
{
	gchar *buf;
	gint buflen;

	buflen = strlen(str) * 3 + 1;
	buf = s_malloc(buflen);
	conv_anytodisp(buf, buflen, str);
	unmime_header(str, buf);
	s_free(buf);
}

void conv_unmime_header(gchar *outbuf, gint outlen, const gchar *str,
			const gchar *charset)
{
	gchar *buf;
	gint buflen;

	buflen = strlen(str) * 3 + 1;
	buf = s_malloc(buflen);
	conv_anytodisp(buf, buflen, str);
	unmime_header(outbuf, buf);
	s_free(buf);
}

#define MAX_LINELEN	76
#define MAX_HARD_LINELEN	996
#define MIMESEP_BEGIN	"=?"
#define MIMESEP_END	"?="

#define B64LEN(len)	((len) / 3 * 4 + ((len) % 3 ? 4 : 0))

#define LBREAK_IF_REQUIRED(cond, is_plain_text)			\
{								\
	if (len - (destp - dest) < MAX_LINELEN + 2) {		\
		*destp = '\0';					\
		return;						\
	}							\
								\
	if ((cond) && *srcp) {					\
		if (destp > dest && left < MAX_LINELEN - 1) {	\
			if (isspace(*(destp - 1)))		\
				destp--;			\
			else if (is_plain_text && isspace(*srcp)) \
				srcp++;				\
			if (*srcp) {				\
				*destp++ = '\n';		\
				*destp++ = ' ';			\
				left = MAX_LINELEN - 1;		\
			}					\
		}						\
	}							\
}

void conv_encode_header(gchar *dest, gint len, const gchar *src,
			gint header_len)
{
	const gchar *cur_encoding;
	const gchar *out_encoding;
	gint mimestr_len;
	gchar *mimesep_enc = "?B?";
	gint left;
	const gchar *srcp = src;
	gchar *destp = dest;

	cur_encoding = conv_get_current_charset_str();
	out_encoding = conv_get_outgoing_charset_str();

	mimestr_len = strlen(MIMESEP_BEGIN) + strlen(out_encoding) +
		strlen(mimesep_enc) + strlen(MIMESEP_END);

	left = MAX_LINELEN - header_len;

	while (*srcp) {
		LBREAK_IF_REQUIRED(left <= 0, TRUE);

		while (isspace(*srcp)) {
			*destp++ = *srcp++;
			left--;
			LBREAK_IF_REQUIRED(left <= 0, TRUE);
		}

		/* output as it is if the next word is ASCII string */
		if (!is_next_nonascii(srcp)) {
			gint word_len;

			word_len = get_next_word_len(srcp);
			LBREAK_IF_REQUIRED(left < word_len, TRUE);
			while (word_len > 0) {
				LBREAK_IF_REQUIRED
					(left + (MAX_HARD_LINELEN - MAX_LINELEN) <= 0,
					 TRUE);
				*destp++ = *srcp++;
				left--;
				word_len--;
			}

			continue;
		}

		while (1) {
			gint mb_len = 0;
			gint cur_len = 0;
			gchar *part_str;
			gchar *out_str;
			gchar *enc_str;
			const gchar *p = srcp;
			gint out_str_len;
			gint out_enc_str_len;
			gint mime_block_len;
			gboolean cont = FALSE;

			while (*p != '\0') {
				if (isspace(*p) && !is_next_nonascii(p + 1))
					break;

				mb_len = conv_utf8_mblen(p, UTF8_MB_MAX);
				if (mb_len < 0) {
					s_warning("conv_encode_header(): invalid UTF-8 character encountered\n");
					mb_len = 1;
				}

				part_str = s_strndup(srcp, cur_len + mb_len);
				out_str = conv_codeset_strdup
					(part_str, cur_encoding, out_encoding);
				if (!out_str) {
					s_warning("conv_encode_header(): code conversion failed\n");
					conv_unreadable_8bit(part_str);
					out_str = s_strdup(part_str);
				}
				s_free(part_str);
				out_str_len = strlen(out_str);

				out_enc_str_len = B64LEN(out_str_len);

				s_free(out_str);

				if (mimestr_len + out_enc_str_len <= left) {
					cur_len += mb_len;
					p += mb_len;
				} else if (cur_len == 0) {
					LBREAK_IF_REQUIRED(1, FALSE);
					continue;
				} else {
					cont = TRUE;
					break;
				}
			}

			if (cur_len > 0) {
				part_str = s_strndup(srcp, cur_len);
				out_str = conv_codeset_strdup
					(part_str, cur_encoding, out_encoding);
				if (!out_str) {
					s_warning("conv_encode_header(): code conversion failed\n");
					conv_unreadable_8bit(part_str);
					out_str = s_strdup(part_str);
				}
				s_free(part_str);
				out_str_len = strlen(out_str);

				out_enc_str_len = B64LEN(out_str_len);

				enc_str = s_malloc(out_enc_str_len + 1);
				base64_encode(enc_str, out_str, out_str_len);

				s_free(out_str);

				/* output MIME-encoded string block */
				mime_block_len = mimestr_len + strlen(enc_str);
				snprintf(destp, mime_block_len + 1,
					   MIMESEP_BEGIN "%s%s%s" MIMESEP_END,
					   out_encoding, mimesep_enc, enc_str);
				s_free(enc_str);
				destp += mime_block_len;
				srcp += cur_len;

				left -= mime_block_len;
			}

			LBREAK_IF_REQUIRED(cont, FALSE);

			if (cur_len == 0)
				break;
		}
	}

	*destp = '\0';
}

#undef LBREAK_IF_REQUIRED
