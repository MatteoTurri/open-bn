/*
 * The parts of speech of a word: the tables that take them from one form to another, and the words that have more than
 * one of them (a proper noun, a suffix, a noun that is also an adverb), whose parts are counted and deleted one by one.
 */

#include "constatok.h"
#include "constdic.h"
#include "dichinsi.h"
#include "memutil.h"

/* The parts of speech, by kind and sub. The first row that is equal is taken. */
struct HINSITBL {
	unsigned char kind;
	unsigned char sub;
	unsigned char no;
	/*
	 * The bytes from HINANL_POS_MEISHI on, and how many of them to compare: only one for the suffixes and the
	 * counters, because there the others say what they make.
	 */
	unsigned char anl[3];
	unsigned char anlKosu;
};

static const HINSITBL HINSI_TBL[] = {
	{ HINKIND_MEISHI, 0, HINSI_MEISHI, { HINANL_MEISHI, 0, 0 }, 3 },
	{ HINKIND_KOYU, KOYU_SEI, HINSI_KOYU_SEI, { HINANL_MEISHI, 0, 0 }, 3 },
	{ HINKIND_KOYU, KOYU_MEI, HINSI_KOYU_MEI, { HINANL_MEISHI, 0, 0 }, 3 },
	{ HINKIND_KOYU, KOYU_HOKA, HINSI_KOYU_HOKA, { HINANL_MEISHI, 0, 0 }, 3 },
	{ HINKIND_KOYU, KOYU_CHIMEI, HINSI_KOYU_CHIMEI, { HINANL_MEISHI, 0, 0 }, 3 },
	{ HINKIND_KOYU, KOYU_SOSHIKI, HINSI_KOYU_SOSHIKI, { HINANL_MEISHI, 0, 0 }, 3 },
	{ HINKIND_KOYU, KOYU_SHOHIN, HINSI_KOYU_SHOHIN, { HINANL_MEISHI, 0, 0 }, 3 },
	{ HINKIND_KOYU, KOYU_IPPAN, HINSI_KOYU_IPPAN, { HINANL_MEISHI, 0, 0 }, 3 },
	{ HINKIND_MEISHI_SAHEN, 0, HINSI_MEISHI_SAHEN, { HINANL_MEISHI_SAHEN, 0, HINANL_SAHEN }, 3 },
	{ HINKIND_MEISHI_ZAHEN, 0, HINSI_MEISHI_ZAHEN, { HINANL_MEISHI, 0, HINANL_ZAHEN }, 3 },
	{ HINKIND_MEISHI_KEIDO, 0, HINSI_MEISHI_KEIDO, { HINANL_MEISHI, HINANL_KEIDO, 0 }, 3 },
	{ HINKIND_MEISHI_SAHEN_KEIDO, 0, HINSI_MEISHI_SAHEN_KEIDO, { HINANL_MEISHI_SAHEN, HINANL_KEIDO, HINANL_SAHEN },
	    3 },
	{ HINKIND_SUSHI, 0, HINSI_SUSHI, { HINANL_SUSHI, 0, 0 }, 3 },
	{ HINKIND_FUKUSHI, 0, HINSI_FUKUSHI, { 0, HINANL_FUKUSHI, 0 }, 3 },
	{ HINKIND_RENTAISHI, 0, HINSI_RENTAISHI, { 0, HINANL_RENTAISHI, 0 }, 3 },
	{ HINKIND_SETSUZOKUSHI, 0, HINSI_SETSUZOKUSHI, { 0, HINANL_SETSUZOKUSHI, 0 }, 3 },
	{ HINKIND_KANDOSHI, 0, HINSI_KANDOSHI, { 0, HINANL_KANDOSHI, 0 }, 3 },
	{ HINKIND_DOKURITSUGO, 0, HINSI_DOKURITSUGO, { 0, HINANL_KANDOSHI, 0 }, 3 },
	{ HINKIND_SETTOGO, 0, HINSI_SETTOGO, { HINANL_SETTOGO, 0, 0 }, 3 },
	{ HINKIND_KANSUSHI, 0, HINSI_KANSUSHI, { HINANL_KANSUSHI, 0, 0 }, 3 },
	{ HINKIND_GODAN, GODAN_KA, HINSI_KA5, { 0, 0, HINANL_GODAN }, 3 },
	{ HINKIND_GODAN, GODAN_GA, HINSI_GA5, { 0, 0, HINANL_GODAN }, 3 },
	{ HINKIND_GODAN, GODAN_SA, HINSI_SA5, { 0, 0, HINANL_GODAN }, 3 },
	{ HINKIND_GODAN, GODAN_TA, HINSI_TA5, { 0, 0, HINANL_GODAN }, 3 },
	{ HINKIND_GODAN, GODAN_NA, HINSI_NA5, { 0, 0, HINANL_GODAN }, 3 },
	{ HINKIND_GODAN, GODAN_BA, HINSI_BA5, { 0, 0, HINANL_GODAN }, 3 },
	{ HINKIND_GODAN, GODAN_MA, HINSI_MA5, { 0, 0, HINANL_GODAN }, 3 },
	{ HINKIND_GODAN, GODAN_RA, HINSI_RA5, { 0, 0, HINANL_GODAN }, 3 },
	{ HINKIND_GODAN, GODAN_WA, HINSI_WA5, { 0, 0, HINANL_GODAN }, 3 },
	{ HINKIND_GODAN, GODAN_HA, HINSI_HA4, { 0, 0, HINANL_GODAN }, 3 },
	{ HINKIND_ICHIDAN, 0, HINSI_ICHIDAN, { 0, 0, HINANL_ICHIDAN }, 3 },
	{ HINKIND_KAHEN, 0, HINSI_KAHEN, { 0, 0, HINANL_KAHEN }, 3 },
	{ HINKIND_SAHEN, 0, HINSI_SAHEN, { 0, 0, HINANL_SAHEN }, 3 },
	{ HINKIND_ZAHEN, 0, HINSI_ZAHEN, { 0, 0, HINANL_ZAHEN }, 3 },
	{ HINKIND_KEIYOSHI, 0, HINSI_KEIYOSHI, { 0, 0, HINANL_KEIYOSHI }, 3 },
	{ HINKIND_KEIYOSHI_U, 0, HINSI_KEIYOSHI_U, { 0, 0, HINANL_KEIYOSHI_U }, 3 },
	{ HINKIND_KEIYODOSHI, 0, HINSI_KEIYODOSHI, { 0, HINANL_KEIDO, 0 }, 3 },
	{ HINKIND_KEIDO_TARI, 0, HINSI_KEIDO_TARI, { 0, HINANL_KEIDO_TARI, 0 }, 3 },
	{ HINKIND_TANKANJI, 0, HINSI_TANKANJI, { 0, HINANL_TANKANJI, 0 }, 3 },
	{ HINKIND_MEISHI2, 0, HINSI_MEISHI, { HINANL_MEISHI, 0, 0 }, 3 },
	{ HINKIND_MEISHI3, 0, HINSI_MEISHI, { HINANL_MEISHI, 0, 0 }, 3 },
	{ HINKIND_GODAN, GODAN_WA2, HINSI_WA5, { 0, 0, HINANL_GODAN }, 3 },
	{ HINKIND_GODAN, GODAN_KA2, HINSI_KA5, { 0, 0, HINANL_GODAN }, 3 },
	{ HINKIND_GODAN, GODAN_RA2, HINSI_RA5, { 0, 0, HINANL_GODAN }, 3 },
	{ HINKIND_SAHEN2, 0, HINSI_SAHEN, { 0, 0, HINANL_SAHEN2 }, 3 },
	{ HINKIND_MEISHI_FUKUSHI, 0, HINSI_MEISHI, { HINANL_MEISHI, HINANL_FUKUSHI, 0 }, 3 },
	{ HINKIND_SETSUBI, SETSUBI_SETSUBIGO, HINSI_SETSUBIGO, { HINANL_SETSUBIGO, 0, 0 }, 1 },
	{ HINKIND_SETSUBI, SETSUBI_SETSUBIGO, HINSI_SETSUBIGO, { HINANL_MEISHI_SAHEN | HINANL_SETSUBIGO, 0, 0 }, 1 },
	{ HINKIND_SETSUBI, SETSUBI_SETSUBIGO, HINSI_SETSUBIGO, { HINANL_MEISHI | HINANL_SETSUBIGO, 0, 0 }, 1 },
	{ HINKIND_SETSUBI, SETSUBI_SETSUBIGO, HINSI_SETSUBIGO,
	    { HINANL_MEISHI | HINANL_MEISHI_SAHEN | HINANL_SETSUBIGO, 0, 0 }, 1 },
	{ HINKIND_SETSUBI, SETSUBI_JOSUSHI, HINSI_JOSUSHI, { HINANL_JOSUSHI, 0, 0 }, 1 },
	{ HINKIND_SETSUBI, SETSUBI_JOSUSHI, HINSI_JOSUSHI, { HINANL_MEISHI_SAHEN | HINANL_JOSUSHI, 0, 0 }, 1 },
	{ HINKIND_SETSUBI, SETSUBI_JOSUSHI, HINSI_JOSUSHI, { HINANL_MEISHI | HINANL_JOSUSHI, 0, 0 }, 1 },
	{ HINKIND_SETSUBI, SETSUBI_JOSUSHI, HINSI_JOSUSHI,
	    { HINANL_MEISHI | HINANL_MEISHI_SAHEN | HINANL_JOSUSHI, 0, 0 }, 1 },
	{ HINKIND_SETSUBI, SETSUBI_SETSUBIGO | SETSUBI_JOSUSHI, HINSI_JOSUSHI,
	    { HINANL_SETSUBIGO | HINANL_JOSUSHI, 0, 0 }, 1 },
	{ HINKIND_SETSUBI, SETSUBI_SETSUBIGO | SETSUBI_JOSUSHI, HINSI_JOSUSHI,
	    { HINANL_MEISHI | HINANL_SETSUBIGO | HINANL_JOSUSHI, 0, 0 }, 1 },
	{ HINKIND_SETSUBI, SETSUBI_SETSUBIGO | SETSUBI_JOSUSHI, HINSI_JOSUSHI,
	    { HINANL_MEISHI_SAHEN | HINANL_SETSUBIGO | HINANL_JOSUSHI, 0, 0 }, 1 },
	{ HINKIND_SETSUBI, SETSUBI_SETSUBIGO | SETSUBI_JOSUSHI, HINSI_JOSUSHI,
	    { HINANL_MEISHI | HINANL_MEISHI_SAHEN | HINANL_SETSUBIGO | HINANL_JOSUSHI, 0, 0 }, 1 },
	{ 0, 0, 0, { 0, 0, 0 }, 0 },
};

/* The bytes from HINANL_POS_GODAN on for each row: ANLHIN_GODAN_*. */
struct GODANTBL {
	unsigned char anl[2];
};

static const int GODAN_KOSU = 13;
static const GODANTBL GODAN_TBL[GODAN_KOSU] = {
	{ { 0x80, 0x00 } }, /* GODAN_WA */
	{ { 0x40, 0x00 } }, /* GODAN_KA */
	{ { 0x20, 0x00 } }, /* GODAN_GA */
	{ { 0x10, 0x00 } }, /* GODAN_SA */
	{ { 0x08, 0x00 } }, /* GODAN_TA */
	{ { 0x04, 0x00 } }, /* GODAN_NA */
	{ { 0x02, 0x00 } }, /* GODAN_BA */
	{ { 0x01, 0x00 } }, /* GODAN_MA */
	{ { 0x00, 0x80 } }, /* GODAN_RA */
	{ { 0x00, 0x40 } }, /* GODAN_HA */
	{ { 0x00, 0x20 } }, /* GODAN_WA2 */
	{ { 0x00, 0x10 } }, /* GODAN_KA2 */
	{ { 0x00, 0x08 } }, /* GODAN_RA2 */
};

struct KOYUTBL {
	unsigned char sub;
	unsigned char no;
};

static const KOYUTBL KOYU_TBL[] = {
	{ KOYU_SEI, HINSI_KOYU_SEI },
	{ KOYU_MEI, HINSI_KOYU_MEI },
	{ KOYU_HOKA, HINSI_KOYU_HOKA },
	{ KOYU_CHIMEI, HINSI_KOYU_CHIMEI },
	{ KOYU_SOSHIKI, HINSI_KOYU_SOSHIKI },
	{ KOYU_SHOHIN, HINSI_KOYU_SHOHIN },
	{ KOYU_IPPAN, HINSI_KOYU_IPPAN },
	{ 0, 0 },
};

/* What a suffix or a counter makes of the word before it. */
struct SETSUBITBL {
	unsigned char make;
	unsigned short kosu; /* how many of no[] there are */
	unsigned char no[4];
};

static const int SETSUBI_KOSU = 16;
/* The row is make >> 4. */
static const SETSUBITBL SETSUBI_TBL[SETSUBI_KOSU] = {
	{ 0, 0, { 0 } },
	{ SETSUBI_MAKE_KEIDO, 1, { HINSI_KEIYODOSHI } },
	{ SETSUBI_MAKE_ZAHEN, 1, { HINSI_ZAHEN } },
	{ SETSUBI_MAKE_ZAHEN | SETSUBI_MAKE_KEIDO, 2, { HINSI_ZAHEN, HINSI_KEIYODOSHI } },
	{ SETSUBI_MAKE_SAHEN, 1, { HINSI_SAHEN } },
	{ SETSUBI_MAKE_SAHEN | SETSUBI_MAKE_KEIDO, 2, { HINSI_SAHEN, HINSI_KEIYODOSHI } },
	{ SETSUBI_MAKE_SAHEN | SETSUBI_MAKE_ZAHEN, 2, { HINSI_SAHEN, HINSI_ZAHEN } },
	{ SETSUBI_MAKE_SAHEN | SETSUBI_MAKE_ZAHEN | SETSUBI_MAKE_KEIDO, 3,
	    { HINSI_SAHEN, HINSI_ZAHEN, HINSI_KEIYODOSHI } },
	{ SETSUBI_MAKE_MEISHI, 1, { HINSI_MEISHI } },
	{ SETSUBI_MAKE_MEISHI | SETSUBI_MAKE_KEIDO, 1, { HINSI_MEISHI_KEIDO } },
	{ SETSUBI_MAKE_MEISHI | SETSUBI_MAKE_ZAHEN, 1, { HINSI_MEISHI_ZAHEN } },
	{ SETSUBI_MAKE_MEISHI | SETSUBI_MAKE_ZAHEN | SETSUBI_MAKE_KEIDO, 2, { HINSI_MEISHI_ZAHEN, HINSI_KEIYODOSHI } },
	{ SETSUBI_MAKE_MEISHI | SETSUBI_MAKE_SAHEN, 1, { HINSI_MEISHI_SAHEN } },
	{ SETSUBI_MAKE_MEISHI | SETSUBI_MAKE_SAHEN | SETSUBI_MAKE_KEIDO, 1, { HINSI_MEISHI_SAHEN_KEIDO } },
	{ SETSUBI_MAKE_MEISHI | SETSUBI_MAKE_SAHEN | SETSUBI_MAKE_ZAHEN, 2, { HINSI_MEISHI_SAHEN, HINSI_ZAHEN } },
	{ SETSUBI_MAKE_MEISHI | SETSUBI_MAKE_SAHEN | SETSUBI_MAKE_ZAHEN | SETSUBI_MAKE_KEIDO, 2,
	    { HINSI_MEISHI_SAHEN_KEIDO, HINSI_ZAHEN } },
};

CDicHinsi::CDicHinsi()
{
	Init();
}

CDicHinsi::~CDicHinsi()
{}

int CDicHinsi::Init()
{
	len = 0;
	info = 0;
	return 1;
}

/* Reads the form of the dictionary; returns 0 if it does not fit in size. */
int CDicHinsi::SetHinsiDic(const unsigned char *dic, unsigned long size)
{
	const unsigned char *p;
	unsigned long i;

	Init();
	if (size == 0)
		return 0;
	p = dic;
	info = *p++;
	len = 1;
	len++;
	if (info & HININFO_SUB)
		len++;
	if (info & HININFO_DELETED)
		len++;
	if (info & HININFO_ATTR1)
		len += HININFO_ATTR1_SIZE;
	if (info & HININFO_ATTR2)
		len += HININFO_ATTR2_SIZE;
	if (info & HININFO_ATTR3)
		len += HININFO_ATTR3_SIZE;
	if (info & HININFO_EXTRA)
		len++;
	if (info & HININFO_AUTO)
		len++;
	if (len > size) {
		Init();
		return 0;
	}
	kind = *p++;
	if (info & HININFO_SUB)
		sub = *p++;
	if (info & HININFO_DELETED)
		deleted = *p++;
	if (info & HININFO_ATTR1) {
		for (i = 0; i < HININFO_ATTR1_SIZE; i++)
			attr1[i] = *p++;
	}
	if (info & HININFO_ATTR2) {
		for (i = 0; i < HININFO_ATTR2_SIZE; i++)
			attr2[i] = *p++;
	}
	if (info & HININFO_ATTR3) {
		for (i = 0; i < HININFO_ATTR3_SIZE; i++)
			attr3[i] = *p++;
	}
	if (info & HININFO_EXTRA)
		extra = *p++;
	if (info & HININFO_AUTO)
		autoKind = *p;
	return 1;
}

/* Reads the form of the analysis; returns 0, without a part of speech, if no row of the table is equal. */
int CDicHinsi::SetHinsiAnl(const unsigned char *anl)
{
	unsigned long i;
	unsigned long j;
	int same;

	Init();
	for (i = 0; HINSI_TBL[i].kind; i++) {
		same = 1;
		for (j = 0; j < HINSI_TBL[i].anlKosu; j++) {
			if (anl[HINANL_POS_MEISHI + j] != HINSI_TBL[i].anl[j]) {
				same = 0;
				break;
			}
		}
		if (!same)
			continue;
		len = 1;
		kind = HINSI_TBL[i].kind;
		len++;
		if (kind == HINKIND_MEISHI) {
			/* The proper nouns are equal to the row of the noun, which comes first. */
			if (anl[HINANL_POS_KOYU]) {
				kind = HINKIND_KOYU;
				sub = anl[HINANL_POS_KOYU];
				info |= HININFO_SUB;
				len++;
			}
		} else if (kind == HINKIND_SETSUBI) {
			sub = (unsigned char)((anl[4] & SETSUBI_ATTR_MASK)
			    | ((anl[HINANL_POS_MEISHI] & HINANL_SETSUBIGO) ? SETSUBI_SETSUBIGO : 0)
			    | ((anl[HINANL_POS_MEISHI] & HINANL_JOSUSHI) ? SETSUBI_JOSUSHI : 0));
			info |= HININFO_SUB;
			len++;
			if (anl[HINANL_POS_MEISHI] & (HINANL_MEISHI | HINANL_MEISHI_SAHEN))
				sub |= SETSUBI_MAKE_MEISHI;
			if (anl[HINANL_POS_DOSHI] & HINANL_SAHEN)
				sub |= SETSUBI_MAKE_SAHEN;
			if (anl[HINANL_POS_DOSHI] & HINANL_ZAHEN)
				sub |= SETSUBI_MAKE_ZAHEN;
			if (anl[HINANL_POS_FUKUSHI] & (HINANL_KEIDO | HINANL_KEIDO_TARI))
				sub |= SETSUBI_MAKE_KEIDO;
		} else if (kind == HINKIND_GODAN) {
			unsigned long row;

			for (row = 0; row < GODAN_KOSU; row++) {
				if (anl[HINANL_POS_GODAN] == GODAN_TBL[row].anl[0]
				    && anl[HINANL_POS_GODAN + 1] == GODAN_TBL[row].anl[1]) {
					sub = row + 1;
					info |= HININFO_SUB;
					len++;
					break;
				}
			}
		}
		/* The attributes, each part only if it has something. */
		if ((anl[0] & 0xF) || (anl[4] & 0x70) || anl[3]) {
			attr1[0] = (anl[0] & 0xF) | (anl[4] & 0x70);
			attr1[1] = anl[3];
			info |= HININFO_ATTR1;
			len += HININFO_ATTR1_SIZE;
		}
		if ((anl[0] & HINSI0_FB_MASK) || anl[1] || anl[2]) {
			attr2[0] = anl[0] & HINSI0_FB_MASK;
			attr2[1] = anl[1];
			attr2[2] = anl[2];
			info |= HININFO_ATTR2;
			len += HININFO_ATTR2_SIZE;
		}
		if ((anl[4] & HINSI4_NOT_MEISHI) || (anl[5] & 0xF0) || anl[6]) {
			attr3[0] = (anl[5] & 0xF0) | ((anl[4] & HINSI4_NOT_MEISHI) >> 4);
			attr3[1] = anl[6];
			attr3[2] = 0;
			info |= HININFO_ATTR3;
			len += HININFO_ATTR3_SIZE;
		}
		if (anl[HINANL_POS_GODAN] && kind != HINKIND_GODAN) {
			extra = anl[HINANL_POS_GODAN];
			info |= HININFO_EXTRA;
			len++;
		}
		if (anl[HINANL_POS_AUTO] & AUTOKIND_MASK) {
			autoKind = anl[HINANL_POS_AUTO];
			info |= HININFO_AUTO;
			len++;
		}
		return 1;
	}
	return 0;
}

/* A word with only the part of speech `no`; returns 0 if there is none with this number. */
int CDicHinsi::SetHinsiNo(unsigned long no)
{
	unsigned long i;

	Init();
	for (i = 0; HINSI_TBL[i].kind; i++) {
		if (HINSI_TBL[i].no == (unsigned char)no) {
			len = 2;
			info = 0; /* redundant as written */
			kind = HINSI_TBL[i].kind;
			if (HINSI_TBL[i].sub) {
				len++;
				info |= HININFO_SUB;
				sub = HINSI_TBL[i].sub;
			}
			return 1;
		}
	}
	return 0;
}

int CDicHinsi::GetHinsiDic(unsigned char *dic, unsigned long size)
{
	if (len && len <= size) {
		unsigned char *p = dic;

		*p++ = info;
		*p++ = kind;
		if (info & HININFO_SUB)
			*p++ = sub;
		if (info & HININFO_DELETED)
			*p++ = deleted;
		if (info & HININFO_ATTR1) {
			*p++ = attr1[0];
			*p++ = attr1[1];
		}
		if (info & HININFO_ATTR2) {
			*p++ = attr2[0];
			*p++ = attr2[1];
			*p++ = attr2[2];
		}
		if (info & HININFO_ATTR3) {
			*p++ = attr3[0];
			*p++ = attr3[1];
			*p++ = attr3[2];
		}
		if (info & HININFO_EXTRA)
			*p++ = extra;
		if (info & HININFO_AUTO)
			*p = autoKind;
		return 1;
	}
	return 0;
}

/* The form of the dictionary without the attributes and `extra`; nothing calls it. */
int CDicHinsi::GetHinsiDicSub(unsigned char *dic, unsigned long size)
{
	if (len && len <= size) {
		unsigned char *p = dic;

		*p++ = info & (HININFO_SUB | HININFO_DELETED | HININFO_AUTO);
		*p++ = kind;
		if (info & HININFO_SUB)
			*p++ = sub;
		if (info & HININFO_DELETED)
			*p++ = deleted;
		if (info & HININFO_AUTO)
			*p = autoKind;
		return 1;
	}
	return 0;
}

int CDicHinsi::GetHinsiAnl(unsigned char *anl, int single)
{
	if (len) {
		unsigned long i;

		dZeroMemory(anl, HINSI_ANL_SIZE);
		if (info & HININFO_ATTR1) {
			anl[0] |= attr1[0] & 0xF;
			anl[3] = attr1[1];
			anl[4] |= attr1[0] & 0x70;
		}
		if (info & HININFO_ATTR2) {
			anl[0] |= attr2[0] & HINSI0_FB_MASK;
			anl[1] = attr2[1];
			anl[2] = attr2[2];
		}
		if (info & HININFO_ATTR3) {
			if (attr3[0] & (HINSI4_NOT_MEISHI >> 4))
				anl[4] |= HINSI4_NOT_MEISHI;
			anl[5] = attr3[0] & 0xF0;
			anl[6] = attr3[1];
		}
		if ((info & HININFO_SUB) && kind == HINKIND_SETSUBI)
			anl[4] |= sub & SETSUBI_ATTR_MASK;
		if (info & HININFO_AUTO)
			anl[HINANL_POS_AUTO] = autoKind;
		if ((info & HININFO_SUB) && kind == HINKIND_KOYU) {
			anl[HINANL_POS_KOYU] = sub;
			if (single && (info & HININFO_DELETED))
				anl[HINANL_POS_KOYU] &= ~deleted;
		}
		for (i = 0; HINSI_TBL[i].kind != HINKIND_SETSUBI; i++) {
			if (kind == HINSI_TBL[i].kind) {
				anl[HINANL_POS_MEISHI] = HINSI_TBL[i].anl[0];
				anl[HINANL_POS_FUKUSHI] = HINSI_TBL[i].anl[1];
				anl[HINANL_POS_DOSHI] = HINSI_TBL[i].anl[2];
				break;
			}
		}
		/* This kind has the bits of its two parts, so `deleted` has them too. */
		if (kind == HINKIND_MEISHI_FUKUSHI && single && (info & HININFO_DELETED)) {
			if (deleted & HINKIND_MEISHI)
				anl[HINANL_POS_MEISHI] &= ~HINANL_MEISHI;
			if (deleted & HINKIND_FUKUSHI)
				anl[HINANL_POS_FUKUSHI] &= ~HINANL_FUKUSHI;
		}
		if (kind == HINKIND_SETSUBI) {
			unsigned char mask;

			if (sub & SETSUBI_SETSUBIGO) {
				anl[HINANL_POS_MEISHI] |= HINANL_SETSUBIGO;
				if (single && (info & HININFO_DELETED) && (deleted & SETSUBI_SETSUBIGO))
					anl[HINANL_POS_MEISHI] &= ~HINANL_SETSUBIGO;
			}
			if (sub & SETSUBI_JOSUSHI) {
				anl[HINANL_POS_MEISHI] |= HINANL_JOSUSHI;
				if (single && (info & HININFO_DELETED) && (deleted & SETSUBI_JOSUSHI))
					anl[HINANL_POS_MEISHI] &= ~HINANL_JOSUSHI;
			}
			/* What it makes; a noun and a verb in "suru" together are one part of speech. */
			mask = SETSUBI_MAKE_MEISHI | SETSUBI_MAKE_SAHEN;
			if ((sub & mask) == mask) {
				anl[HINANL_POS_MEISHI] |= HINANL_MEISHI_SAHEN;
				if (single && (info & HININFO_DELETED) && (deleted & mask) == mask)
					anl[HINANL_POS_MEISHI] &= ~HINANL_MEISHI_SAHEN;
			} else if (sub & SETSUBI_MAKE_MEISHI) {
				anl[HINANL_POS_MEISHI] |= HINANL_MEISHI;
				if (single && (info & HININFO_DELETED) && (deleted & SETSUBI_MAKE_MEISHI))
					anl[HINANL_POS_MEISHI] &= ~HINANL_MEISHI;
			}
			if (sub & SETSUBI_MAKE_SAHEN) {
				anl[HINANL_POS_DOSHI] |= HINANL_SAHEN;
				if (single && (info & HININFO_DELETED) && (deleted & SETSUBI_MAKE_SAHEN))
					anl[HINANL_POS_DOSHI] &= ~HINANL_SAHEN;
			}
			if (sub & SETSUBI_MAKE_ZAHEN) {
				anl[HINANL_POS_DOSHI] |= HINANL_ZAHEN;
				if (single && (info & HININFO_DELETED) && (deleted & SETSUBI_MAKE_ZAHEN))
					anl[HINANL_POS_DOSHI] &= ~HINANL_ZAHEN;
			}
			if (sub & SETSUBI_MAKE_KEIDO) {
				anl[HINANL_POS_FUKUSHI] |= HINANL_KEIDO;
				if (single && (info & HININFO_DELETED) && (deleted & SETSUBI_MAKE_KEIDO))
					anl[HINANL_POS_FUKUSHI] &= ~HINANL_KEIDO;
			}
		}
		if (kind == HINKIND_GODAN) {
			if (sub && sub <= GODAN_KOSU) {
				anl[HINANL_POS_GODAN] = GODAN_TBL[sub - 1].anl[0];
				anl[HINANL_POS_GODAN + 1] = GODAN_TBL[sub - 1].anl[1];
			} else {
				return 0;
			}
		} else if (info & HININFO_EXTRA) {
			anl[HINANL_POS_GODAN] = extra;
		}
		return 1;
	}
	return 0;
}

/* Returns the number (HINSI_*) of the part of speech `n` of the word, from 0. */
unsigned long CDicHinsi::GetHinsiNo(unsigned long n, int single) const
{
	if (len) {
		if (kind == HINKIND_MEISHI_FUKUSHI) {
			if (single && (info & HININFO_DELETED))
				return (kind & deleted) == HINKIND_MEISHI ? HINSI_FUKUSHI : HINSI_MEISHI;
			else
				return n == 0 ? HINSI_MEISHI : HINSI_FUKUSHI;
		} else if (kind == HINKIND_SETSUBI) {
			unsigned char bits = sub;

			if (single && (info & HININFO_DELETED))
				bits &= ~deleted;
			/* First what the word is, then what it makes. */
			if ((bits & SETSUBI_KIND_MASK) == SETSUBI_SETSUBIGO) {
				if (n == 0)
					return HINSI_SETSUBIGO;
				else
					n--;
			} else if ((bits & SETSUBI_KIND_MASK) == SETSUBI_JOSUSHI) {
				if (n == 0)
					return HINSI_JOSUSHI;
				else
					n--;
			} else if ((bits & SETSUBI_KIND_MASK) == (SETSUBI_SETSUBIGO | SETSUBI_JOSUSHI)) {
				if (n == 0)
					return HINSI_SETSUBIGO;
				else if (n == 1)
					return HINSI_JOSUSHI;
				else
					n -= 2;
			}
			return SETSUBI_TBL[(bits & SETSUBI_MAKE_MASK) >> 4].no[n];
		} else if (kind == HINKIND_KOYU) {
			unsigned char bits = sub;
			unsigned long i;

			if (single && (info & HININFO_DELETED))
				bits &= ~deleted;
			for (i = 0; KOYU_TBL[i].sub; i++) {
				if (KOYU_TBL[i].sub & bits) {
					if (n == 0)
						return KOYU_TBL[i].no;
					n--;
				}
			}
		} else {
			unsigned long i;

			for (i = 0; HINSI_TBL[i].kind; i++) {
				if (HINSI_TBL[i].kind == kind) {
					if (HINSI_TBL[i].sub == 0 || ((info & HININFO_SUB) && HINSI_TBL[i].sub == sub))
						return HINSI_TBL[i].no;
				}
			}
		}
	}
	return 0;
}

/* Returns how many parts of speech the word has. */
unsigned long CDicHinsi::GetHinsiCtr(int single) const
{
	unsigned long ctr;
	unsigned long i;
	unsigned long j;

	if (len) {
		ctr = 1;
		if (kind == HINKIND_MEISHI_FUKUSHI) {
			ctr++;
			if (single && (info & HININFO_DELETED)) {
				if (deleted & HINKIND_MEISHI)
					ctr--;
				if (deleted & HINKIND_FUKUSHI)
					ctr--;
			}
		} else if (kind == HINKIND_SETSUBI) {
			ctr = 0;
			if (info & HININFO_SUB) {
				if (sub & SETSUBI_SETSUBIGO)
					ctr++;
				if (sub & SETSUBI_JOSUSHI)
					ctr++;
				for (i = 0; i < SETSUBI_KOSU; i++) {
					if (SETSUBI_TBL[i].make == (sub & SETSUBI_MAKE_MASK)) {
						ctr += SETSUBI_TBL[i].kosu;
						break;
					}
				}
				if (single && (info & HININFO_DELETED)) {
					if (deleted & SETSUBI_SETSUBIGO)
						ctr--;
					if (deleted & SETSUBI_JOSUSHI)
						ctr--;
					for (j = 0; j < SETSUBI_KOSU; j++) {
						if (SETSUBI_TBL[j].make == (deleted & SETSUBI_MAKE_MASK)) {
							ctr -= SETSUBI_TBL[j].kosu;
							break;
						}
					}
				}
			}
		} else if (kind == HINKIND_KOYU && (info & HININFO_SUB)) {
			ctr = 0;
			for (j = 0; KOYU_TBL[j].sub; j++) {
				if (KOYU_TBL[j].sub & sub)
					ctr++;
			}
			if (single && (info & HININFO_DELETED)) {
				for (j = 0; KOYU_TBL[j].sub; j++) {
					if (KOYU_TBL[j].sub & deleted)
						ctr--;
				}
			}
		}
		return ctr;
	}
	return 0;
}

unsigned long CDicHinsi::GetLen()
{
	return len;
}

/* Nothing calls it. */
unsigned long CDicHinsi::GetLenSub()
{
	return 0;
}

/* Sets how the word was registered by itself; AUTOKIND_NONE, or a kind that does not exist, takes it away. */
int CDicHinsi::ChgAutoKind(unsigned long newKind)
{
	if (len == 0)
		return 0;
	if (newKind && newKind <= AUTOKIND_MAX) {
		if (!(info & HININFO_AUTO)) {
			info |= HININFO_AUTO;
			len++;
		}
		autoKind = newKind;
	} else if (info & HININFO_AUTO) {
		info &= ~HININFO_AUTO;
		autoKind = newKind; /* redundant as written */
		len--;
	}
	return 1;
}

unsigned long CDicHinsi::GetAutoKind()
{
	if (len == 0)
		return 0;
	if (info & HININFO_AUTO)
		return autoKind;
	return 0;
}

/* Whether two words have the same parts of speech; the attributes do not count. */
int CDicHinsi::Compare(const CDicHinsi &other, int single) const
{
	unsigned char kind1;
	unsigned char kind2;
	unsigned char sub1;
	unsigned char sub2;

	if (len == 0 || other.len == 0)
		return 0;
	kind1 = kind;
	kind2 = other.kind;
	if (info & HININFO_SUB) {
		sub1 = sub;
		sub2 = other.sub;
	}
	if ((info & HININFO_DELETED) && single) {
		if (kind1 == HINKIND_MEISHI_FUKUSHI)
			kind1 &= ~deleted;
		else
			sub1 &= ~other.deleted; /* NOTE: bug: must be ~deleted; other.deleted may have no value */
	}
	if ((other.info & HININFO_DELETED) && single) {
		if (kind2 == HINKIND_MEISHI_FUKUSHI)
			kind2 &= ~other.deleted;
		else
			sub2 &= ~other.deleted;
	}
	if (kind2 != kind1)
		return 0;
	if ((info & HININFO_SUB) && (other.info & HININFO_SUB)) {
		if (kind1 == HINKIND_SETSUBI) {
			if ((sub1 & SETSUBI_CMP_MASK) != (sub2 & SETSUBI_CMP_MASK))
				return 0;
		} else if (kind1 == HINKIND_KOYU) {
			if ((sub1 & KOYU_CMP_MASK) != (sub2 & KOYU_CMP_MASK))
				return 0;
		} else if (sub1 != sub2) {
			return 0;
		}
	}
	return 1;
}

/* Whether the word has all the parts of speech of the other one. */
int CDicHinsi::IsIncluded(const CDicHinsi &other, int single)
{
	unsigned char anl1[HINSI_ANL_SIZE];
	unsigned char anl2[HINSI_ANL_SIZE];
	int ok = 1;
	CDicHinsi *p = (CDicHinsi *)&other;
	unsigned long no;
	unsigned long ctr;
	int i;

	if (p->GetHinsiCtr(single) == 1) {
		no = p->GetHinsiNo(0, 0); /* NOTE: bug: must be (0, single): this one can be deleted */
		ctr = GetHinsiCtr(single);
		for (i = 0; i < ctr; i++) {
			if (GetHinsiNo(i, single) == no)
				return 1;
		}
		return 0;
	}
	if (!GetHinsiAnl(anl1, single) || !p->GetHinsiAnl(anl2, single))
		return 0;
	/* Two or more kinds of proper noun are never included, whatever the word has. */
	if (anl1[HINANL_POS_KOYU] && !(anl1[HINANL_POS_KOYU] & anl2[HINANL_POS_KOYU]))
		return 0;
	else if (anl2[HINANL_POS_KOYU])
		return 0;
	for (i = HINANL_POS_MEISHI; i <= HINANL_POS_DOSHI; i++) {
		anl1[i] &= anl2[i];
		if (anl2[i] != anl1[i]) {
			ok = 0;
			break;
		}
	}
	if (ok && (anl1[HINANL_POS_DOSHI] & HINANL_GODAN)) {
		for (i = HINANL_POS_GODAN; i < HINSI_ANL_SIZE; i++) {
			anl1[i] &= anl2[i];
			if (anl2[i] != anl1[i]) {
				ok = 0;
				break;
			}
		}
	}
	return ok;
}

/* Deletes a part of speech: it stays in sub, or in kind, and its bit goes in `deleted`. */
int CDicHinsi::DeleteHinsiNo(unsigned long no)
{
	unsigned long i;

	if (!(info & HININFO_DELETED)) {
		info |= HININFO_DELETED;
		deleted = 0;
		len++;
	}
	if (kind == HINKIND_MEISHI_FUKUSHI) {
		if (no == HINSI_MEISHI)
			deleted |= HINKIND_MEISHI;
		else if (no == HINSI_FUKUSHI)
			deleted |= HINKIND_FUKUSHI;
	} else if (kind == HINKIND_KOYU) {
		for (i = 0; KOYU_TBL[i].sub; i++) {
			if (KOYU_TBL[i].no == (unsigned char)no) {
				deleted |= KOYU_TBL[i].sub;
				break;
			}
		}
	} else if (kind == HINKIND_SETSUBI) {
		if (no == HINSI_SETSUBIGO) {
			deleted |= SETSUBI_SETSUBIGO;
		} else if (no == HINSI_JOSUSHI) {
			deleted |= SETSUBI_JOSUSHI;
		} else {
			for (i = 0; i < SETSUBI_KOSU; i++) {
				if (SETSUBI_TBL[i].kosu == 1 && SETSUBI_TBL[i].no[0] == (unsigned char)no) {
					deleted |= SETSUBI_TBL[i].make;
					break;
				}
			}
		}
	}
	return 1;
}

int CDicHinsi::IsInvisible()
{
	if ((info & HININFO_ATTR3) && (attr3[1] & HINSI_INVISIBLE))
		return 1;
	return 0;
}

/* All the attributes go away, not only HINSI_INVISIBLE. */
void CDicHinsi::SetVisible()
{
	if (info & HININFO_ATTR1) {
		info &= ~HININFO_ATTR1;
		len -= HININFO_ATTR1_SIZE;
	}
	if (info & HININFO_ATTR2) {
		info &= ~HININFO_ATTR2;
		len -= HININFO_ATTR2_SIZE;
	}
	if (info & HININFO_ATTR3) {
		info &= ~HININFO_ATTR3;
		len -= HININFO_ATTR3_SIZE;
	}
}
