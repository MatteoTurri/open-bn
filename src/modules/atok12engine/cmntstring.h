/*
 * CCmntString: the strings of the comments on the phrases (bunsetu) of the conversion.
 */

#ifndef ATOK12ENGINE_CMNTSTRING_H
#define ATOK12ENGINE_CMNTSTRING_H

#include "cconvertengine.h"
#include "constcmnt.h"
#include "constatok.h"
#include "cmntbuf.h"

class CAnalysis;
class CAtokDic;

class CCmntString {
public:
	CCmntString(CConvertEngine *engine, CAnalysis *analysis, CAtokDic *dic);
	~CCmntString();
	/* Clears the comments from the phrase `no` on. */
	void initCmnt(short no);
	/* Looks in the dictionaries for the comments of all the phrases or of one; returns whether there is one. */
	int updateAllCmnt();
	int updateCmnt(short no);
	/* The comments of a phrase: those of the proofreading (kousei) come first, then those of the word. */
	const unsigned short *getCmntStr(short no) const;
	const unsigned short *getWordCmntStr(short no) const;
	const unsigned short *getKouseiCmntStr(short no) const;
	short getCmntStrLen(short no) const;
	short getWordCmntStrLen(short no) const;
	short getKouseiCmntStrLen(short no) const;
	/* The first n phrases go away. */
	void moveCmntLeft(short n);
	/* Returns 0 if there is no room. */
	int setWordCmntStr(short no, const unsigned short *str);
	int setKouseiCmntStr(short no, const unsigned short *str);
	int addWordCmntStr(short no, const unsigned short *str);
	int addKouseiCmntStr(short no, const unsigned short *str);
	virtual void clearWordCmntStr(short no);
	void clearKouseiCmntStr(short no);
	/* Whether the word of the phrase has a comment, or has taken the place of one that had it. */
	int isCmntWord(short no) const { return engine->bunsetu[no].hyokiNo & HYOKINO_CMNT; }
	int isSubstWord(short no) const { return engine->bunsetu[no].hyokiNo & HYOKINO_SUBST; }
	const unsigned short *getCmntStrBuf() const { return strBuf; }
	const short *getCmntStopTbl() const { return stopTbl; }
	/* substed: the word has been replaced; withSubst: with the sub strings. */
	int MakeCmntStr(const tagCMNTGET &cmnt, unsigned short *dst, int substed, int withSubst);

protected:
	/* Makes room for n characters at pos, which is in the phrase `no`; returns how many there are. */
	short insertCmntBuf(short no, short pos, short n);
	short deleteCmntBuf(short no, short pos, short n);
	int SearchAllCmntAt(short no, int anyHinsi);
	/*
	 * Gives the comment to the phrase `no`; substWord: its word can be replaced; found: 1 if there is a string.
	 * Returns 0 to stop the search.
	 */
	virtual int SetCmntInfo(short no, const tagCMNTGET *cmnt, int substWord, int *found);
	void MakeSubstStr(const tagCMNTGET &cmnt, unsigned short *dst);
	int SetAutoSubstWord(short no, const tagCMNTGET *cmnt, unsigned short *dst);
	int SubstituteGokanString(short no, const unsigned short *str);
	const unsigned short *getSystemCmntStr(const tagCMNTGET &cmnt);

	CConvertEngine *engine;
	CAnalysis *analysis;
	CAtokDic *dic;
	/* The comments of all the phrases one after the other. */
	unsigned short strBuf[CMNT_BUF_LEN];
	/* Where those of each phrase begin; the last one has its end too. */
	short stopTbl[BUNSETU_MAX + 1];
	short kouseiLen[BUNSETU_MAX];
	int single; /* the last update was of one phrase */
	int withSubst;
};

#endif
