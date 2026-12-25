/*
 * EUC-JP to UCS-2.
 */

#include "codeconv.h"

/* The bytes of a character of JIS X 0208 or 0212. */
#define EUC_FIRST 0xA1
#define EUC_LAST 0xFE
#define EUC_COUNT (EUC_LAST - EUC_FIRST + 1)

/*
 * JIS X 0208 with the characters that NEC and IBM added to it. Where there is no character it has 0 or UCS_GETA, and
 * code_euc2ucs() gives def only for 0.
 */
static unsigned short jisx0208_to_ucs[EUC_COUNT][EUC_COUNT] = {
#include "../../../assets/modules/atokcodeconv/jisx0208_to_ucs.inc"
};

static unsigned short kana_to_ucs[KANA_COUNT] = {
#include "../../../assets/modules/atokcodeconv/euc_kana_to_ucs.inc"
};

/* UCS_GETA where there is no character. */
static unsigned short jisx0212_to_ucs[EUC_COUNT][EUC_COUNT] = {
#include "../../../assets/modules/atokcodeconv/jisx0212_to_ucs.inc"
};

/*
 * Converts the character that starts in the high byte of code, or gives def. Stores its length in *len, or 1 with def,
 * if len is not NULL.
 */
unsigned short code_euc2ucs(unsigned int code, unsigned short def, int *len)
{
	unsigned short ucs = 0;
	unsigned char c1 = code >> 24;
	unsigned char c2 = code >> 16;
	unsigned char c3 = code >> 8;
	unsigned char c4 = code; /* unused, but part of the layout */

	if (c1 <= ASCII_LAST) {
		ucs = c1;
		if (len != NULL)
			*len = 1;
		return ucs;
	} else if (c1 == EUC_SS2 && c2 >= KANA_FIRST && c2 <= KANA_LAST) {
		ucs = kana_to_ucs[c1 * 0x100 + c2 - (EUC_SS2 * 0x100 + KANA_FIRST)];
		if (len != NULL)
			*len = 2;
	} else if (c1 >= EUC_FIRST && c1 <= EUC_LAST && c2 >= EUC_FIRST && c2 <= EUC_LAST) {
		ucs = jisx0208_to_ucs[c1 - EUC_FIRST][c2 - EUC_FIRST];
		if (len != NULL)
			*len = 2;
	} else if (c2 >= EUC_FIRST && c2 <= EUC_LAST && c3 >= EUC_FIRST && c3 <= EUC_LAST && c1 == EUC_SS3) {
		ucs = jisx0212_to_ucs[c2 - EUC_FIRST][c3 - EUC_FIRST];
		if (len != NULL)
			*len = 3;
	}
	if (ucs == 0) {
		ucs = def;
		if (len != NULL)
			*len = 1;
	}
	return ucs;
}

int euc2ucs(unsigned char *src, int src_len, unsigned short *dst, int dst_size, unsigned short def)
{
	int i = 0;
	int n = 0;
	int len;
	unsigned int code;
	unsigned short ucs;

	if (src == NULL)
		return 0;
	if (src_len <= 0) {
		src_len = 0;
		while (src[src_len] != 0)
			src_len++;
		src_len++;
	}
	if (dst == NULL) {
		while (i < src_len) {
			code = src[i] * 0x1000000 + src[i + 1] * 0x10000 + src[i + 2] * 0x100 + src[i + 3];
			code_euc2ucs(code, def, &len);
			if (len > 0) /* redundant as written */
				i += len;
			n++;
		}
	} else {
		while (i < src_len) {
			code = src[i] * 0x1000000 + src[i + 1] * 0x10000 + src[i + 2] * 0x100 + src[i + 3];
			ucs = code_euc2ucs(code, def, &len);
			if (n + 1 > dst_size && dst_size > 0)
				break;
			dst[n] = ucs;
			i += len;
			if (dst[n] == 0)
				break;
			n++;
		}
	}
	return n;
}
