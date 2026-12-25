/*
 * The candidates (koho) of the analysis for a phrase (bunsetu): a word and the attached words (fuzokugo) after it.
 */

#ifndef ATOK12ENGINE_KOHOTBL_H
#define ATOK12ENGINE_KOHOTBL_H

/* CKohoCommon::partLen */
#define KOHOPART_SETTOGO 0 /* a prefix (settogo) before the word */
#define KOHOPART_WORD 1 /* the word, without what is attached to it */
#define KOHOPART_GOBI 2 /* with its inflected ending (gobi) */

/* CKohoCommon::state */
#define KOHOSTATE_GOBI 3    /* the inflected ending is still to examine */
#define KOHOSTATE_FUZO 4    /* the attached words are still to examine */
#define KOHOSTATE_DONE 0x20 /* there is nothing more to examine */

/* CKohoCommon::route: what can follow the word */
#define KOHOROUTE_KATUYOU 0x20 /* an inflected ending (katuyou) */
#define KOHOROUTE_HENKAKU 0x30 /* the ending of "kuru" and "suru", whose stem changes */
#define KOHOROUTE_DOKURITU 0x40 /* only a few attached words: the word stands alone (dokuritu) */
#define KOHOROUTE_TAIGEN 0x80  /* the attached words of a noun (taigen) or of an adjective */
#define KOHOROUTE_MASK 0xE0

/* CKohoCommon::fuzoEnd */
#define FUZOEND_NOT_END 0x40 /* another attached word must follow */
#define FUZOEND_LEN 0x3F

#define KOHOLIST_END 0xFF /* after the last one in a list of numbers of candidates */

/* What all the tables of candidates have. */
class CKohoCommon {
public:
	void Clear()
	{
		short i;

		state = route = len = affix = suusiLen = 0;
		fuzoNum = 0;
		for (i = 0; i < sizeof(partLen); i++)
			partLen[i] = 0;
		for (i = 0; i < 4; i++)
			fuzoEnd[i] = fuzoKind[i] = 0;
		for (i = 0; i < sizeof(hinsi); i++)
			hinsi[i] = 0;
	}

	unsigned char state; /* KOHOSTATE_*, 0 = there is no candidate */
	unsigned char route; /* KOHOROUTE_* */
	/* The characters of the reading. */
	unsigned char len;
	unsigned char affix;    /* AFFIX_* */
	unsigned char suusiLen; /* the numeral before the word */
	unsigned char partLen[3]; /* KOHOPART_*: up to the end of a part */
	unsigned char fuzoNum; /* how many attached words there are */
	/* The lengths that the phrase can have, the longest first, and what is the last attached word of each one. */
	unsigned char fuzoEnd[4];
	unsigned char fuzoKind[4];
	unsigned char hinsi[16];
};

/* A candidate. */
struct KHTBL : public CKohoCommon {
	void Clear()
	{
		unsigned short i, j;

		CKohoCommon::Clear();
		parsedLen = 0;
		fuzoLen = fuzoTop = fuzoLast = fuzoGokan = 0;
		for (i = 0; i < 3; i++) {
			for (j = 0; j < 3; j++)
				fuzoHinsi[i][j] = 0;
		}
		for (i = 0; i < 4; i++)
			fuzoFlags[i] = 0;
		tangokanLen = 0;
	}

	unsigned char parsedLen; /* how much of the reading has been examined */
	unsigned char fuzoFlags[4];
	unsigned char fuzoHinsi[3][3]; /* hinsi from HINPOS_GODAN on, of the lengths after the first one */
	unsigned char fuzoGokan; /* the first attached word stands after the stem alone (gokan) */
	unsigned char fuzoLen; /* parsedLen when the attached words were examined, 0 = not yet */
	/* The attached words that were found: from fuzoTop to fuzoLast of CAnalysis::fuzoBuf. */
	unsigned char fuzoTop;
	unsigned char fuzoLast;
	unsigned char tangokanLen; /* the length of the short stem (tan-gokan) of the word, or 0 */
};

/* A phrase of the answer. */
struct ANSTBL : public CKohoCommon {
	void Clear()
	{
		CKohoCommon::Clear();
		kakari = 0;
	}
	void operator=(const CKohoCommon &src) { *(CKohoCommon *)this = src; }

	unsigned char kakari; /* KAKARI_* */
};

/* A phrase that can take the place of one of the answer, with another word. */
struct KHSUB : public ANSTBL {
	void Clear()
	{
		ANSTBL::Clear();
		kohoNo = 0;
	}
	void operator=(const ANSTBL &src) { *(ANSTBL *)this = src; }
	void operator=(const CKohoCommon &src) { *(CKohoCommon *)this = src; }

	short kohoNo; /* CAnalysis::koho: the candidate that it was taken from */
};

#endif
