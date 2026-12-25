/*
 * CAnalysis: the search of a word for a part of the reading, and the calls to the dictionaries (CAtokDic) for all that
 * is read, registered or learnt. A search that fails has a message for the user; the learning leaves it to its caller.
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "constcmnt.h"
#include "atokerror.h"
#include "autoappend.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "cmanager.h"
#include "dicget.h"
#include "dicproperty.h"
#include "hinsianl.h"
#include "imiget.h"
#include "mstrlen.h"

/*
 * Looks for the reading findYomi, as dicGetCall says:
 *   DICCALL_HINSI: when the reading is divided, all the parts of speech that its words have, in dicHinsi;
 *   DICCALL_TANGO, DICCALL_HYOKI, DICCALL_REPLACE: the word for a phrase, with the parts of speech of findHinsiMask;
 *   DICCALL_BUN_FIRST, DICCALL_BUN_NEXT: the words one by one, whatever their parts of speech;
 *   DICCALL_KAKARI: the parts of speech of the word that was used last, in findHinsi (CAnalysis::GKakariMain()).
 * The word goes to findHyoki, findHyokiNo, findHinsi, findImi, findBunya and findTime. It can come from the
 * dictionaries or from the words of the session, that the engine has registered by itself (GetAuto...).
 * Returns 1 = there is a word, 0 = only longer readings begin so (DICCALL_HINSI), -1 = there is none, or an error.
 */
short CAnalysis::DicGet()
{
	short result;
	/* The word of the dictionaries, and the one of those that the engine registers by itself (auto). */
	tagDICGET get;
	tagDICGET autoGet;
	tagIMIGET imi;
	tagIMIGET autoImi;
	unsigned short autoHyoki[DIC_HYOKI_SIZE];
	IMI_INF autoImiInf;
	unsigned char autoHinsi[HINSI_ANL_SIZE];
	unsigned char hinsi[HINSI_ANL_SIZE];
	unsigned char mask[HINSI_ANL_SIZE];
	unsigned short i;
	int found;
	int autoFound;
	short j;

	get.yomi = findYomi;
	switch (dicGetCall) {
	case DICCALL_HINSI:
		m0string(dicHinsi, HINSI_WORD_SIZE);
		get.hinsi = hinsi;
		if (!GetHinsi(&get))
			return -1;
		if (get.found == 1) {
			for (i = HINPOS_KOYU; i < HINSI_WORD_SIZE; i++)
				dicHinsi[i] |= hinsi[i];
			dicHinsi[HINPOS_APPINFO] = hinsi[HINPOS_APPINFO];
			tangokan = get.tangokan;
			result = 1;
		} else {
			result = get.found == 2 ? 0 : -1;
		}
		if (!GetAutoHinsi(&get))
			return -1;
		if (get.found == 1) {
			for (i = HINPOS_KOYU; i < HINSI_WORD_SIZE; i++)
				dicHinsi[i] |= hinsi[i];
			dicHinsi[HINPOS_APPINFO] &= hinsi[HINPOS_APPINFO];
			tangokan = get.tangokan;
			result = 1;
		} else if (result == -1) {
			result = get.found == 2 ? 0 : -1;
		}
		if (engine->henkanMode == HENKANMODE_FUKUGO
		    && hinsi[HINPOS_MEISHI] & (ANLHIN_MEISHI | ANLHIN_MEISHI_SAHEN))
			tangokan = 0;
		break;
	case DICCALL_TANGO:
	case DICCALL_HYOKI:
	case DICCALL_REPLACE:
		result = -1;
		if (engine->henkanMode == HENKANMODE_FUKUGO) {
			/* First only the proper nouns that a compound word can have. */
			m0string(mask, HINSI_ANL_SIZE);
			mask[HINPOS_KOYU] = findHinsiMask[HINPOS_KOYU];
			if (engine->fukugoKind == FUKUGO_JINMEI)
				mask[HINPOS_KOYU] &= ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA;
			else if (engine->fukugoKind == FUKUGO_CHIMEI)
				mask[HINPOS_KOYU] &= ANLHIN_KOYU_CHIMEI;
			else
				mask[HINPOS_KOYU] &= ANLHIN_KOYU_MASK;
			if (mask[HINPOS_KOYU] & ANLHIN_KOYU_MASK) {
				get.kakari = mask;
				get.hinsi = hinsi;
				get.hyoki = findHyoki;
				imi.imi = findImi.imi;
				imi.imiSize = IMI_SIZE_MAX;
				imi.bunyaSize = 0;
				imi.bunya = findBunya.bunya;
				if (!GetFirst(&get, &imi))
					return -1;
				if ((found = get.found) != 0) {
					result = 1;
					findHyokiNo = get.okuri;
					findHyokiLen = get.hyokiLen;
					findImi.size = imi.imiSize;
					findBunya.size = imi.bunyaSize;
					findTime = get.timeInfo;
					copynum(HINSI_ANL_SIZE, hinsi, findHinsi);
				}
				get.hyoki = autoHyoki;
				imi.imi = autoImiInf.imi;
				imi.imiSize = IMI_SIZE_MAX;
				imi.bunyaSize = 0;
				if (!GetAutoFirst(&get, &imi))
					return -1;
				if (get.found) {
					result = 1;
					/* NOTE: bug: a word that only the session has is not copied */
					if (found && findTime < get.timeInfo) {
						findHyokiNo = get.okuri;
						findHyokiLen = get.hyokiLen;
						/* NOTE: bug: the wrong way round: the older written form stays */
						copynum_w(findHyokiLen, findHyoki, autoHyoki);
						findImi = autoImiInf;
						findImi.size = imi.imiSize;
						findTime = get.timeInfo;
						copynum(HINSI_ANL_SIZE, hinsi, findHinsi);
					}
					break;
				}
				if (found)
					break;
			}
		}

		/* The first word of the session and the first one of the dictionaries that are good for the phrase. */
		result = -1; /* redundant as written */
		autoGet.yomi = findYomi;
		autoGet.kakari = mask;
		copynum(HINSI_WORD_SIZE, findHinsiMask, mask);
		autoGet.hinsi = autoHinsi;
		autoGet.hyoki = autoHyoki;
		autoImi.imi = autoImiInf.imi;
		autoImi.imiSize = IMI_SIZE_MAX;
		autoImi.bunyaSize = 0;
		if (!GetAutoFirst(&autoGet, &autoImi))
			return -1;
		if ((autoFound = autoGet.found) != 0) {
			copynum(HINSI_ANL_SIZE, autoHinsi, findHinsi);
			while (!(DicGetHyokiMatch(&autoGet) && HinMatch() != -1)) {
				autoImi.imiSize = IMI_SIZE_MAX;
				autoImi.bunyaSize = 0;
				if (!GetAutoNext(&autoGet, &autoImi))
					return -1;
				if ((autoFound = autoGet.found) == 0)
					break;
				copynum(HINSI_ANL_SIZE, autoHinsi, findHinsi);
			}
		}
		get.kakari = mask;
		get.hinsi = hinsi;
		get.hyoki = findHyoki;
		imi.imiSize = IMI_SIZE_MAX;
		imi.imi = findImi.imi;
		imi.bunyaSize = BUNYA_SIZE_MAX;
		imi.bunya = findBunya.bunya;
		if (!GetFirst(&get, &imi))
			return -1;
		if ((found = get.found) != 0) {
			copynum(HINSI_ANL_SIZE, hinsi, findHinsi);
			while (!(DicGetHyokiMatch(&get) && HinMatch() != -1)) {
				imi.imiSize = IMI_SIZE_MAX;
				imi.bunyaSize = BUNYA_SIZE_MAX;
				if (!GetNext(&get, &imi))
					return -1;
				if ((found = get.found) == 0)
					break;
				copynum(HINSI_ANL_SIZE, hinsi, findHinsi);
			}
			if (found) {
				findHyokiNo = get.okuri;
				findHyokiLen = get.hyokiLen;
				findImi.size = imi.imiSize;
				findBunya.size = imi.bunyaSize;
				findTime = get.timeInfo;
			}
		}
		/* Of the two words, the one used last. */
		if (autoFound && (!found || get.timeInfo < autoGet.timeInfo)) {
			findHyokiNo = autoGet.okuri;
			findHyokiLen = autoGet.hyokiLen;
			copynum_w(findHyokiLen, autoHyoki, findHyoki);
			findHyoki[findHyokiLen] = 0;
			/* NOTE: bug: findBunya.size is not set: the fields are those of another word */
			findImi.size = autoImi.imiSize;
			findTime = autoGet.timeInfo;
			copynum(HINSI_ANL_SIZE, autoHinsi, findHinsi);
			result = 1;
		} else if (found) {
			result = 1;
		} else {
			result = -1; /* redundant as written */
		}
		break;
	case DICCALL_BUN_FIRST:
		/* The words of the session come first, then those of the dictionaries. */
		nextOk = 1;
		nextAuto = 1;
		mstring(mask, HINSI_WORD_SIZE, 0xFF);
		get.kakari = mask;
		get.hinsi = hinsi;
		get.hyoki = findHyoki;
		imi.imiSize = IMI_SIZE_MAX;
		imi.imi = findImi.imi;
		imi.bunyaSize = BUNYA_SIZE_MAX;
		imi.bunya = findBunya.bunya;
		result = -1;
		if (!GetAutoFirst(&get, &imi)) {
			nextOk = 0;
			return -1;
		}
		if (!get.found) {
			nextAuto = 0;
			imi.imiSize = IMI_SIZE_MAX;
			imi.bunyaSize = BUNYA_SIZE_MAX;
			if (!GetFirst(&get, &imi)) {
				nextOk = 0;
				return -1;
			}
		}
		if (get.found) {
			result = 1;
			findHyokiNo = get.okuri;
			findHyokiLen = get.hyokiLen;
			findImi.size = imi.imiSize;
			findBunya.size = imi.bunyaSize;
			findTime = get.timeInfo;
			copynum(HINSI_ANL_SIZE, hinsi, findHinsi);
		}
		break;
	case DICCALL_BUN_NEXT:
		if (!nextOk)
			return -1;
		mstring(mask, HINSI_WORD_SIZE, 0xFF);
		get.kakari = mask;
		get.hinsi = hinsi;
		get.hyoki = findHyoki;
		imi.imiSize = IMI_SIZE_MAX;
		imi.imi = findImi.imi;
		imi.bunyaSize = BUNYA_SIZE_MAX;
		imi.bunya = findBunya.bunya;
		result = -1;
		if (nextAuto) {
			if (!GetAutoNext(&get, &imi)) {
				nextOk = 0;
				return -1;
			}
			if (!get.found) {
				nextAuto = 0;
				imi.imiSize = IMI_SIZE_MAX;
				imi.bunyaSize = BUNYA_SIZE_MAX;
				if (!GetFirst(&get, &imi)) {
					nextOk = 0;
					return -1;
				}
			}
		} else if (!GetNext(&get, &imi)) {
			nextOk = 0;
			return -1;
		}
		if (get.found) {
			result = 1;
			findHyokiNo = get.okuri;
			findHyokiLen = get.hyokiLen;
			findImi.size = imi.imiSize;
			findBunya.size = imi.bunyaSize;
			findTime = get.timeInfo;
			copynum(HINSI_ANL_SIZE, hinsi, findHinsi);
		}
		break;
	case DICCALL_EXIST:
		mstring(mask, HINSI_WORD_SIZE, 0xFF);
		get.kakari = mask;
		get.hinsi = hinsi;
		get.hyoki = findHyoki;
		imi.imiSize = 0;
		imi.bunyaSize = 0;
		result = -1;
		if (!GetFirst(&get, &imi))
			return -1;
		if (get.found)
			result = 1;
		break;
	case DICCALL_KAKARI:
		get.hinsi = hinsi;
		result = -1;
		if (engine->henkanMode != HENKANMODE_FUKUGO) {
			if (!GetKakari(&get, kakariKoho))
				return -1;
			if (get.found) {
				result = 1;
				for (j = 0; j < HINSI_WORD_SIZE; j++)
					findHinsi[j] = 0;
				findHinsi[HINPOS_DIC_DOSHI] = hinsi[0];
				copynum(3, &hinsi[1], &findHinsi[HINPOS_MEISHI]);
				copynum(2, &hinsi[4], &findHinsi[HINPOS_GODAN]);
			}
		}
		break;
	default:
		result = -1;
		break;
	}
	return result;
}

/* Whether the written form of a word is the one that is looked for; always 1 when any is good. */
int CAnalysis::DicGetHyokiMatch(const tagDICGET *get)
{
	if (dicGetCall == DICCALL_HYOKI)
		return HyokiMatch(get);
	else if (dicGetCall == DICCALL_REPLACE)
		return HyokiMatchReplace(get);
	else
		return 1;
}

/*
 * The word must be that of the last decided phrase, which is analysed again. When a verb without its "ra" is to be
 * corrected, only the first character is compared.
 */
int CAnalysis::HyokiMatch(const tagDICGET *get)
{
	unsigned short i;

	if (engine->komagirePreKaku.hyokiNo & HYOKINO_SUBST) {
		return 0;
	} else if (engine->kouseiRanuki == KOUSEIRANUKI_CORRECT
	    && engine->komagirePreKaku.hinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_RANUKI) {
		if (!(get->hinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_RANUKI) || *get->hyoki != *engine->komagirePreKaku.hyoki)
			return 0;
	} else {
		if (engine->komagirePreKaku.hyokiSize != get->hyokiLen * 2)
			return 0;
		for (i = 0; i < get->hyokiLen; i++) {
			if (get->hyoki[i] != *(engine->komagirePreKaku.hyoki + i))
				return 0;
		}
	}
	return 1;
}

int CAnalysis::HyokiMatchReplace(const tagDICGET *get)
{
	unsigned short i;

	if (get->hyokiLen != mstrlen_w(dicHyoki))
		return 0;
	for (i = 0; i < get->hyokiLen; i++) {
		if (get->hyoki[i] != dicHyoki[i])
			return 0;
	}
	return 1;
}

void CAnalysis::DicGetInit()
{}

/* Leaves the message for the last error to be shown later; open: also if a dictionary could not be opened. */
void CAnalysis::NakaMsg(int open)
{
	unsigned long error;
	short no;

	error = GetDicLastError();
	switch (error) {
	case 0:
	case ATOKERR_NOT_DIC:
	case ATOKERR_BAD_VERSION:
		no = SEPERR_NOT_DIC;
		break;
	case ATOKERR_WRITE_PROTECT:
		no = SEPERR_WRITE_PROTECT;
		break;
	case ATOKERR_FILE_NOT_FOUND:
		no = SEPERR_DIC_NOT_FOUND;
		break;
	case ATOKERR_NO_FILE:
	case ATOKERR_HANDLE_IN_USE:
	case ATOKERR_CANNOT_OPEN:
		if (open)
			no = SEPERR_CANNOT_OPEN;
		else
			no = SEPERR_NONE;
		break;
	case ATOKERR_NO_DICSET:
	case ATOKERR_NO_DIC_NAME:
		no = SEPERR_NO_DIC;
		break;
	case ATOKERR_KEY_TOO_LONG:
	case ATOKERR_KEY_BAD_CHAR:
	case ATOKERR_KEY_BAD_START:
		no = SEPERR_BAD_YOMI;
		break;
	case ATOKERR_NO_MEMORY:
		no = SEPERR_NO_MEMORY;
		break;
	case ATOKERR_DRIVE_NOT_READY:
		no = SEPERR_DRIVE_NOT_READY;
		break;
	default:
		no = SEPERR_NONE;
		break;
	}
	manager->PostSepErrMesEvent(no);
}

/* The same for the learning (gakushu), shown at once. */
void CAnalysis::NakaGakMsg()
{
	unsigned long error;
	short no;

	error = GetDicLastError();
	switch (error) {
	case ATOKERR_WRITE_PROTECT:
		no = SEPERR_WRITE_PROTECT;
		break;
	case ATOKERR_DRIVE_NOT_READY:
		no = SEPERR_DRIVE_NOT_READY;
		break;
	default:
		no = SEPERR_NONE;
		break;
	}
	manager->CallSepErrMesEvent(no);
}

/* All the parts of speech of the words of a reading. HINPOS_APPINFO has the bits of APPINFO_* inverted. */
int CAnalysis::GetHinsi(tagDICGET *get)
{
	pac.get = get;

	const int ok = dic->CallDicAnl(DICANL_GET_HINSI, &pac);
	get->hinsi[HINPOS_APPINFO] = ~get->hinsi[HINPOS_APPINFO];
	if (!ok)
		NakaMsg(1);
	return ok;
}

int CAnalysis::GetFirst(tagDICGET *get, tagIMIGET *imi)
{
	pac.get = get;
	pac.imi = imi;

	const int ok = dic->CallDicAnl(DICANL_GET_FIRST, &pac);
	get->hinsi[HINPOS_APPINFO] = ~get->hinsi[HINPOS_APPINFO];
	if (!ok)
		NakaMsg(0);
	return ok;
}

int CAnalysis::GetNext(tagDICGET *get, tagIMIGET *imi)
{
	pac.get = get;
	pac.imi = imi;

	const int ok = dic->CallDicAnl(DICANL_GET_NEXT, &pac);
	get->hinsi[HINPOS_APPINFO] = ~get->hinsi[HINPOS_APPINFO];
	if (!ok)
		NakaMsg(0);
	return ok;
}

/* The same with the categories (cat): the words that go with this one. */
int CAnalysis::GetCatFirst(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat)
{
	pac.get = get;
	pac.imi = imi;
	pac.cat = cat;

	const int ok = dic->CallDicAnl(DICANL_GET_CAT_FIRST, &pac);
	get->hinsi[HINPOS_APPINFO] = ~get->hinsi[HINPOS_APPINFO];
	if (!ok)
		NakaMsg(0);
	return ok;
}

int CAnalysis::GetCatNext(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat)
{
	pac.get = get;
	pac.imi = imi;
	pac.cat = cat;

	const int ok = dic->CallDicAnl(DICANL_GET_CAT_NEXT, &pac);
	get->hinsi[HINPOS_APPINFO] = ~get->hinsi[HINPOS_APPINFO];
	if (!ok)
		NakaMsg(0);
	return ok;
}

int CAnalysis::GetCatHyokiNo(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat)
{
	pac.get = get;
	pac.imi = imi;
	pac.cat = cat;

	const int ok = dic->CallDicAnl(DICANL_GET_CAT_HYOKI_NO, &pac);
	get->hinsi[HINPOS_APPINFO] = ~get->hinsi[HINPOS_APPINFO];
	if (!ok)
		NakaMsg(0);
	return ok;
}

int CAnalysis::GetCatProNoun(tagPRONOUN *pronoun)
{
	pac.data = pronoun;

	const int ok = dic->CallDicAnl(DICANL_GET_CAT_PRONOUN, &pac);
	if (!ok)
		NakaMsg(0);
	return ok;
}

int CAnalysis::GetCatCancel(unsigned short *hyoki, unsigned short *hyoki2, unsigned char kind)
{
	pac.data = hyoki;
	pac.data2 = hyoki2;
	pac.value = kind;

	const int ok = dic->CallDicAnl(DICANL_GET_CAT_CANCEL, &pac);
	return ok;
}

int CAnalysis::GetRecCancel(tagRECOUT *rec)
{
	pac.data = rec;

	const int ok = dic->CallDicAnl(DICANL_GET_REC_CANCEL, &pac);
	return ok;
}

int CAnalysis::ReviveRecCancel(tagRECOUT *rec)
{
	pac.data = rec;

	const int ok = dic->CallDicAnl(DICANL_REVIVE_REC_CANCEL, &pac);
	return ok;
}

int CAnalysis::SetRecCancel(tagRECOUT *rec)
{
	pac.data = rec;

	const int ok = dic->CallDicAnl(DICANL_SET_REC_CANCEL, &pac);
	return ok;
}

int CAnalysis::GetKakari(tagDICGET *get, unsigned short koho)
{
	pac.get = get;
	pac.value = koho;

	const int ok = dic->CallDicAnl(DICANL_GET_KAKARI, &pac);
	if (!ok)
		NakaMsg(0);
	return ok;
}

int CAnalysis::GetAutoHinsi(tagDICGET *get)
{
	pac.get = get;

	const int ok = dic->CallDicAnl(DICANL_GET_AUTO_HINSI, &pac);
	get->hinsi[HINPOS_APPINFO] = 1; /* APPINFO_KAKARI */
	get->hinsi[HINPOS_APPINFO] = ~get->hinsi[HINPOS_APPINFO];
	if (!ok)
		NakaMsg(0);
	return ok;
}

int CAnalysis::GetAutoFirst(tagDICGET *get, tagIMIGET *imi)
{
	pac.get = get;
	pac.imi = imi;

	const int ok = dic->CallDicAnl(DICANL_GET_AUTO_FIRST, &pac);
	get->hinsi[HINPOS_APPINFO] = 0;
	if (!ok)
		NakaMsg(0);
	return ok;
}

int CAnalysis::GetAutoNext(tagDICGET *get, tagIMIGET *imi)
{
	pac.get = get;
	pac.imi = imi;

	const int ok = dic->CallDicAnl(DICANL_GET_AUTO_NEXT, &pac);
	get->hinsi[HINPOS_APPINFO] = 0;
	if (!ok)
		NakaMsg(0);
	return ok;
}

int CAnalysis::CheckDic()
{
	const int ok = dic->CallDicAnl(DICANL_CHECK_DIC, &pac);
	return ok;
}

/* A comment of the user becomes one of the dictionaries if DEL and the number of its kind stand before the text. */
static void SetCmntId(tagCMNTGET *cmnt)
{
	if (cmnt->id == CMNT_USER && cmnt->str[0] == 0x7F && cmnt->str[1] >= '1' && cmnt->str[1] <= '8') {
		cmnt->id = cmnt->str[1] - '0';
		cmnt->autoSubst = 0;
		mstrcpy_w(cmnt->str, &cmnt->str[2]);
	}
}

int CAnalysis::GetCmntFirst(tagDICGET *get, tagCMNTGET *cmnt, int first)
{
	pac.get = get;
	pac.data = cmnt;
	pac.flag = first;

	const int ok = dic->CallDicAnl(DICANL_GET_CMNT_DATA_FIRST, &pac);
	if (get->found) {
		get->hinsi[HINPOS_APPINFO] = ~get->hinsi[HINPOS_APPINFO];
		SetCmntId(cmnt);
	}
	if (!ok)
		NakaMsg(0);
	return ok;
}

int CAnalysis::GetCmntNext(tagDICGET *get, tagCMNTGET *cmnt)
{
	pac.get = get;
	pac.data = cmnt;

	const int ok = dic->CallDicAnl(DICANL_GET_CMNT_DATA_NEXT, &pac);
	if (get->found) {
		get->hinsi[HINPOS_APPINFO] = ~get->hinsi[HINPOS_APPINFO];
		SetCmntId(cmnt);
	}
	if (!ok)
		NakaMsg(0);
	return ok;
}

int CAnalysis::LrnStart(tagDICGET *get)
{
	pac.get = get;

	const int ok = dic->CallDicAnl(DICANL_LRN_START, &pac);
	return ok;
}

int CAnalysis::LrnEnd(tagDICGET *get)
{
	pac.get = get;

	const int ok = dic->CallDicAnl(DICANL_LRN_END, &pac);
	return ok;
}

int CAnalysis::LrnTango(tagDICGET *get)
{
	pac.get = get;

	const int ok = dic->CallDicAnl(DICANL_LRN_TANGO, &pac);
	return ok;
}

int CAnalysis::LrnShortGokan(tagDICGET *get)
{
	pac.get = get;

	const int ok = dic->CallDicAnl(DICANL_LRN_TANGOKAN, &pac);
	return ok;
}

/* Registers a word that is not in the dictionaries. kind: APPENDWORD_*; kugiri: the tagKGRINF with its parts, or 0. */
int CAnalysis::AppendWordAuto(tagDICGET *get, unsigned long kind, void *kugiri)
{
	pac.get = get;
	pac.value = kind;
	pac.data = kugiri;

	const int ok = dic->CallDicAnl(DICANL_APPEND_WORD, &pac);
	return ok;
}

int CAnalysis::AppendWordAtoHira(tagDICGET *get)
{
	return AppendWordAuto(get, APPENDWORD_ATO_HIRA, 0);
}

int CAnalysis::AppendWordAtoKata(tagDICGET *get)
{
	return AppendWordAuto(get, APPENDWORD_ATO_KATA, 0);
}

int CAnalysis::AppendWordAtoEi(tagDICGET *get)
{
	return AppendWordAuto(get, APPENDWORD_ATO_EIJI, 0);
}

int CAnalysis::AppendWordMitouroku(tagDICGET *get)
{
	return AppendWordAuto(get, APPENDWORD_MITOROKU, 0);
}

int CAnalysis::AppendWordFukugo(tagDICGET *get, tagKGRINF *kugiri)
{
	return AppendWordAuto(get, APPENDWORD_FUKUGO, kugiri);
}

int CAnalysis::AppendWordKugiri(tagDICGET *get, tagKGRINF *kugiri)
{
	return AppendWordAuto(get, APPENDWORD_KUGIRI, kugiri);
}

int CAnalysis::AppendWordFukugoEi(tagDICGET *get, tagKGRINF *kugiri)
{
	return AppendWordAuto(get, APPENDWORD_FUKUGO_EI, kugiri);
}

int CAnalysis::ReviveCatCancel(unsigned short *hyoki, unsigned short *hyoki2, unsigned char kind)
{
	pac.data = hyoki;
	pac.data2 = hyoki2;
	pac.value = kind;

	const int ok = dic->CallDicAnl(DICANL_REVIVE_CAT_CANCEL, &pac);
	return ok;
}

int CAnalysis::SetCatCancel(unsigned short *hyoki, unsigned short *hyoki2, unsigned char kind)
{
	pac.data = hyoki;
	pac.data2 = hyoki2;
	pac.value = kind;

	const int ok = dic->CallDicAnl(DICANL_SET_CAT_CANCEL, &pac);
	return ok;
}

int CAnalysis::SetCatCancelAll(unsigned short *hyoki, unsigned short *hyoki2)
{
	pac.data = hyoki;
	pac.data2 = hyoki2;

	const int ok = dic->CallDicAnl(DICANL_SET_CAT_CANCEL_ALL, &pac);
	return ok;
}

int CAnalysis::LrnCat(tagGAKTGT *words, tagGAKINF *learn)
{
	pac.data = words;
	pac.data2 = learn;

	const int ok = dic->CallDicAnl(DICANL_LRN_CAT, &pac);
	return ok;
}

int CAnalysis::LrnKakari(tagDICGET *get, unsigned short koho)
{
	pac.get = get;
	pac.value = koho;

	const int ok = dic->CallDicAnl(DICANL_LRN_KAKARI, &pac);
	return ok;
}

int CAnalysis::LrnAutoTangoReal(tagDICGET *get)
{
	pac.get = get;

	const int ok = dic->CallDicAnl(DICANL_LRN_AUTO_TANGO_REAL, &pac);
	return ok;
}

/* The word with the number get->okuri among those of its reading. */
int CAnalysis::GetByHyokiNo(tagDICGET *get)
{
	pac.get = get;

	const int ok = dic->CallDicAnl(DICANL_GET_BY_HYOKI_NO, &pac);
	get->hinsi[HINPOS_APPINFO] = ~get->hinsi[HINPOS_APPINFO];
	if (!ok)
		NakaMsg(0);
	return ok;
}

/* ATOKERR_* of the last call that was made with pac: the others, from GetActiveDic() on, do not change it. */
unsigned long CAnalysis::GetDicLastError() const
{
	return pac.error;
}

unsigned long CAnalysis::GetActiveDic() const
{
	tagCMNPAC *cmn;

	cmn = new tagCMNPAC;
	const int ok = dic->CallDicCmn(DICCMN_GET_ACTIVE_DIC, cmn);
	const unsigned long no = cmn->value;
	delete cmn;
	return no;
}

int CAnalysis::SetActiveDic(unsigned long no, unsigned long *old)
{
	tagCMNPAC *cmn;

	cmn = new tagCMNPAC;
	cmn->value = no;
	const int ok = dic->CallDicCmn(DICCMN_SET_ACTIVE_DIC, cmn);
	if (old)
		*old = cmn->oldValue;
	delete cmn;
	return ok;
}

unsigned long CAnalysis::GetDefaultDic() const
{
	tagCMNPAC *cmn;

	cmn = new tagCMNPAC;
	const int ok = dic->CallDicCmn(DICCMN_GET_DEFAULT_DIC, cmn);
	const unsigned long no = cmn->value;
	delete cmn;
	return no;
}

int CAnalysis::RestoreDefaultDic()
{
	const int ok = dic->CallDicCmn(DICCMN_RESTORE_DEFAULT_DIC, 0);
	return ok;
}

unsigned long CAnalysis::GetGakuMode(unsigned long no) const
{
	tagDICFILESET set;
	tagCMNPAC *cmn;

	set.no = no;
	cmn = new tagCMNPAC;
	cmn->set = &set;
	const int ok = dic->CallDicCmn(DICCMN_GET_GAKU_MODE, cmn);
	const unsigned long mode = cmn->value;
	delete cmn;
	return mode;
}

unsigned long CAnalysis::GetAiGakuMode(unsigned long no) const
{
	tagDICFILESET set;
	tagCMNPAC *cmn;

	set.no = no;
	cmn = new tagCMNPAC;
	cmn->set = &set;
	const int ok = dic->CallDicCmn(DICCMN_GET_AI_GAKU_MODE, cmn);
	const unsigned long mode = cmn->value;
	delete cmn;
	return mode;
}

unsigned long CAnalysis::GetAutoAppendMode(unsigned long no, unsigned long kind) const
{
	tagDICFILESET set;
	tagCMNPAC *cmn;

	set.no = no;
	cmn = new tagCMNPAC;
	cmn->set = &set;
	cmn->kind = kind;
	const int ok = dic->CallDicCmn(DICCMN_GET_AUTO_APPEND_MODE, cmn);
	const unsigned long mode = cmn->value;
	delete cmn;
	return mode;
}

unsigned long CAnalysis::GetAppendCaps(unsigned long no) const
{
	tagDICFILESET set;
	tagCMNPAC *cmn;

	set.no = no;
	cmn = new tagCMNPAC;
	cmn->set = &set;
	const int ok = dic->CallDicCmn(DICCMN_GET_APPEND_CAPS, cmn);
	const unsigned long caps = cmn->value;
	delete cmn;
	return caps;
}
