/*
 * CCmntManager: the comments on the phrases (bunsetu) of the conversion, strings and data of the proofreading (kousei).
 */

#ifndef ATOK12ENGINE_CMNTMANAGER_H
#define ATOK12ENGINE_CMNTMANAGER_H

#include "cmntstring.h"
#include "kouseicmntdata.h"

class CCmntManager : public CCmntString {
public:
	CCmntManager(CConvertEngine *engine, CAnalysis *analysis, CAtokDic *dic);
	~CCmntManager();
	void initCmnt(short no);
	int updateAllCmnt();
	/* str: a comment that the caller has already. */
	int updateCmnt(short no, const unsigned short *str);
	void moveCmntLeft(short n);
	virtual int SetCmntInfo(short no, const tagCMNTGET *cmnt, int substWord, int *found);
	virtual void clearWordCmntStr(short no);
	CKouseiCmntData *getKouseiCmntFirstAt(short no);
	CKouseiCmntData *getKouseiCmntNextAt(short no);
	/* Whether there is data of the proofreading among the comments of the phrase or of its candidates (jikoho). */
	void setKouseiCmntInJikohoFlagAt(short no) { kouseiCmntInJikoho[no] = 1; }
	int getKouseiCmntInJikohoFlagAt(short no) const { return kouseiCmntInJikoho[no]; }

private:
	unsigned char kouseiCmntInJikoho[BUNSETU_MAX];
	CKouseiCmntDataList kouseiCmnt;
};

#endif
