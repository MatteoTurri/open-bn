/*
 * The code converter of the ATOK engine: strings between UCS-2 and EUC-JP or Shift JIS.
 *
 * The four string functions have the same arguments:
 *   src, src_len   the text; with a length of 0 or less it ends with a null character, which is converted too
 *   dst, dst_size  where the result goes; a size of 0 or less is no limit
 *   def            the code for a character that has no conversion (euc2ucs() gives UCS_GETA for some of them)
 * Lengths and sizes are in bytes, or in characters for UCS-2. They stop after a null character or when dst is full, and
 * return the length of the result without the null character. If dst is NULL they only count, all of src_len and the
 * null character too. A character that src_len cuts is converted with the bytes that follow it.
 *
 * An EUC-JP character is one number, with its last byte in the low bits: 0x41, 0xA4A2, 0x8FB0A1.
 */

#ifndef ATOKCODECONV_CODECONV_H
#define ATOKCODECONV_CODECONV_H

#include <stddef.h>

/* The last code of ASCII, which is the same in every encoding. */
#define ASCII_LAST 0x7F

/* The geta mark, which stands for a missing character. */
#define UCS_GETA 0x3013
#define EUC_GETA 0xA2AE

/* The bytes before a half-width kana and before a character of JIS X 0212 in EUC-JP. */
#define EUC_SS2 0x8E
#define EUC_SS3 0x8F

/* The bytes of the half-width kana, the same in EUC-JP and in Shift JIS. */
#define KANA_FIRST 0xA1
#define KANA_LAST 0xDF
#define KANA_COUNT (KANA_LAST - KANA_FIRST + 1)

int euc2ucs(unsigned char *src, int src_len, unsigned short *dst, int dst_size, unsigned short def);
int ucs2euc(unsigned short *src, int src_len, unsigned char *dst, int dst_size, unsigned int def);
int sjis2ucs(unsigned char *src, int src_len, unsigned short *dst, int dst_size, unsigned short def);
int ucs2sjis(unsigned short *src, int src_len, unsigned char *dst, int dst_size, unsigned short def);

#endif
