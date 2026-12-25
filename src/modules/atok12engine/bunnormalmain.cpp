/*
 * CAnalysis: the choice of a word by the field (bunya) of the text, the last one that SepBunyaMain() tries on a phrase:
 * a word of the same reading that has the best field of the text takes the place of one that has none of its fields.
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "bunjosi.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "bunconv.h"
#include "mstrlen.h"

/* Chooses the word of the phrase by the field of the text. Returns BUNRESULT_*. */
int CAnalysis::BunNormalMain()
{
	unsigned char bunyaNo[BUNYA_MAX + 1]; /* the best field, then all those of the text; 0 at the end */
	HTBL2 *bunsetu;
	BUN_INF inf;

	engine->bunConv->use = BUNUSE_NORMAL;
	if (!BunNmlChkDefaultHinsi(engine->bunConv->info[0]))
		return BUNRESULT_NOTHING;
	if (engine->bunConv->info[0]->kind == BUNKIND_FIXED)
		return BUNRESULT_NOTHING;
	m0string(bunyaNo, sizeof(bunyaNo));
	if (!BunNmlGetCurrentBunNo(bunyaNo))
		return BUNRESULT_NOTHING;
	bunsetu = engine->bunConv->info[0]->bunsetu;
	inf.size = bunsetu->bunyaSize;
	copynum((short)inf.size, bunsetu->bunya, inf.bunya);
	if (BunNmlExamDefaultHyoki(&inf, bunyaNo) == 1) {
		bunsetu->bunyaSet = 1;
		return BUNRESULT_DEFAULT;
	}
	if (!BunNmlChkPreBunsetu())
		return BUNRESULT_NG;
	bunyaNo[1] = 0; /* only the best one */
	if (BunNmlDicSeekDefaultStem(engine->bunConv->info[0], bunyaNo) == 1) {
		bunsetu->bunyaSet = 1;
		return BUNRESULT_CHANGED;
	}
	if (BunNmlDicSeekChangedStem(engine->bunConv->info[0], bunyaNo) == 1) {
		bunsetu->bunyaSet = 1;
		return BUNRESULT_CHANGED;
	}
	return BUNRESULT_NOT_FOUND;
}

/* Finds the fields of the text, with the points of the phrases before this one too. Returns 0 if there is none. */
int CAnalysis::BunNmlGetCurrentBunNo(unsigned char *bunyaNo)
{
	short i;
	short n;
	unsigned char point[BUNYA_MAX];
	unsigned char no;
	unsigned char max;

	bunyaNo[0] = engine->bunyaNo;
	copynum(BUNYA_MAX, engine->wideNow, point);
	for (i = 0; i < engine->bunyaCur; i++) {
		for (n = BUNREC_FIRST; n < engine->bunBunsetu[i].bunyaSize; n += BUNREC_SIZE) {
			if (!IS_BUNYA(engine->bunBunsetu[i].bunya[n]))
				continue;
			if (engine->bunBunsetu[i].bunya[n + BUNREC_POINT] & BUNPOINT_NUMERAL)
				continue;
			if (point[engine->bunBunsetu[i].bunya[n] - 1] + engine->bunBunsetu[i].bunya[n + BUNREC_POINT]
			    < POINT_MAX)
				point[engine->bunBunsetu[i].bunya[n] - 1] = point[engine->bunBunsetu[i].bunya[n] - 1]
				    + engine->bunBunsetu[i].bunya[n + BUNREC_POINT];
		}
	}
	no = 0;
	max = 0;
	for (; no < BUNYA_MAX; no++) {
		if (point[no] >= NARROW_FOUND && max < point[no]) {
			bunyaNo[0] = no + 1;
			max = point[no];
		}
	}
	if (bunyaNo[0] == 0)
		return 0;
	copynum(BUNYA_MAX, engine->bunyaList, &bunyaNo[1]);
	return 1;
}

/* Nothing is checked: always 1. */
int CAnalysis::BunNmlChkPreBunsetu()
{
	return 1;
}

/* Whether the word that the phrase has is of one of these fields. */
int CAnalysis::BunNmlExamDefaultHyoki(BUN_INF *inf, unsigned char *bunyaNo)
{
	short n;
	short i;

	if (inf->size < BUNREC_FIRST + 1)
		return 0;
	if (bunyaNo[0] == 0) /* redundant as written */
		return 0;
	for (n = BUNREC_FIRST; n < (short)inf->size; n += BUNREC_SIZE) {
		if (!IS_BUNYA(inf->bunya[n]))
			continue;
		if (inf->bunya[n + BUNREC_POINT] & BUNPOINT_NUMERAL)
			continue;
		for (i = 0; bunyaNo[i] != 0; i++) {
			if (bunyaNo[i] == inf->bunya[n])
				return 1;
		}
	}
	return 0;
}

/* Whether the field can choose a word of this part of speech (hinsi). */
int CAnalysis::BunNmlChkDefaultHinsi(BUN_EACH_INFO *info)
{
	if (info->bunsetu->hinsi[HINPOS_APPINFO] & ANLHIN_NO_BUNYA_2)
		return 0;
	if (info->bunsetu->hinsi[HINPOS_MEISHI] || info->bunsetu->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN)
		return 1;
	if (info->bunsetu->hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI)
	    || info->bunsetu->hinsi[HINPOS_FUKUSHI] & ANLHIN_SETSUZOKUSHI || info->bunsetu->hinsi[HINPOS_DOSHI]
	    || info->bunsetu->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO /* redundant as written */)
		return 0;
	return 1;
}

/* Gives the phrase a word of the dictionaries with one of the fields. Returns 0 if there is none. */
int CAnalysis::BunNmlDicSeekDefaultStem(BUN_EACH_INFO *info, unsigned char *bunyaNo)
{
	short stemKind;

	stemKind = info->stemKind;
	info->stemKind = BUNSTEM_DEFAULT;
	if (!BunDicSearchSetInfo(info, BUNSTEM_DEFAULT)) {
		info->stemKind = stemKind;
		return 0;
	}
	if (BunDicSeekJikoho(info, bunyaNo, BUNSTEM_DEFAULT) == 1) {
		info->jikohoNumDefault = info->jikohoNum;
		info->stemKind = stemKind;
		return 1;
	}
	info->jikohoNumDefault = info->jikohoNum;
	info->stemKind = stemKind;
	return 0;
}

/* The same with the other stem, that has a particle more or less. */
int CAnalysis::BunNmlDicSeekChangedStem(BUN_EACH_INFO *info, unsigned char *bunyaNo)
{
	short stemKind;

	if (engine->bunConv->info[0]->stemKind != BUNSTEM_CHANGED && engine->bunConv->info[0]->stemKind != BUNSTEM_BOTH)
		return 0;
	stemKind = info->stemKind;
	info->stemKind = BUNSTEM_CHANGED;
	if (!BunChkYomi(info)) {
		info->stemKind = stemKind;
		return 0;
	}
	if (!BunDicSearchSetInfo(info, BUNSTEM_CHANGED)) {
		info->stemKind = stemKind;
		return 0;
	}
	if (BunDicSeekJikoho(info, bunyaNo, BUNSTEM_CHANGED) == 1) {
		info->jikohoNumDefault = info->jikohoNum;
		info->stemKind = stemKind;
		return 1;
	}
	info->stemKind = stemKind;
	return 0;
}
