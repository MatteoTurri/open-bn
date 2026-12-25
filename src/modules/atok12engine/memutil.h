/*
 * Memory and strings: multibyte strings are in Shift JIS, wide ones in UCS-2.
 */

#ifndef ATOK12ENGINE_MEMUTIL_H
#define ATOK12ENGINE_MEMUTIL_H

unsigned char *dStrCat(unsigned char *dst, const unsigned char *src);
unsigned char *dStrCopy(unsigned char *dst, const unsigned char *src);
unsigned short *dWStrCopy(unsigned short *dst, const unsigned short *src);
int dStrLength(const unsigned char *s);
int dWStrLength(const unsigned short *s);

/* 0 if the strings are equal, 1 or -1 otherwise. */
int dStrCompare(const unsigned char *a, const unsigned char *b);
int dStrCompareN(const unsigned char *a, const unsigned char *b, int n);
int dWStrCompare(const unsigned short *a, const unsigned short *b);
int dWStrCompareN(const unsigned short *a, const unsigned short *b, int n);

/* 0 if b starts with a and is longer, 1 if they are equal, -1 otherwise. */
int dStrCompareInc(const unsigned char *a, const unsigned char *b);

/* Copies n bytes, whatever they are. */
unsigned char *dStrCopyN(unsigned char *dst, const unsigned char *src, int n);

/* The length of the result; the size of dst is in characters of its type. */
int dMultiByteStrToWideCharStr(unsigned short *dst, int size, const unsigned char *src);
int dWideCharStrToMultiByteStr(unsigned char *dst, int size, const unsigned short *src);

void dZeroMemory(void *p, unsigned long n);
void dFillMemory(void *p, unsigned long n, unsigned char c);
void dCopyMemory(void *dst, const void *src, unsigned long n);
void dMoveMemory(void *dst, const void *src, unsigned long n);

/* Between UCS-2 characters and their bytes, the high one first; n is in bytes. */
void dCopyWtoBMemory(unsigned char *dst, const unsigned short *src, unsigned long n);
void dCopyBtoWMemory(unsigned short *dst, const unsigned char *src, unsigned long n);

/* The 64 bits of a * b. */
void dMultipl32(unsigned long a, unsigned long b, unsigned long *high, unsigned long *low);

#endif
