/*
 * The readings of a block one after the other, in both directions: a walk of the trie that keeps, for each character of
 * the reading, those that can be in its place.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicbclist.h"
#include "memutil.h"

CDicBcList::CDicBcList()
{}

CDicBcList::~CDicBcList()
{}

int CDicBcList::Init(CDicBc &bc, CDicCode &code, int last)
{
	depth = 0;
	node = 1;
	MakeMatrix(bc, code);
	if (last)
		index = dStrLength(list[depth]) - 1;
	else
		index = 0;
	choice[depth] = index;
	return 1;
}

/* Lists the characters that can follow at this depth; returns how many, 0 also if the trie is too large. */
int CDicBcList::MakeMatrix(CDicBc &bc, CDicCode &code)
{
	short i;
	short kosu;
	short next;

	if (bc.nodeMax >= DICBC_NODE_MAX)
		return 0;
	kosu = 0;
	/* The end of a reading comes before any other character. */
	next = code.GetDicCode(DIC_YOMI_END) + bc.node[node][BC_BASE];
	if (bc.node[0][BC_BASE] >= (unsigned short)next && bc.node[next][BC_CHECK] == node
	    && bc.node[next][BC_BASE] < 0) {
		list[depth][kosu] = DIC_YOMI_END;
		kosu++;
	}
	for (i = 0; i < sizeof(list[depth]); i++) {
		if (code.GetDicCode(i) != 0 && i != DIC_YOMI_END) {
			next = code.GetDicCode(i) + bc.node[node][BC_BASE];
			if (bc.node[0][BC_BASE] >= (unsigned short)next && bc.node[next][BC_CHECK] == node
			    && bc.node[next][BC_BASE] != 0) {
				list[depth][kosu] = i;
				kosu++;
			}
		}
	}
	for (i = kosu; i < sizeof(list[depth]); i++)
		list[depth][i] = 0;
	return kosu;
}

/* Takes the next character, at this depth or at the last one before it that has any left; returns 0 at the end. */
int CDicBcList::GoNextStat()
{
	index++;
	choice[depth] = index;
	if (list[depth][index])
		return 1;
	for (;;) {
		if (depth == 0)
			return 0;
		depth--;
		index = choice[depth] + 1;
		if (list[depth][index]) {
			choice[depth] = index;
			node = parent[depth];
			break;
		}
	}
	return 1;
}

int CDicBcList::CutDicYomi(CDicBc &bc, CDicCode &code, int move, unsigned char *yomi, short *no)
{
	short next;

	if (bc.nodeMax >= DICBC_NODE_MAX)
		return 0;
	if (move) {
		if (!GoNextStat())
			return 0;
	}
	for (;;) {
		parent[depth] = node;
		next = code.GetDicCode(list[depth][index]) + bc.node[node][BC_BASE];
		if (bc.nodeMax < (unsigned short)next)
			return 0;
		if (bc.node[next][BC_BASE] < 0) {
			if (no)
				*no = bc.node[next][BC_BASE] * -1;
			MakeNowYomi(yomi);
			return 1;
		} else {
			/* The first of the characters that follow. */
			depth++;
			choice[depth] = 0;
			index = 0;
			node = next;
			if (MakeMatrix(bc, code) <= 0) {
				if (!GoNextStat())
					break;
			}
		}
	}
	return 0;
}

/* Writes the reading of the characters chosen, without the end mark. */
void CDicBcList::MakeNowYomi(unsigned char *yomi)
{
	unsigned char c;
	unsigned long i;

	for (i = 0; i <= depth; i++) {
		c = list[i][choice[i]];
		if (c == DIC_YOMI_END)
			break;
		yomi[i] = c;
	}
	yomi[i] = 0;
}

/* Takes the character before, at this depth or at the last one before it that has any; returns 0 at the start. */
int CDicBcList::GoBeforeStat()
{
	index--;
	if (index >= 0) {
		choice[depth] = index;
		if (list[depth][index])
			return 1;
	}
	for (;;) {
		if (depth == 0)
			return 0;
		depth--;
		index = choice[depth] - 1;
		if (index < 0)
			continue;
		if (list[depth][index]) {
			choice[depth] = index;
			node = parent[depth];
			break;
		}
	}
	return 1;
}

/* The reading before, or the current one if move is 0; no: the number of its record. */
int CDicBcList::CutDicBackYomi(CDicBc &bc, CDicCode &code, int move, unsigned char *yomi, short *no)
{
	short next;

	if (bc.nodeMax >= DICBC_NODE_MAX)
		return 0;
	if (move) {
		if (!GoBeforeStat())
			return 0;
	}
	for (;;) {
		parent[depth] = node;
		next = code.GetDicCode(list[depth][index]) + bc.node[node][BC_BASE];
		if (bc.nodeMax < (unsigned short)next)
			return 0;
		if (bc.node[next][BC_BASE] < 0) {
			if (no)
				*no = bc.node[next][BC_BASE] * -1;
			MakeNowYomi(yomi);
			return 1;
		} else {
			depth++;
			node = next;
			if (MakeMatrix(bc, code) <= 0) {
				if (!GoBeforeStat())
					break;
			} else {
				/* The last of the characters that follow. */
				index = dStrLength(list[depth]) - 1;
				choice[depth] = index;
			}
		}
	}
	return 0;
}
