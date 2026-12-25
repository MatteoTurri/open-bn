/*
 * CDicBcList: goes through the readings of a CDicBc in the order of their characters, forward or backward.
 */

#ifndef ATOK12ENGINE_DICBCLIST_H
#define ATOK12ENGINE_DICBCLIST_H

#include "dicbc.h"
#include "diccode.h"

class CDicBcList {
public:
	CDicBcList();
	~CDicBcList();
	/* last: starts from the last reading. */
	int Init(CDicBc &bc, CDicCode &code, int last);
	int MakeMatrix(CDicBc &bc, CDicCode &code);
	int GoNextStat();
	/* The next reading, or the current one if move is 0; no: the number of its record. */
	int CutDicYomi(CDicBc &bc, CDicCode &code, int move, unsigned char *yomi, short *no);
	void MakeNowYomi(unsigned char *yomi);
	int GoBeforeStat();
	int CutDicBackYomi(CDicBc &bc, CDicCode &code, int move, unsigned char *yomi, short *no);

private:
	/* For each character of the reading: those that can take its place, the chosen one, its parent node. */
	unsigned char list[33][DICBC_CHAR_KOSU];
	unsigned char choice[256];
	unsigned short parent[256];
	unsigned long depth;
	short node;
	short index;
};

#endif
