/*
 * Strings and memory: of bytes (JIS X 0201) and, with the suffix _w, of 16-bit characters (UCS-2).
 */

#ifndef ATOK12ENGINE_MSTRLEN_H
#define ATOK12ENGINE_MSTRLEN_H

/* In a pattern of ystrcmp(): any string can stand from here on. */
#define YSTR_WILDCARD 0xFD

/* The copies return the length without the terminator. */
short mstrlen(const unsigned char *s);
short mstrcpy(unsigned char *dst, const unsigned char *src);
short dstrcpy(unsigned char *dst, const unsigned char *src, unsigned char end);
void mstring(unsigned char *dst, short n, unsigned char c);
void m0string(void *dst, short n);
void copynum(short n, const void *src, void *dst);
void copynum4(const unsigned char *src, unsigned char *dst);
int yystrcmp(const unsigned char *a, const unsigned char *b);
int ystrcmp(const unsigned char *a, const unsigned char *b);
void mstrcat(unsigned char *dst, const unsigned char *src);

short mstrlen_w(const unsigned short *s);
short mstrcpy_w(unsigned short *dst, const unsigned short *src);
short dstrcpy_w(unsigned short *dst, const unsigned short *src, unsigned short end);
void mstring_w(unsigned short *dst, unsigned short n, unsigned short c);
void m0string_w(unsigned short *dst, unsigned short n);
void copynum_w(short n, const unsigned short *src, unsigned short *dst);
int yystrcmp_w(const unsigned short *a, const unsigned short *b);
int ystrcmp_w(const unsigned short *a, const unsigned short *b);
void mstrcat_w(unsigned short *dst, const unsigned short *src);

int Compare2StringW(const unsigned short *a, const unsigned short *b);
void CopyWchar2Uchar(int n, const unsigned short *src, unsigned char *dst);
void CopyUchar2Wchar(int n, const unsigned char *src, unsigned short *dst);

#endif
