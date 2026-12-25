/*
 * CDecisionBunsetu: a phrase (bunsetu) of the history of decisions: its reading (yomi), written form (hyoki) and
 * part of speech (hinsi). It is made of an independent word (gokan) and of the words attached to it (fuzokugo).
 */

#ifndef ATOK12ENGINE_CDECISIONBUNSETU_H
#define ATOK12ENGINE_CDECISIONBUNSETU_H

#include "kana.h"

struct HTBL2;

#define DECBUNSETU_HYOKI_MAX 100
#define HINSI_SIZE 16

#define IS_UPPER(c) ((c) >= 'A' && (c) <= 'Z')
#define IS_LOWER(c) ((c) >= 'a' && (c) <= 'z')
#define IS_DIGIT(c) ((c) >= '0' && (c) <= '9')
#define TO_UPPER(c) (IS_LOWER(c) ? (c) - ('a' - 'A') : (c))

/* A full stop (kuten) or a comma (touten), Japanese or not: as IS_KUTOUTEN() of kana.h. */
#define IS_KUTOTEN(c) ((c) == KANA_KUTEN || (c) == '.' || (c) == KANA_TOUTEN || (c) == ',')
#define IS_OPEN_KAKKO(c) ((c) == '(' || (c) == '{' || (c) == '[' || (c) == KANA_KAGI_OPEN)
#define IS_CLOSE_KAKKO(c) ((c) == ')' || (c) == '}' || (c) == ']' || (c) == KANA_KAGI_CLOSE)

/* The status of a comparison: GetLastCmpStatus() */
#define DECBUNSETU_DIFFERENT -1
#define DECBUNSETU_EQUAL 0
#define DECBUNSETU_BEGINS 1 /* the phrase is longer than what was given */

class CDecisionBunsetu {
public:
	CDecisionBunsetu();
	CDecisionBunsetu(int no, int kind, const unsigned char *rec);
	virtual ~CDecisionBunsetu();

	/*
	 * `last`: leave out the punctuation at the end or, if the word is not only a verb or an adjective, all that is
	 * attached to it.
	 */
	int GetKanaLen(int last) const;
	const unsigned char *GetKanaString() const;
	void GetKanaString(unsigned char *dst) const;
	int GetFuzoLen() const;
	int GetLastFuzoLen() const;
	int GetKatuGobiLen(int last) const;
	int GetGokanLen() const;
	int GetMentionLen(int last);
	const unsigned short *GetMentionString();
	void GetMentionString(unsigned short *dst);
	int GetGokanMentionLen() const;
	const unsigned short *GetGokanMentionString();
	void GetGokanMentionString(unsigned short *dst);
	unsigned char GetKugiriInfo() const;
	void GetHinsi(unsigned char *hinsi) const;
	unsigned long GetHyokiNo() const;
	unsigned char GetKakariByJidura(int last) const;
	unsigned char GetRoute() const;
	int IsJosi(const unsigned char *hinsi) const;
	int IsValidData();
	void GetWordInfo(HTBL2 *info, int last) const;
	int CmpWithYomi(const unsigned char *yomi, int len, int flags);
	int CmpWithRomaji(const unsigned char *romaji, int len, int flags);
	int cmpRomajiWithHyoki(unsigned char c, unsigned short hyoki);
	int CmpWithHyoki(const unsigned short *hyoki, int len, int flags);
	int CmpWithYomiHyoki(const unsigned char *yomi, int yomiLen, const unsigned short *hyoki, int hyokiLen,
	    int flags);
	int GetLastCmpStatus();
	void setBunsetuData(int no, int kind, const unsigned char *rec);

	int GetLastKanaLen() const { return GetKanaLen(1); }
	int GetLastMentionLen() { return GetMentionLen(1); }
	void GetLastWordInfo(HTBL2 *info) const { GetWordInfo(info, 1); }
	int GetLastKakariByJidura() const { return GetKakariByJidura(1); }

	static void SetCaseFold(int on) { m_bCaseFold = on; }
	static int GetCaseFold() { return m_bCaseFold; }
	static void SetRomajiYure(int on) { m_bRomajiYure = on; }
	static int GetRomajiYure() { return m_bRomajiYure; }
	static void SetDakutenYure(int on) { m_bDakutenYure = on; }
	static int GetDakutenYure() { return m_bDakutenYure; }
	static void SetSupportDirect(int on) { m_bSupportDirect = on; }
	static int GetSupportDirect() { return m_bSupportDirect; }

private:
	const unsigned char *getYomiPtr() const { return rec + 7; } /* DEC_REC_YOMI */
	const unsigned char *getHyokiPtr() const { return rec + (rec[0] + 7); }
	const unsigned char *getHinsiPtr() const { return rec + (rec[0] + 7) + rec[1] * 2; }

	int no;                   /* 0 = the latest */
	const unsigned char *rec; /* the record, see tag_DecData */
	unsigned short *mention;  /* copy of the written form, made on request */
	int mentionLen;
	int cmpStatus;
	int kind;

	/*
	 * Upper and lower case are the same, and so are the readings that vary (yure) in romaji and in voicing. Nothing
	 * reads m_bRomajiYure and m_bSupportDirect.
	 */
	static int m_bCaseFold;
	static int m_bRomajiYure;
	static int m_bDakutenYure;
	static int m_bSupportDirect;
};

#endif
