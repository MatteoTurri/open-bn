/*
 * CRingBunsetuBuf: the last phrases before a pointing word, among which CSiji looks for its antecedent (senkousi). When
 * it is full the oldest ones go away. The strings of the phrases are in rings too, CRingUCharBuf.
 */

#ifndef ATOK12ENGINE_RINGBUNSETU_H
#define ATOK12ENGINE_RINGBUNSETU_H

#include "bunsetudata.h"
#include "puchar.h"
#include "ringshort.h"

class CAnalysis;
class CConvertEngine;

/* The same as RING_YOMI_SIZE and RING_BUNSETU_SIZE of constsiji.h. */
#define RINGUCHAR_SIZE 500
#define RINGBUNSETU_SIZE 40

/* Every string is in one piece: one that does not fit before the end of the buffer is put at its beginning. */
class CRingUCharBuf {
public:
	CRingUCharBuf();
	/* Whether there is room for len characters. */
	int CheckTail(short len);
	/* Returns where the string is now, or 0. */
	unsigned char *AddTail(const CPUChar &str);
	void SetHead(const unsigned char *p) { head = p - buf; }
	void SetTail(const unsigned char *p) { tail = p - buf; }

private:
	unsigned char buf[RINGUCHAR_SIZE];
	short size;
	short head;
	short tail;
};

class CRingBunsetuBuf {
public:
	CRingBunsetuBuf(const CConvertEngine *engine, CAnalysis *analysis);
	void Set(const CBunsetuData &src);
	int AddTail(const CBunsetuData &src);
	int DelHead();
	/* Whether the phrase is one of those in the ring. */
	int CheckCategory(const CRingShort &no);
	/* Adds the phrases from `start` to `end` - 1 of those that are already decided. */
	void AddKAI(short start, short end);
	/* The same for those that are decided now, which end a sentence. */
	void AddDEC(short start, short end);
	void SaveState();
	int UndoState();
	CBunsetuData *GetPBD(const CRingShort &no);
	/* How many sentences there are after the one of the phrase. */
	short GetBunCount(const CRingShort &no);
	/* The first phrase of the sentence that has the phrase before `no`. */
	CRingShort GetBunTou(const CRingShort &no);
	/* Whether the phrase ends a sentence or is before a bracket (taigen-dome = ending with a noun). */
	int IsTaigenDome(const CRingShort &no);
	int GetSenkousiPoint(const CRingShort &no);
	short *SetSenkousiOrder(const CRingShort &start, const CRingShort &end, short pointMin);
	int CheckPreKakuFlg();
	int Normalize();
	void IncBunNum() { bunNum += 1; }
	CRingShort GetTail() const { return tail; }
	int IsEmpty() { return tail == head; }

private:
	const CConvertEngine *engine;
	CAnalysis *analysis;
	CBunsetuData data[RINGBUNSETU_SIZE];
	CRingUCharBuf yomiBuf;
	CRingUCharBuf attrBuf;
	CRingUCharBuf hyokiBuf;
	CRingShort head;
	CRingShort tail; /* the phrase after the last one */
	CRingShort bunNum; /* the number of the sentence that is being read */
	/* The state before the phrases that can still change: SaveState(). */
	int saved;
	CRingShort savedTail;
	CRingShort savedBunNum;
	short order[RINGBUNSETU_SIZE]; /* SetSenkousiOrder(): the phrases from `start`, the best one first, then -1 */
};

#endif
