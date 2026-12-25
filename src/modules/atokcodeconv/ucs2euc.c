/*
 * UCS-2 to EUC-JP.
 */

#include "codeconv.h"

/*
 * One table for each range of UCS-2 that is converted; EUC_GETA or 0 where there is no conversion. The codes of 60
 * characters, those that start with 0x93 to 0x97, are not EUC-JP: euc2ucs() does not convert them back.
 */
static unsigned int ucs_0080_to_euc[0x045F - 0x0080 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_0080_to_euc.inc"
};

static unsigned int ucs_2000_to_euc[0x267F - 0x2000 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_2000_to_euc.inc"
};

static unsigned int ucs_3000_to_euc[0x33FF - 0x3000 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_3000_to_euc.inc"
};

static unsigned int ucs_4e00_to_euc[0x9FFF - 0x4E00 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_4e00_to_euc.inc"
};

static unsigned int ucs_ff00_to_euc[0xFFFF - 0xFF00 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_ff00_to_euc.inc"
};

/* The length in bytes of an EUC-JP character. */
int getMultiBytesLen(unsigned int code)
{
	if (code & 0xFF000000)
		return 4;
	if (code & 0xFF0000)
		return 3;
	if (code & 0xFF00)
		return 2;
	return 1;
}

/* Writes an EUC-JP character, the high byte first. */
void setMultiBytes(unsigned char *dst, unsigned int code)
{
	unsigned char c1 = code >> 24;
	unsigned char c2 = code >> 16;
	unsigned char c3 = code >> 8;
	unsigned char c4 = code;

	if (c1 != 0) {
		dst[0] = c1;
		dst[1] = c2;
		dst[2] = c3;
		dst[3] = c4;
	} else if (c2 != 0) {
		dst[0] = c2;
		dst[1] = c3;
		dst[2] = c4;
	} else if (c3 != 0) {
		dst[0] = c3;
		dst[1] = c4;
	} else {
		dst[0] = c4;
	}
}

/* Converts a character, or gives def. */
unsigned int code_ucs2euc(unsigned short ucs, unsigned int def)
{
	unsigned int code = def;

	if (ucs <= ASCII_LAST)
		code = ucs;
	else if (ucs <= 0x045F)
		code = ucs_0080_to_euc[ucs - 0x0080];
	else if (ucs >= 0x2000 && ucs <= 0x267F)
		code = ucs_2000_to_euc[ucs - 0x2000];
	else if (ucs >= 0x3000 && ucs <= 0x33FF)
		code = ucs_3000_to_euc[ucs - 0x3000];
	else if (ucs >= 0x4E00 && ucs <= 0x9FFF)
		code = ucs_4e00_to_euc[ucs - 0x4E00];
	else if (ucs >= 0xFF00)
		code = ucs_ff00_to_euc[ucs - 0xFF00];
	if (code == EUC_GETA && ucs != UCS_GETA)
		code = def;
	if (code == 0 && ucs != 0)
		code = def;
	return code;
}

int ucs2euc(unsigned short *src, int src_len, unsigned char *dst, int dst_size, unsigned int def)
{
	unsigned int code;
	unsigned short ucs;
	int i = 0;
	int n = 0;
	int len;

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
			ucs = src[i];
			code = code_ucs2euc(ucs, def);
			n += getMultiBytesLen(code);
			i++;
		}
	} else {
		while (i < src_len) {
			ucs = src[i];
			code = code_ucs2euc(ucs, def);
			len = getMultiBytesLen(code);
			if (n + len > dst_size && dst_size > 0)
				break;
			setMultiBytes(dst + n, code);
			i++;
			if (code == 0)
				break;
			n += len;
		}
	}
	return n;
}
