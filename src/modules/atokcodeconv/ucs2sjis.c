/*
 * UCS-2 to Shift JIS.
 */

#include "codeconv.h"

/*
 * One table for each range of UCS-2 that is converted; 0 where there is no conversion. 0x2016, 0x2212 and 0x301C have
 * none, although sjis2ucs() gives them.
 */

/* Latin 1 */
static unsigned short ucs_00a1_to_sjis[0x00FF - 0x00A1 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_00a1_to_sjis.inc"
};

/* Greek and Cyrillic */
static unsigned short ucs_0391_to_sjis[0x0451 - 0x0391 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_0391_to_sjis.inc"
};

/* Punctuation */
static unsigned short ucs_2010_to_sjis[0x203B - 0x2010 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_2010_to_sjis.inc"
};

/* Roman numerals and arrows */
static unsigned short ucs_2160_to_sjis[0x2193 - 0x2160 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_2160_to_sjis.inc"
};

/* Mathematical operators */
static unsigned short ucs_2200_to_sjis[0x2287 - 0x2200 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_2200_to_sjis.inc"
};

/* Circled numbers */
static unsigned short ucs_2460_to_sjis[0x2473 - 0x2460 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_2460_to_sjis.inc"
};

/* Box drawing */
static unsigned short ucs_2500_to_sjis[0x254B - 0x2500 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_2500_to_sjis.inc"
};

/* Geometric shapes and symbols */
static unsigned short ucs_25a0_to_sjis[0x266F - 0x25A0 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_25a0_to_sjis.inc"
};

/* Japanese punctuation and kana */
static unsigned short ucs_3000_to_sjis[0x30FE - 0x3000 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_3000_to_sjis.inc"
};

/* Enclosed characters and units */
static unsigned short ucs_3231_to_sjis[0x33CD - 0x3231 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_3231_to_sjis.inc"
};

/* Kanji */
static unsigned short ucs_4e00_to_sjis[0x9FA0 - 0x4E00 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_4e00_to_sjis.inc"
};

/* User-defined characters */
static unsigned short ucs_e000_to_sjis[0xE757 - 0xE000 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_e000_to_sjis.inc"
};

/* Compatibility kanji */
static unsigned short ucs_fa0e_to_sjis[0xFA2D - 0xFA0E + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_fa0e_to_sjis.inc"
};

/* Full-width and half-width forms */
static unsigned short ucs_ff01_to_sjis[0xFF9F - 0xFF01 + 1] = {
#include "../../../assets/modules/atokcodeconv/ucs_ff01_to_sjis.inc"
};

#define PAIR_COUNT 21

/* Characters outside the ranges above; the three of Latin 1 are in their table too. */
static struct {
	unsigned short ucs;
	unsigned short sjis;
} ucs_sjis_pairs[PAIR_COUNT] = {
	{ 0x2103, 0x818E },
	{ 0x2116, 0x8782 },
	{ 0x2121, 0x8784 },
	{ 0x212B, 0x81F0 },
	{ 0x21D2, 0x81CB },
	{ 0x21D4, 0x81CC },
	{ 0x22A5, 0x81DB },
	{ 0x22BF, 0x8799 },
	{ 0x2312, 0x81DC },
	{ 0xF8F0, 0x00A0 },
	{ 0xF8F1, 0x00FD },
	{ 0xF8F2, 0x00FE },
	{ 0xF8F3, 0x00FF },
	{ 0xF929, 0xFAE0 },
	{ 0xF9DC, 0xFBE9 },
	{ 0x00A2, 0x8191 },
	{ 0x00A3, 0x8192 },
	{ 0x00AC, 0x81CA },
	{ 0xFFE3, 0x8150 },
	{ 0xFFE4, 0xFA55 },
	{ 0xFFE5, 0x818F },
};

/* Converts a character, or gives def. */
unsigned short code_ucs2sjis(unsigned short ucs, unsigned short def)
{
	unsigned short sjis = def;
	int i;

	if (ucs <= ASCII_LAST)
		sjis = ucs;
	else if (ucs >= 0x00A1 && ucs <= 0x00FF)
		sjis = ucs_00a1_to_sjis[ucs - 0x00A1];
	else if (ucs >= 0x0391 && ucs <= 0x0451)
		sjis = ucs_0391_to_sjis[ucs - 0x0391];
	else if (ucs >= 0x2010 && ucs <= 0x203B)
		sjis = ucs_2010_to_sjis[ucs - 0x2010];
	else if (ucs >= 0x2160 && ucs <= 0x2193)
		sjis = ucs_2160_to_sjis[ucs - 0x2160];
	else if (ucs >= 0x2200 && ucs <= 0x2287)
		sjis = ucs_2200_to_sjis[ucs - 0x2200];
	else if (ucs >= 0x2460 && ucs <= 0x2473)
		sjis = ucs_2460_to_sjis[ucs - 0x2460];
	else if (ucs >= 0x2500 && ucs <= 0x254B)
		sjis = ucs_2500_to_sjis[ucs - 0x2500];
	else if (ucs >= 0x25A0 && ucs <= 0x266F)
		sjis = ucs_25a0_to_sjis[ucs - 0x25A0];
	else if (ucs >= 0x3000 && ucs <= 0x30FE)
		sjis = ucs_3000_to_sjis[ucs - 0x3000];
	else if (ucs >= 0x3231 && ucs <= 0x33CD)
		sjis = ucs_3231_to_sjis[ucs - 0x3231];
	else if (ucs >= 0x4E00 && ucs <= 0x9FA0)
		sjis = ucs_4e00_to_sjis[ucs - 0x4E00];
	else if (ucs >= 0xE000 && ucs <= 0xE757)
		sjis = ucs_e000_to_sjis[ucs - 0xE000];
	else if (ucs >= 0xFA0E && ucs <= 0xFA2D)
		sjis = ucs_fa0e_to_sjis[ucs - 0xFA0E];
	else if (ucs >= 0xFF01 && ucs <= 0xFF9F)
		sjis = ucs_ff01_to_sjis[ucs - 0xFF01];
	if (sjis == 0 || sjis == def) {
		for (i = 0; i < PAIR_COUNT; i++) {
			if (ucs == ucs_sjis_pairs[i].ucs)
				sjis = ucs_sjis_pairs[i].sjis;
		}
	}
	if (ucs != 0 && sjis == 0)
		sjis = def;
	return sjis;
}

int ucs2sjis(unsigned short *src, int src_len, unsigned char *dst, int dst_size, unsigned short def)
{
	int i = 0;
	int n = 0;
	unsigned char c1;
	unsigned char c2;
	unsigned short ucs;
	unsigned short sjis;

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
			sjis = code_ucs2sjis(ucs, def);
			if ((sjis & 0xFF00) != 0)
				n += 2;
			else
				n++;
			i++;
		}
	} else {
		while (i < src_len) {
			ucs = src[i];
			sjis = code_ucs2sjis(ucs, def);
			c1 = sjis / 0x100;
			c2 = sjis;
			if (c1 != 0) {
				if (n + 2 > dst_size && dst_size > 0)
					break;
				dst[n] = c1;
				dst[n + 1] = c2;
				n += 2;
			} else {
				if (n + 1 > dst_size && dst_size > 0)
					break;
				dst[n] = c2;
				if (c2 == 0)
					break;
				n++;
			}
			i++;
		}
	}
	return n;
}
