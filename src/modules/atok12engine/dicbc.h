/*
 * CDicBc: the readings (yomi) of a block, as a trie in a double array.
 *
 * Each node is a pair of shorts. The child of node n for a character is node[n][BC_BASE] + its code, and it exists
 * if its BC_CHECK is n. A reading ends with the character 0xFD, whose node has as its base the number of the record in
 * CDicBtLink, negative. Node 1 is the root; node 0 holds the last node in use and the number of records.
 */

#ifndef ATOK12ENGINE_DICBC_H
#define ATOK12ENGINE_DICBC_H

#include "dicdata.h"

class CDicCode;

const int DICBC_CHAR_KOSU = 0x100;
const short DICBC_NODE_SIZE = 4;
/* The nodes of a block, and how many may be in use before an insertion. */
const short DICBC_NODE_MAX = 0x800;
const short DICBC_NODE_LIMIT = 0x700;

enum {
	BC_BASE,
	BC_CHECK
};

/* Why Insert() fails: there is no free base for a node, or the block is full. */
enum {
	BC_ERR_NO_BASE = 12,
	BC_ERR_FULL = 14
};

class CDicBc : public CDicData {
	friend class CDicBcList;

public:
	CDicBc();
	virtual ~CDicBc();
	virtual int Read(CAtokFile &file, unsigned long pos, unsigned long len);
	virtual int Write(CAtokFile &file, unsigned long pos, unsigned long len);
	virtual int Init();
	virtual int Init(unsigned short len);
	virtual unsigned short GetBcSize();
	virtual unsigned char *GetData(unsigned long len);
	virtual void SetData(unsigned long len);
	/* no: minus the number of the record if the reading exists, its new node if not, an error code on failure. */
	virtual int Insert(const unsigned char *yomi, CDicCode &code, short *no);
	virtual void WriteBase(short n, short base);
	virtual void InsertEnd(unsigned short recordKosu);
	virtual int InsertString(CDicCode &code, short cur, short next, const unsigned char *str, short *no);
	virtual void MaxNodeCheck(short n);
	virtual int BcInsert(CDicCode &code, short cur, short other, unsigned char c);
	/* The characters that have a child of node n; returns how many. */
	virtual short SetList(CDicCode &code, short n, unsigned char *list);
	/* Moves the children of a node, up to the character `c`, to a free base; returns the place of cur after it. */
	virtual int ModifyNode(CDicCode &code, short cur, short target, unsigned char c, unsigned char *list);
	/* A base with room for the children in list, 0 if none. */
	virtual int NodeChgCheck(CDicCode &code, unsigned char *list);
	virtual void WriteCheck(short n, short check);
	/* no: the number of the record; if there is none, 2 when the reading is the start of others, or 0. */
	virtual int Search(const unsigned char *yomi, CDicCode &code, short *no);

private:
	short (*node)[2];
	unsigned short nodeMax;
};

#endif
