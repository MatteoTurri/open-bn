/*
 * CDecisionHistory: searches the history of decisions, and counts how many of its phrases go together.
 * A phrase is identified by its number: 0 is the latest, and the number grows going back.
 */

#ifndef ATOK12ENGINE_CDECISIONHISTORY_H
#define ATOK12ENGINE_CDECISIONHISTORY_H

#include "cdecision.h"

class CDecisionBunsetu;

/* CDecisionHistory::ChkConnection...(), if the phrases go together */
#define CONNECTION_JOSI 1 /* there is a particle (josi) among them, and it is not "no" */
#define CONNECTION_YES 2

class CDecisionHistory : public CDecision {
public:
	/* The history works on a copy of src. *ok is set to 0 if it cannot be made. */
	CDecisionHistory(tag_DecData *src, int kind, int *ok);
	virtual ~CDecisionHistory();

	CDecisionBunsetu *GetDecisionBunsetu(int no);

private:
	int initBunsetuPos();

public:
	int GetDecisionBunsetu(int no, CDecisionBunsetu *bunsetu);

	/* Returns the number of the first phrase that matches, from `start` back, or -1. flags are DEC_CMP_*. */
	int SearchByYomiRomaji(const unsigned char *yomi, int yomiLen, const unsigned char *romaji, int romajiLen,
	    int start, int flags);
	int SearchByHyoki(const unsigned short *hyoki, int len, int start, int flags);
	int SearchByYomiHyoki(const unsigned char *yomi, int yomiLen, const unsigned short *hyoki, int hyokiLen,
	    int start, int flags);
	int GetLastSearchStatus();

	/*
	 * Whether the num phrases that begin with the phrase `no` go together, towards the latest one (forward) or
	 * towards the oldest one (backward): CONNECTION_*, or 0. The other two return how many of them do.
	 */
	int ChkConnectionForward(int no, int num);
	int GetForwardConnectionLen(int no, int all);
	int ChkConnectionBackward(int no, int num);
	int GetBackwardConnectionLen(int no, int all);

	int SearchByYomi(const unsigned char *yomi, int len, int start, int flags)
	{
		return SearchByYomiRomaji(yomi, len, 0, 0, start, flags);
	}
	int IsLastConnection() const { return lastConnection; }
	static void SetSupportDirect(int on) { m_bSupportDirect = on; }
	static int GetSupportDirect() { return m_bSupportDirect; }

private:
	int isValidBunsetuPos() const { return bunsetuNo >= 0; }
	const unsigned char *getBunsetuDataPtr() const
	{
		const int size = (unsigned short)(data->buf[pos - 1] | ((unsigned short)data->buf[pos - 2] << 8));

		return data->buf + (pos - size);
	}

	tag_DecData *copy;
	int kind;
	int bunsetuNo; /* number of the current record, or -1 */
	int searchStatus;
	int lastConnection; /* no point in trying with more phrases */

	static int m_bSupportDirect;
};

#endif
