/*
 * CKouseiCmntData: the data of the proofreading (kousei) that the comments of the dictionaries carry.
 */

#ifndef ATOK12ENGINE_KOUSEICMNTDATA_H
#define ATOK12ENGINE_KOUSEICMNTDATA_H

#include "cmntstring.h"

class CKouseiCmntData {
public:
	CKouseiCmntData(int bunsetuPos, const tagCMNTGET &cmnt);
	virtual ~CKouseiCmntData();
	int getBunsetuPos() const { return bunsetuPos; }
	unsigned short getCmntID() const { return id; }
	CKouseiCmntData *getNextKouseiCmntData() const { return next; }

protected:
	friend class CKouseiCmntDataList;

	short bunsetuPos; /* the phrase (bunsetu) */
	unsigned short id;
	CKouseiCmntData *next;
};

/*
 * A word that is wrong (goyou) after some other one. Each sub string of the comment tells what stands before it, in
 * four parts divided by commas: attached words, digits (0 or not, and the type), reading, written form.
 */
class CGoyouCmntData : public CKouseiCmntData {
public:
	CGoyouCmntData(int bunsetuPos, const tagCMNTGET &cmnt);
	virtual ~CGoyouCmntData();
	const unsigned short *getComment() const { return comment; }
	int getMatchDataNum() const { return matchDataNum; }
	/* GOYOU_MATCH_* */
	int getMatchType(int n) const { return match[n].type; }
	const unsigned char *getMatchFuzo(int n) const { return match[n].fuzo; }
	const unsigned char *getMatchYomi(int n) const { return match[n].yomi; }
	const unsigned short *getMatchHyoki(int n) const { return match[n].hyoki; }
	/* There can be a modifier (renyou syusyoku) between the two words. */
	int IsRenyoSyusyokuOK(int n) const { return match[n].renyoSyusyokuOK; }

private:
	unsigned short *comment;
	int matchDataNum;
	struct {
		unsigned char *fuzo;
		unsigned char *yomi;
		unsigned short *hyoki;
		int type;
		int renyoSyusyokuOK;
	} match[CMNT_KOSU_MAX];
};

/* A word with a wrong, not standard or old use of kana; trueYomi is the right one. */
class CKanaCmntData : public CKouseiCmntData {
public:
	CKanaCmntData(int bunsetuPos, const tagCMNTGET &cmnt);
	virtual ~CKanaCmntData();
	const unsigned short *getTrueYomi() const { return trueYomi; }

private:
	unsigned short *trueYomi;
};

/* A list in the order of the phrases, with a current item. */
class CKouseiCmntDataList {
public:
	CKouseiCmntDataList();
	~CKouseiCmntDataList();
	void init();
	/* These three return the new current item, 0 after the last. */
	CKouseiCmntData *first();
	CKouseiCmntData *next();
	CKouseiCmntData *remove();
	void append(CKouseiCmntData *data);
	void appendFirst(CKouseiCmntData *data);
	void appendAt(int pos, const tagCMNTGET &cmnt);
	/* The first n phrases go away. */
	void moveLeft(int n);
	void clearAt(int pos);
	/* The data of one phrase. */
	CKouseiCmntData *getFirst(int pos);
	CKouseiCmntData *getNext(int pos);

private:
	CKouseiCmntData *head;
	CKouseiCmntData *prev;
	CKouseiCmntData *cur;
};

#endif
