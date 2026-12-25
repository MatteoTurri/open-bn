/*
 * Length, copy, fill and comparison of strings of bytes and of 16-bit characters.
 */

#include "mstrlen.h"

static short copyUntil(unsigned char end, const unsigned char *src, unsigned char *dst);
static void fill(unsigned char c, short n, unsigned char *dst);
static void move(short n, unsigned char *dst, const unsigned char *src);
static short copyUntil_w(unsigned short *dst, const unsigned short *src, unsigned short end);
static void fill_w(unsigned short *dst, unsigned short n, unsigned short c);

short mstrlen(const unsigned char *s)
{
	short n = 0;

	while (*s++)
		n++;
	return n;
}

short mstrcpy(unsigned char *dst, const unsigned char *src)
{
	return copyUntil(0, src, dst);
}

short dstrcpy(unsigned char *dst, const unsigned char *src, unsigned char end)
{
	return copyUntil(end, src, dst);
}

/* Copies up to and including `end`; returns the number of bytes before it. */
static short copyUntil(unsigned char end, const unsigned char *src, unsigned char *dst)
{
	short n = 0;

	while ((*dst = *src) != end) {
		dst++;
		src++;
		n++;
	}
	return n;
}

void mstring(unsigned char *dst, short n, unsigned char c)
{
	fill(c, n, dst);
}

void m0string(void *dst, short n)
{
	fill(0, n, (unsigned char *)dst);
}

static void fill(unsigned char c, short n, unsigned char *dst)
{
	if (n >= 0) {
		while (n > 0) {
			*dst++ = c;
			n--;
		}
	}
}

void copynum(short n, const void *src, void *dst)
{
	move(n, (unsigned char *)dst, (const unsigned char *)src);
}

void copynum4(const unsigned char *src, unsigned char *dst)
{
	move(4, dst, src);
}

/* The two areas may overlap. */
static void move(short n, unsigned char *dst, const unsigned char *src)
{
	if (n >= 0) {
		if (src > dst) {
			while (n > 0) {
				*dst++ = *src++;
				n--;
			}
		} else {
			src += n - 1;
			dst += n - 1;
			while (n > 0) {
				*dst-- = *src--;
				n--;
			}
		}
	}
}

int yystrcmp(const unsigned char *a, const unsigned char *b)
{
	while (*a) {
		if (*a != *b)
			break;
		a++;
		b++;
	}
	if (*a > *b)
		return 1;
	if (*a < *b)
		return -1;
	return 0;
}

/* Returns 1 if equal, 0 if `b` goes on after the end of `a` or where `a` has YSTR_WILDCARD, else -1. */
int ystrcmp(const unsigned char *a, const unsigned char *b)
{
	while (*a) {
		if (*a != *b)
			return *a == YSTR_WILDCARD ? 0 : -1;
		a++;
		b++;
	}
	return *b == 0;
}

void mstrcat(unsigned char *dst, const unsigned char *src)
{
	for (; *dst; dst++)
		;
	for (; *src; dst++, src++)
		*dst = *src;
	*dst = 0;
}

short mstrlen_w(const unsigned short *s)
{
	short n = 0;

	while (*s++)
		n++;
	return n;
}

short mstrcpy_w(unsigned short *dst, const unsigned short *src)
{
	return copyUntil_w(dst, src, 0);
}

short dstrcpy_w(unsigned short *dst, const unsigned short *src, unsigned short end)
{
	return copyUntil_w(dst, src, end);
}

static short copyUntil_w(unsigned short *dst, const unsigned short *src, unsigned short end)
{
	short n = 0;

	while ((*dst = *src) != end) {
		dst++;
		src++;
		n++;
	}
	return n;
}

void mstring_w(unsigned short *dst, unsigned short n, unsigned short c)
{
	fill_w(dst, n, c);
}

void m0string_w(unsigned short *dst, unsigned short n)
{
	fill_w(dst, n, 0);
}

static void fill_w(unsigned short *dst, unsigned short n, unsigned short c)
{
	if ((short)n >= 0) {
		while (n > 0) {
			*dst++ = c;
			n--;
		}
	}
}

void copynum_w(short n, const unsigned short *src, unsigned short *dst)
{
	copynum(n * 2, src, dst);
}

int yystrcmp_w(const unsigned short *a, const unsigned short *b)
{
	while (*a) {
		if (*a != *b)
			break;
		a++;
		b++;
	}
	if (*a > *b)
		return 1;
	if (*a < *b)
		return -1;
	return 0;
}

/* As ystrcmp(). */
int ystrcmp_w(const unsigned short *a, const unsigned short *b)
{
	while (*a) {
		if (*a != *b)
			return *a == YSTR_WILDCARD ? 0 : -1;
		a++;
		b++;
	}
	return *b == 0;
}

void mstrcat_w(unsigned short *dst, const unsigned short *src)
{
	for (; *dst; dst++)
		;
	for (; *src; dst++, src++)
		*dst = *src;
	*dst = 0;
}

/* Returns 0 if equal, 1 if `b` only goes on after the end of `a`, else -1. */
int Compare2StringW(const unsigned short *a, const unsigned short *b)
{
	while (*a) {
		if (*a != *b)
			break;
		a++;
		b++;
	}
	if (*a)
		return -1;
	else
		return *b != 0;
}

/* Here and in the next one the bytes are in little-endian order, whatever the machine. */
void CopyWchar2Uchar(int n, const unsigned short *src, unsigned char *dst)
{
	int i;

	for (i = 0; i < n; i++) {
		dst[i * 2] = src[i];
		dst[i * 2 + 1] = src[i] >> 8;
	}
}

void CopyUchar2Wchar(int n, const unsigned char *src, unsigned short *dst)
{
	int i;

	for (i = 0; i < n; i++)
		dst[i] = src[i * 2] | (src[i * 2 + 1] << 8);
}
