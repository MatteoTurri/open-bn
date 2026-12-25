/*
 * CDecision: walks the records of the history of decisions (the phrases that the user confirmed).
 */

#ifndef ATOK12ENGINE_CDECISION_H
#define ATOK12ENGINE_CDECISION_H

#define DECDATA_VERSION 1
#define DECDATA_RING 0x01 /* tag_DecData::flags: the buffer is full and wraps around */
#define DECDATA_BUF_MAX 0x2000

/* The bytes of a record beside its reading and its written form */
#define DECREC_FIXED_SIZE 15
#define DECREC_HINSI_SIZE 6 /* the bytes from HINPOS_KOYU on of the part of speech */

/*
 * The history, in a buffer of the client. A record is: the lengths of the reading, of the written form and of the
 * inflected ending, those of the reading and of the written form of the word alone, DEC_KUGIRI_*, a byte that nothing
 * reads, the reading, the written form in UCS-2, DECREC_HINSI_SIZE bytes for the part of speech, the size of the whole
 * record. The characters and the size are in big-endian order. Nothing reads the unk_ fields.
 */
struct tag_DecData {
	/* 0x00 */ unsigned long version; /* DECDATA_VERSION */
	/* 0x04 */ unsigned long unk_4;
	/* 0x08 */ unsigned long unk_8;
	/* 0x0C */ unsigned long size; /* of what can be used of buf */
	/* 0x10 */ unsigned long end; /* where the last record ends; 0 = no records */
	/* 0x14 */ unsigned long flags; /* DECDATA_RING */
	/* 0x18 */ unsigned char buf[DECDATA_BUF_MAX];
};

/* cmd of CDecision::SetCurrentPosition() */
#define DECISION_LAST 0
#define DECISION_PREVIOUS 1
#define DECISION_NEXT 2

class CDecision {
public:
	CDecision();
	~CDecision();
	int Init(tag_DecData *data);
	int SetCurrentPosition(unsigned long cmd);
	int PositionCheck(unsigned long from, unsigned long to);
	unsigned long NextPos();
	unsigned long PreviousPos();

protected:
	tag_DecData *data;
	unsigned long pos; /* where the current record ends */
};

#endif
