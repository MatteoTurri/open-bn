/*
 * CAbbrev: the abbreviations. A phrase of the history of decisions is a candidate as soon as its reading begins with
 * what the user has typed, alone or with the phrases that were decided after it.
 */

#ifndef ATOK12ENGINE_CABBREV_H
#define ATOK12ENGINE_CABBREV_H

#include "constanl.h"
#include "constdec.h"
#include "cdecisionhistory.h"
#include "htbl2.h"

class CConvertEngine;
class CDecisionBunsetu;
struct CAT_PRE;

/*
 * CAbbrev::getEvalValueAt(): the greatest value is the best. The phrase goes with the one before the reading (kyoki);
 * its class; points; and 0xFFFF - its number, so that the latest wins. ABBREV_EVAL_CLASS_MASK is not used.
 */
const int ABBREV_EVAL_KYOKI = 0x80000000;
const int ABBREV_EVAL_CLASS_MASK = 0x70000000;
const int ABBREV_EVAL_CLASS_SHIFT = 28;
const int ABBREV_EVAL_POINT_MASK = 0x0F000000;
const int ABBREV_EVAL_POINT_SHIFT = 24;
const int ABBREV_EVAL_POINT_MAX = 15;
const int ABBREV_EVAL_NO_MASK = 0xFFFF;

#define ABBREV_HISTORY_NUM 2
#define ABBREV_HYOKI_MAX 64
#define ABBREV_HYOKI_BUF 81
#define ABBREV_YOMI_MAX 32 /* nothing is looked for if the reading has exactly this length */
#define ABBREV_SUFFIX_MAX 32

/*
 * HTBL::hyokiNo and HTBL2::hyokiNo of a word with HYOKINO_RIREKI: DEC_HYOKI_NO_MASK = how many phrases it joins, the
 * bits of DEC_BUNSETU_NO_MAX = the number of the first one, HYOKINO_LRN_KAKARI = the history that has it.
 */
#define ABBREV_HISTORY(hyokiNo) ((hyokiNo) & HYOKINO_LRN_KAKARI ? 1 : 0)
#define ABBREV_NO(hyokiNo) ((hyokiNo) & DEC_BUNSETU_NO_MAX)

/* 1 if the first n characters are the same */
int wcharncmp(const unsigned short *a, const unsigned short *b, int n);

class CAbbrev {
public:
	CAbbrev(CConvertEngine *engine, CDecisionHistory *history, CDecisionHistory *history2);
	virtual ~CAbbrev();

	/* CDecisionBunsetu::SetCaseFold() and SetDakutenYure() */
	void SetAbbrevMode(int caseFold, int dakutenYure);
	void SetPreKaku(const CAT_PRE *preKaku, unsigned char preKakari);

	/*
	 * Finds the best phrase. Without dst and dstWord it goes in CConvertEngine::out*. `next`: only if it is not
	 * among the candidates.
	 */
	int GetAbbrevFirst(const unsigned char *yomi, int yomiLen, const unsigned char *romaji, int romajiLen,
	    unsigned short *dst, HTBL2 *dstWord, int next);

	/* Then finds all of them: they are added to the list, that has one word. Returns their number. */
	void SetKohoList(int num, HTBL *koho, int max, unsigned char *text, int textMax);
	int GetAbbrevList(const unsigned char *yomi, int yomiLen, const unsigned char *romaji, int romajiLen,
	    short *textSize);
	/* A group is the candidates that begin with the same word. */
	int GetNextKohoGroup(int no);
	int GetPrevKohoGroup(int no);

	/* How many characters of a candidate to show. */
	int GetAbbrevDecorationShortLen(unsigned short *hyoki, const HTBL2 *word);

	/* The punctuation at the head of the reading: it is the end (suffix) of the phrase before. */
	const unsigned short *GetSuffixMentionString() const;
	const unsigned char *GetSuffixKanaString() const { return yomi; }
	int GetSuffixKanaLen() const { return suffixKanaLen; }
	int GetSuffixMentionLen() const { return suffixMentionLen; }

private:
	int addKohoList(int kind, int no, unsigned short *hyoki, HTBL2 *word);
	int getKohoPos(int kind, int no, const unsigned short *hyoki, const HTBL2 *word);
	int isHyokiIncludeKoho(const unsigned short *hyoki, const HTBL2 *word, int no);
	int isSameKohoExist(const unsigned short *hyoki, const HTBL2 *word);
	void selectKohoList();
	int isSameKohoGroup(int a, int b);
	int getNormalKohoMaxWidth();
	unsigned long getEvalValueAt(int kind, int no);
	int chkPreKakuKyoki(int kind, int no, CDecisionBunsetu *bunsetu);
	int getAbbrevKoho(int kind, int no, int num, unsigned short *hyoki, HTBL2 *word);
	void outAbbrevKoho(unsigned short *hyoki, HTBL2 *word);
	int chkValidAbbrevKoho(int kind, int no, int next, unsigned short *hyoki, HTBL2 *word);
	int setAbbrevSuffix();

	CConvertEngine *engine;
	CDecisionHistory *history[ABBREV_HISTORY_NUM];
	const CAT_PRE *preKaku;  /* the phrase before the reading */
	unsigned char preKakari; /* KAKARI_* of that phrase */
	/* The list of the candidates. */
	HTBL *koho;
	int kohoMax;
	int kohoNum;
	unsigned char *text; /* HTBL::textPos */
	int textMax;
	int textSize;
	unsigned char unk_2C[8]; /* nothing uses it */
	/* The arguments of GetAbbrevFirst(). */
	const unsigned char *yomi;
	int yomiLen;
	const unsigned char *romaji;
	int romajiLen;
	int suffixKanaLen;
	unsigned short *suffixMention;
	int suffixMentionLen;
	int bunsetuEnd[DEC_CONNECTION_MAX]; /* of the last word made: where each of its phrases ends */
	int bestNo[ABBREV_HISTORY_NUM]; /* the best phrase of each history, or -1 */
	unsigned long bestValue[ABBREV_HISTORY_NUM];
	/* For each candidate: 0 = its phrases are only held together by a particle, and it was found only once. */
	unsigned char *kohoPoint;
};

#endif
