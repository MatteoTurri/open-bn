/*
 * CDecisionHistory: searches and connections in the history of decisions.
 * The kana in the code are the 8-bit ones of JIS X 0201.
 */

#include "consthin.h"
#include "constanl.h"
#include "constdec.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "cdecisionbunsetu.h"
#include "cdecisionhistory.h"
#include "hinsianl.h"
#include "htbl2.h"
#include "mstrlen.h"

/* A search gives up after this many damaged records. */
#define SEARCH_ERROR_MAX 10

#define GOKAN_LEN_MAX 32 /* a phrase with a longer word is left out */

int CDecisionHistory::m_bSupportDirect = 0;

CDecisionHistory::CDecisionHistory(tag_DecData *src, int kind, int *ok)
{
	copy = 0;
	if (!src) {
		*ok = 0;
		return;
	}
	copy = new tag_DecData;
	if (!copy) {
		*ok = 0;
		return;
	}
	copynum(sizeof(tag_DecData), src, copy);
	if (!Init(copy)) {
		*ok = 0;
		delete copy;
		copy = 0;
		return;
	}
	this->kind = kind;
	lastConnection = 1;
	if (!initBunsetuPos()) {
		/* The history is empty. */
	}
}

CDecisionHistory::~CDecisionHistory()
{
	delete copy;
}

/* The caller deletes the phrase. */
CDecisionBunsetu *CDecisionHistory::GetDecisionBunsetu(int no)
{
	CDecisionBunsetu *bunsetu;

	bunsetu = new CDecisionBunsetu;
	if (GetDecisionBunsetu(no, bunsetu)) {
		return bunsetu;
	} else {
		delete bunsetu;
		return 0;
	}
}

int CDecisionHistory::initBunsetuPos()
{
	if (!SetCurrentPosition(DECISION_LAST)) {
		bunsetuNo = -1;
		return 0;
	}
	bunsetuNo = 0;
	return 1;
}

int CDecisionHistory::GetDecisionBunsetu(int no, CDecisionBunsetu *bunsetu)
{
	if (no < 0)
		return 0;
	else if (no > DEC_BUNSETU_NO_MAX)
		return 0;

	if (!isValidBunsetuPos() && !initBunsetuPos())
		return 0;
	if (no == bunsetuNo) {
		bunsetu->setBunsetuData(no, kind, getBunsetuDataPtr());
		return 1;
	}

	if (no == 0) {
		if (!initBunsetuPos())
			return 0;
	} else if (no < bunsetuNo) {
		if (bunsetuNo - no >= no) {
			/* Nearer to the latest than to the current one */
			if (!initBunsetuPos())
				return 0;
		} else {
			while (no < bunsetuNo) {
				if (!SetCurrentPosition(DECISION_NEXT)) {
					initBunsetuPos();
					return 0;
				}
				bunsetuNo--;
			}
		}
	}
	if (bunsetuNo < no) {
		while (bunsetuNo < no) {
			if (!SetCurrentPosition(DECISION_PREVIOUS))
				return 0;
			bunsetuNo++;
		}
	}
	bunsetu->setBunsetuData(no, kind, getBunsetuDataPtr());
	return 1;
}

int CDecisionHistory::SearchByYomiRomaji(const unsigned char *yomi, int yomiLen, const unsigned char *romaji,
    int romajiLen, int start, int flags)
{
	int no;
	int errors;
	int useRomaji = 0;
	CDecisionBunsetu bunsetu;

	searchStatus = DECBUNSETU_DIFFERENT;
	if (start < 0 || start > DEC_BUNSETU_NO_MAX)
		return -1;

	if (romaji && romajiLen > 0 && (flags & DEC_CMP_HYOKI)) {
		int i;

		for (i = 0; i < romajiLen; i++)
			if (IS_KANA(romaji[i]))
				break;
		if (i >= romajiLen)
			useRomaji = 1;
	}

	for (no = start, errors = 0; no <= DEC_BUNSETU_NO_MAX; no++) {
		if (!GetDecisionBunsetu(no, &bunsetu))
			return -1;
		if (!bunsetu.IsValidData()) {
			if (errors++ < SEARCH_ERROR_MAX)
				continue;
			else
				return -1;
		}
		if (bunsetu.GetKanaLen(0) == 0 || bunsetu.GetGokanLen() > GOKAN_LEN_MAX)
			continue;
		if (bunsetu.CmpWithYomi(yomi, yomiLen, flags)
		    || (useRomaji && bunsetu.CmpWithRomaji(romaji, romajiLen, flags))) {
			searchStatus = bunsetu.GetLastCmpStatus();
			return no;
		}
	}
	return -1;
}

int CDecisionHistory::SearchByHyoki(const unsigned short *hyoki, int len, int start, int flags)
{
	int no;
	int errors;
	CDecisionBunsetu bunsetu;

	searchStatus = DECBUNSETU_DIFFERENT;
	if (start < 0 || start > DEC_BUNSETU_NO_MAX)
		return -1;

	for (no = start, errors = 0; no <= DEC_BUNSETU_NO_MAX; no++) {
		if (!GetDecisionBunsetu(no, &bunsetu))
			return -1;
		if (!bunsetu.IsValidData()) {
			if (errors++ < SEARCH_ERROR_MAX)
				continue;
			else
				return -1;
		}
		if (bunsetu.GetKanaLen(0) == 0 || bunsetu.GetGokanLen() > GOKAN_LEN_MAX)
			continue;
		if (bunsetu.CmpWithHyoki(hyoki, len, flags)) {
			searchStatus = bunsetu.GetLastCmpStatus();
			return no;
		}
	}
	return -1;
}

int CDecisionHistory::SearchByYomiHyoki(const unsigned char *yomi, int yomiLen, const unsigned short *hyoki,
    int hyokiLen, int start, int flags)
{
	int no;
	int errors;
	CDecisionBunsetu bunsetu;

	searchStatus = DECBUNSETU_DIFFERENT;
	if (start < 0 || start > DEC_BUNSETU_NO_MAX)
		return -1;

	for (no = start, errors = 0; no <= DEC_BUNSETU_NO_MAX; no++) {
		if (!GetDecisionBunsetu(no, &bunsetu))
			return -1;
		if (!bunsetu.IsValidData()) {
			if (errors++ < SEARCH_ERROR_MAX)
				continue;
			else
				return -1;
		}
		if (bunsetu.GetKanaLen(0) == 0 || bunsetu.GetGokanLen() > GOKAN_LEN_MAX)
			continue;
		if (bunsetu.CmpWithYomiHyoki(yomi, yomiLen, hyoki, hyokiLen, flags)) {
			searchStatus = bunsetu.GetLastCmpStatus();
			return no;
		}
	}
	return -1;
}

int CDecisionHistory::GetLastSearchStatus()
{
	return searchStatus;
}

int CDecisionHistory::ChkConnectionForward(int no, int num)
{
	int i, j;
	int result = CONNECTION_YES;
	int kakko = 0; /* brackets left open */
	unsigned char hinsi[HINSI_SIZE];
	unsigned char nextHinsi[HINSI_SIZE];
	int josi;
	CDecisionBunsetu bunsetu;

	lastConnection = 1;
	if (num > DEC_CONNECTION_MAX || no < num - 1)
		return 0;

	for (i = 0; i < num; i++) {
		if (!GetDecisionBunsetu(no - i, &bunsetu))
			return 0;
		if (!bunsetu.IsValidData())
			return 0;

		const unsigned char kugiri = bunsetu.GetKugiriInfo();
		const int len = bunsetu.GetKanaLen(0);
		const unsigned char *yomi;

		if (len == 0 || bunsetu.GetGokanLen() > GOKAN_LEN_MAX)
			return 0;
		yomi = bunsetu.GetKanaString();
		bunsetu.GetHinsi(hinsi);
		josi = bunsetu.IsJosi(hinsi);
		/* The particle "no" joins two nouns. */
		if (josi && !(len == 1 && yomi[0] == KANA_NO))
			result = CONNECTION_JOSI;
		if (i > 0 && kugiri == DEC_KUGIRI_START)
			return 0;

		for (j = 0; j < len; j++) {
			if ((yomi[j] == '?' || yomi[j] == '!') && j < bunsetu.GetGokanLen())
				return i == 0 ? result : 0;
			if (IS_KUTOTEN(yomi[j])) {
				if (j < bunsetu.GetGokanLen()) {
					/* A point or a comma in a number or in a foreign word does not end it. */
					if (!(j > 0
					        && (IS_UPPER(yomi[j - 1]) || IS_LOWER(yomi[j - 1])
					            || IS_DIGIT(yomi[j - 1]))))
						return i == 0 ? result : 0;
				} else if (i == num - 1) {
					return result;
				} else {
					return 0;
				}
			}
		}

		if (josi && (num == 1 || (i > 0 && i == num - 1))) {
			lastConnection = 0;
			return 0;
		}
		if (len == 1 && (IS_KUTOTEN(yomi[0]) || yomi[0] == '?' || yomi[0] == '!'))
			return 0; /* redundant as written */
		if (len == 1 && IS_OPEN_KAKKO(yomi[0])) {
			if (i > 0 && kakko == 0)
				return 0;
			else
				kakko++;
		}
		if (len > 0 /* redundant as written */ && IS_CLOSE_KAKKO(yomi[0])) {
			kakko--;
			if (kakko < 0) {
				return 0;
			} else if (kakko == 0) {
				if (i == num - 1)
					return result;
				else
					return 0;
			} else {
				/* Still inside of other brackets */
			}
		}
		if (i == num - 1 && len == 1 && (yomi[0] == '/' || yomi[0] == KANA_NAKATEN || yomi[0] == ' ')) {
			lastConnection = 0;
			return 0;
		}
		/* A numeral goes with the prefix before it and with the counter after it. */
		if (i == num - 1 && hinsi[HINPOS_MEISHI] == ANLHIN_KANSUSHI) {
			if (GetDecisionBunsetu(no - (i + 1), &bunsetu)) {
				bunsetu.GetHinsi(nextHinsi);
				if (nextHinsi[HINPOS_MEISHI] & ANLHIN_SUSHI) {
					lastConnection = 0;
					return 0;
				}
			}
		} else if (i == num - 1 && hinsi[HINPOS_MEISHI] == ANLHIN_SUSHI) {
			if (GetDecisionBunsetu(no - (i + 1), &bunsetu)) {
				bunsetu.GetHinsi(nextHinsi);
				if ((nextHinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI)
				    && !(nextHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU)) {
					lastConnection = 0;
					return 0;
				}
			}
		}
	}

	lastConnection = 0;
	if (kakko == 0)
		return result;
	else
		return 0;
}

/* Without `all`, and only in the first history, it stops where the sentence can be divided. */
int CDecisionHistory::GetForwardConnectionLen(int no, int all)
{
	int i;
	CDecisionBunsetu bunsetu;
	int num = 1;
	int len = 1; /* redundant as written */

	for (i = 0; i <= no; i++) {
		if (ChkConnectionForward(no, i + 1) > 0)
			num = i + 1;
		if (IsLastConnection())
			break;
	}
	if (num < 2 || all || kind)
		return num;

	int renyo = 0;
	int rentai = 0;
	int josiNum = 0;
	unsigned char hinsi[HINSI_SIZE];

	for (i = 0, len = 0; i < num; i++) {
		if (!GetDecisionBunsetu(no - i, &bunsetu))
			return num;
		if (i == 0) {
			const unsigned char c = bunsetu.GetKanaString()[0];

			if (IS_OPEN_KAKKO(c))
				return num;
		}
		bunsetu.GetHinsi(hinsi);
		if (bunsetu.IsJosi(hinsi) && ++josiNum >= 2 && len > 0)
			return len;
		if (ChkConnectionForward(no, i + 1) == 0) {
			if (renyo || rentai)
				return len;
			else
				continue;
		}

		const unsigned char kugiri = bunsetu.GetKugiriInfo(); /* redundant as written */
		const int fuzoLen = bunsetu.GetFuzoLen();

		if (len > 0) {
			if (!(hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL)
			    && ((hinsi[HINPOS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI)) /* redundant as written */
			        || (hinsi[HINPOS_FUKUSHI]
			            & (ANLHIN_RENTAISHI | ANLHIN_SETSUZOKUSHI | ANLHIN_KANDOSHI | ANLHIN_TANKANJI)))
			    && IS_KANA(bunsetu.GetKanaString()[0]))
				return len;
			if (rentai && !hinsi[HINPOS_MEISHI])
				return len;
			if (renyo) {
				if (!IS_YOGEN(hinsi))
					return len;
			} else if (IS_YOGEN(hinsi) && !hinsi[HINPOS_MEISHI]) {
				return len;
			}
		} else {
			/* No phrase has been taken yet. */
		}
		if (i == 0) {
			const unsigned char kakari = bunsetu.GetKakariByJidura(0);

			rentai = kakari == KAKARI_RENTAI;
			renyo =
			    kakari == KAKARI_RENYOU && ((hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI) || IS_YOGEN(hinsi));
		} else {
			rentai = 0;
			renyo = renyo && ((hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI) || IS_YOGEN(hinsi))
			    && bunsetu.GetKakariByJidura(0) == KAKARI_RENYOU;
		}
		len = i + 1;
		if (fuzoLen > 0 && !rentai && !renyo)
			return len;
	}
	return len;
}

int CDecisionHistory::ChkConnectionBackward(int no, int num)
{
	int i, j;
	int result = CONNECTION_YES;
	unsigned char hinsi[HINSI_SIZE];
	int josi;
	CDecisionBunsetu bunsetu;

	lastConnection = 1;
	if (num > DEC_CONNECTION_MAX || no + (num - 1) > DEC_BUNSETU_NO_MAX)
		return 0;

	for (i = 0; i < num; i++) {
		if (!GetDecisionBunsetu(no + i, &bunsetu))
			return 0;
		if (!bunsetu.IsValidData())
			return 0;

		const unsigned char kugiri = bunsetu.GetKugiriInfo();
		const int len = bunsetu.GetKanaLen(0);
		const unsigned char *yomi;

		if (len == 0 || bunsetu.GetGokanLen() > GOKAN_LEN_MAX)
			return 0;
		yomi = bunsetu.GetKanaString();
		bunsetu.GetHinsi(hinsi);
		josi = bunsetu.IsJosi(hinsi);
		if (josi && !(len == 1 && yomi[0] == KANA_NO))
			result = CONNECTION_JOSI;
		if (kugiri == DEC_KUGIRI_START) {
			if (i == num - 1)
				return result;
			else
				return 0;
		}

		for (j = 0; j < len; j++) {
			if ((yomi[j] == '?' || yomi[j] == '!') && j < bunsetu.GetGokanLen())
				return i == 0 ? result : 0;
			if (IS_KUTOTEN(yomi[j])) {
				if (j < bunsetu.GetGokanLen()) {
					if (!(j > 0
					        && (IS_UPPER(yomi[j - 1]) || IS_LOWER(yomi[j - 1])
					            || IS_DIGIT(yomi[j - 1]))))
						return i == 0 ? result : 0;
				} else if (i == 0) {
					return result;
				} else {
					return 0;
				}
			}
		}

		if (i > 0 && len == 1 && (IS_KUTOTEN(yomi[0]) || yomi[0] == '?' || yomi[0] == '!'))
			return 0; /* redundant as written */
		if (len == 1 && IS_OPEN_KAKKO(yomi[0]) && i < num - 1)
			return 0;
		if (len > 0 /* redundant as written */ && IS_CLOSE_KAKKO(yomi[0])) {
			if (i == 0)
				return result;
			else
				return 0;
		}
		if (i == num - 1 && len == 1 && (yomi[0] == '/' || yomi[0] == KANA_NAKATEN || yomi[0] == ' ')) {
			lastConnection = 0;
			return 0;
		}
		if (i == num - 1 && josi) {
			lastConnection = 0;
			return 0;
		}
	}

	lastConnection = 0;
	return result;
}

/* As GetForwardConnectionLen(), but without `all` it is always 1 in the first history; nothing calls it. */
int CDecisionHistory::GetBackwardConnectionLen(int no, int all)
{
	int i;
	CDecisionBunsetu bunsetu;
	int num = 1;
	int len = 1;

	for (i = 0; i <= no; i++) {
		if (ChkConnectionBackward(no, i + 1) > 0)
			num = i + 1;
		if (IsLastConnection())
			break;
	}
	if (num < 2 || all || kind)
		return num;
	return len;
}
