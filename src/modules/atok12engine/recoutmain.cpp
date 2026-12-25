/*
 * CAnalysis: the corrections of the reading (recovery) that the user takes back. If "kyuuu" became "kyuu" and the user
 * types "kyuuu" again, this is remembered in the user dictionary and the correction is not made any more; if later the
 * user types "kyuu" there, it is forgotten. Both are seen when the reading is examined the next time: SepRecover() has
 * kept the last corrections in recInf, and in recUndo the last one that it has not made.
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "canalysis.h"
#include "kana.h"
#include "mstrlen.h"

#define RECOUT_YOMI_SIZE 64

/* Remembers each correction of recInf whose characters, as they were typed, are in the new reading again. */
void CAnalysis::RecOutMain()
{
	unsigned char buf[RECOUT_YOMI_SIZE];
	short no;
	short frontLen;
	register short i;
	register short len;

	for (i = 0; i < recNum; i++) {
		len = 0;
		no = recInf[i].out.no;
		if (recInf[i].out.part[RECPART_PREV][0])
			buf[len++] = recInf[i].out.part[RECPART_PREV][0];
		if (recInf[i].out.part[RECPART_PREV][1])
			buf[len++] = recInf[i].out.part[RECPART_PREV][1];
		frontLen = len;
		switch (recInf[i].out.kind) {
		case RECCHG_CHG:
			len += mstrcpy(&buf[len], ChgTbl[no].yomi);
			break;
		case RECCHG_CUT:
			len += mstrcpy(&buf[len], CutTbl[no]);
			break;
		case RECCHG_ADD:
			len += mstrcpy(&buf[len], AddTbl[no]);
			break;
		case RECCHG_KANA:
			switch (no) {
			case RECKANANO_HANDAKUTEN:
				buf[len++] = KANA_HANDAKUTEN;
				break;
			case RECKANANO_DAKUTEN:
				buf[len++] = KANA_DAKUTEN;
				break;
			case RECKANANO_WA:
				buf[len++] = KANA_WA;
				break;
			case RECKANANO_TU:
				buf[len++] = KANA_TU;
				break;
			default:
				break;
			}
			break;
		case RECCHG_EIJI:
			break;
		default:
			break;
		}
		if (recInf[i].out.part[RECPART_NEXT][0])
			buf[len++] = recInf[i].out.part[RECPART_NEXT][0];
		if (recInf[i].out.part[RECPART_NEXT][1])
			buf[len++] = recInf[i].out.part[RECPART_NEXT][1];
		buf[len] = 0;
		/* If they are not there, with the character before them as another correction has made it. */
		if (RecOutYomiChk(buf, i) == 1) {
			RecOutSet(i);
		} else if (recInf[i].newPrev) {
			if (frontLen == 2)
				copynum(len - 1, &buf[2], &buf[1]);
			buf[0] = recInf[i].newPrev;
			if (RecOutYomiChk(buf, i) == 1) {
				recInf[i].out.part[RECPART_PREV][0] = 0;
				recInf[i].out.part[RECPART_PREV][1] = recInf[i].newPrev;
				RecOutSet(i);
			}
		}
	}
}

void CAnalysis::RecOutSet(short no)
{
	int ret;

	ret = SetRecCancel(&recInf[no].out); /* redundant as written: nothing reads ret */
}

/* Whether str is in the reading. For a missing "u" at the end, not if the user has typed it now. */
int CAnalysis::RecOutYomiChk(unsigned char *str, short no)
{
	short len;
	register short i;

	len = mstrlen(str);
	for (i = 0; i <= engine->yomiLen - len; i++) {
		if (engine->yomi[i] != *str)
			continue;
		if (ystrcmp(str, &engine->yomi[i]) >= 0) {
			if (recInf[no].out.kind == RECCHG_ADD && !recInf[no].out.part[RECPART_NEXT][0]
			    && !recInf[no].out.part[RECPART_NEXT][1] && i < engine->yomiLen - len
			    && engine->yomi[i + len] == KANA_U)
				continue;
			return 1;
		}
	}
	return 0;
}

/* Returns 0 if the user took back the correction that is being tried; then it is kept in recUndo. */
int CAnalysis::RecOutSearch()
{
	if (GetRecCancel(&recInf[recNum].out)) {
		RecOutRevivalSet(recNum);
		return 0;
	} else {
		return 1;
	}
}

/* Forgets that the correction of recUndo was taken back, if what it would have given is in the new reading. */
void CAnalysis::RecOutRevivalMain()
{
	unsigned char buf[RECOUT_YOMI_SIZE];
	short no;
	short frontLen;
	unsigned char *front;
	unsigned char *back;
	register short len;

	len = 0;
	no = recUndo.out.no;
	if (recUndo.out.kind == RECCHG_EIJI) {
		front = recUndo.out.part[RECPART_NEW_PREV];
		back = recUndo.out.part[RECPART_NEW_NEXT];
	} else {
		front = recUndo.out.part[RECPART_PREV];
		back = recUndo.out.part[RECPART_NEXT];
	}
	if (front[0])
		buf[len++] = front[0];
	if (front[1])
		buf[len++] = front[1];
	frontLen = len;
	switch (recUndo.out.kind) {
	case RECCHG_CHG:
		len += mstrcpy(&buf[len], ChgTbl[no].newYomi);
		break;
	case RECCHG_CUT:
		len += mstrcpy(&buf[len], CutTbl[no]);
		buf[len - 1] = 0; /* redundant as written */
		len--;
		break;
	case RECCHG_ADD:
		len += mstrcpy(&buf[len], AddTbl[no]);
		buf[len++] = KANA_U;
		buf[len] = 0; /* redundant as written */
		break;
	case RECCHG_KANA:
		switch (no) {
		case RECKANANO_HANDAKUTEN:
			buf[len++] = KANA_DAKUTEN;
			break;
		case RECKANANO_DAKUTEN:
			buf[len++] = KANA_HANDAKUTEN;
			break;
		case RECKANANO_WA:
			buf[len++] = KANA_WO;
			break;
		case RECKANANO_TU:
			buf[len++] = KANA_SMALL_TU;
			break;
		default:
			break;
		}
		break;
	case RECCHG_EIJI:
		break;
	default:
		break;
	}
	if (back[0])
		buf[len++] = back[0];
	if (back[1])
		buf[len++] = back[1];
	buf[len] = 0;
	if (RecOutRevivalYomiChk(buf) == 1) {
		RecOutRevivalSearch();
	} else if (recUndo.newPrev) {
		if (frontLen == 2)
			copynum(len - 1, &buf[2], &buf[1]);
		buf[0] = recUndo.newPrev;
		if (RecOutRevivalYomiChk(buf) == 1) {
			/* NOTE: bug: the record has the old RECPART_PREV: with this one it is not forgotten. */
			recUndo.out.part[RECPART_PREV][0] = 0;
			recUndo.out.part[RECPART_PREV][1] = recUndo.newPrev;
			RecOutRevivalSearch();
		}
	}
}

/* Whether str is in the reading. For a kana too much at the end, not if it is still there. */
int CAnalysis::RecOutRevivalYomiChk(unsigned char *str)
{
	short len;
	register short i;

	len = mstrlen(str);
	for (i = 0; i <= engine->yomiLen - len; i++) {
		if (engine->yomi[i] != *str)
			continue;
		if (ystrcmp(str, &engine->yomi[i]) >= 0) {
			/* NOTE: bug: KANA_U must be the last kana of the entry of CutTbl, that can be another one. */
			if (recUndo.out.kind == RECCHG_CUT && !recUndo.out.part[RECPART_NEXT][0]
			    && !recUndo.out.part[RECPART_NEXT][1] && i < engine->yomiLen - len
			    && engine->yomi[i + len] == KANA_U)
				continue;
			return 1;
		}
	}
	return 0;
}

void CAnalysis::RecOutRevivalSearch()
{
	ReviveRecCancel(&recUndo.out);
}

void CAnalysis::RecOutRevivalSet(short no)
{
	copynum(sizeof(REC_INF), &recInf[no], &recUndo);
	recUndone = 1;
}
