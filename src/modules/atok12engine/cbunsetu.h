/*
 * CBunsetu: the phrases (bunsetu) of the text for the proofreading (kousei): those already decided (kakutei), then
 * those of the conversion, with one numbering. The numbers begin at 0.
 */

#ifndef ATOK12ENGINE_CBUNSETU_H
#define ATOK12ENGINE_CBUNSETU_H

struct HTBL2;
class CConvertEngine;
class CManager;

class CBunsetu {
public:
	CBunsetu(CConvertEngine *engine, CManager *manager);
	CBunsetu(CConvertEngine *engine, CManager *manager, short pos);
	~CBunsetu();

	int IsKakuteiBunsetu(short no) const;
	/* Whether the phrase is not decided, and none of its characters has YOMI_FIXED. */
	int IsReplacable(short no) const;

	/* The phrase that the functions without a number are about. */
	void SetCurrentPos(short no);
	short GetCurrentPos() const;

	/* The lengths of the readings are in characters, those of the written forms (mention) in bytes. */
	HTBL2 *GetWordInfo(short no) const;
	unsigned short GetKanaLen(short no) const;
	unsigned char *GetKanaString(short no) const;
	unsigned char *GetKanaAttribute(short no) const;
	unsigned short GetMentionLen(short no) const;
	unsigned short *GetMentionString(short no) const;

	/* Writes another form in the text; 0 if the phrase is decided or if there is no room. */
	int ReplaceMentionString(const unsigned short *hyoki);
	int ReplaceMentionString(short no, const unsigned short *hyoki);

	short GetTotalWordNum() const { return totalNum; }
	short GetMikakuteiPos() const { return kakuteiNum; }
	short GetActivePos() const { return totalNum - activeNum; }
	HTBL2 *GetWordInfo() const { return wordInfo; }
	unsigned short GetKanaLen() const { return kanaLen; }
	unsigned char *GetKanaString() const { return kanaString; }
	unsigned short GetMentionLen() const { return mentionLen; }
	unsigned short *GetMentionString() const { return mentionString; }

private:
	CConvertEngine *engine;
	CManager *manager;
	short bunsetuNum; /* the phrases of the conversion */
	short activeNum;  /* those of the conversion that can still change, the last ones */
	short kakuteiNum; /* the ones before those of the conversion, already decided */
	short totalNum;
	short currentPos;
	HTBL2 *wordInfo;
	unsigned short kanaLen;
	unsigned char *kanaString;
	unsigned short mentionLen;
	unsigned short *mentionString;
};

#endif
