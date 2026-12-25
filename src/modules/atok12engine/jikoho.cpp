/*
 * CAnalysis: the candidates of a phrase (jikoho = next candidates) for the list that the user opens: the words of the
 * dictionaries with the same reading, with those that their comments suggest, and then the other forms of the reading.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "constcmnt.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "cmntmanager.h"
#include "fuzo.h"
#include "hinsianl.h"
#include "isvalidcmnt.h"
#include "issonant.h"
#include "kana.h"
#include "mstrlen.h"

#define JIKOHO_YOMI_MAX 60 /* a longer reading has no candidates */
#define HYOKI_BUF_LEN (HYOKI_LEN_MAX + 1)
#define KAKKO_BUF_LEN 64
#define UNITY_BUF_LEN 65

/* The hyokiNo of the words that are not in the dictionaries. */
#define HYOKINO_NO_WORD (HYOKINO_NO_TANGO | HYOKINO_SUUSI | HYOKINO_MITOUROKU)

/* A word made from the reading: a noun, or a verb with "suru". */
#define SET_MITOUROKU_NO()                                                                                             \
	findHyokiNo = HYOKINO_MITOUROKU;                                                                               \
	findTime = 0;                                                                                                  \
	findImi.size = 0;                                                                                              \
	findBunya.size = 0;                                                                                            \
	kakariKoho = 0

#define SET_MITOUROKU_HINSI()                                                                                          \
	m0string(findHinsi, HINSI_ANL_SIZE);                                                                           \
	findHinsi[HINPOS_AUTO] = ANLHIN_AUTO_MITOROKU;                                                                 \
	findHinsi[HINPOS_MEISHI] = ANLHIN_MEISHI_SAHEN;                                                                \
	findHinsi[HINPOS_DOSHI] = ANLHIN_SAHEN

/*
 * Fills CConvertEngine::jikoho, where the present word can be there already as the first candidate. Then come the words
 * of the dictionaries (ZzbufSet), the text that is converted again (ReconvOrgMake), brackets and signs (KakkoKohoMake),
 * the reading if there is no word (KataMake) and the forms of the keys after the conversion (atoHenkanMake). If some
 * characters are to stay as they were typed (YOMI_FIXED), only the words of the dictionaries.
 */
int CAnalysis::Jikoho()
{
	short maxLen;
	unsigned char last;
	int fixed = 0;
	register short i;

	engine->jikohoWordLen = 0;
	engine->jikohoWordLenMax = 0;
	if (engine->jikohoNum) {
		engine->jikohoTextSize = engine->jikoho[0].hyokiSize + engine->jikoho[0].imiSize;
		last = yomi[yomiEnd - 1];
		/* The full stop or the comma goes from the word to the attached words. */
		if (KutouCheck(last) == 1 && !engine->jikoho[0].fuzoLen && yomiEnd > 1) {
			engine->jikoho[0].hyokiSize -= 2;
			engine->jikoho[0].fuzoLen++;
			copynum(engine->jikoho[0].imiSize, &engine->jikohoText[engine->jikoho[0].hyokiSize + 2],
			    &engine->jikohoText[engine->jikoho[0].hyokiSize]);
			engine->jikohoTextSize -= 2;
		}
		engine->jikoho[0].cmntLen = 0;
		if (engine->jikoho[0].hyokiNo & HYOKINO_SUBST) {
			engine->jikoho[0].cmntLen = cmntManager->getWordCmntStrLen(engine->bunsetuStart);
			CopyWchar2Uchar(engine->jikoho[0].cmntLen, cmntManager->getWordCmntStr(engine->bunsetuStart),
			    &engine->jikohoText[engine->jikohoTextSize]);
			engine->jikohoTextSize += engine->jikoho[0].cmntLen * 2;
		}
		engine->jikoho[0].longerLen = 0;
	} else {
		engine->jikohoTextSize = 0;
	}

	if (yomiEnd > JIKOHO_YOMI_MAX)
		goto end;
	maxLen = SortKoho();
	if (ZzbufSet(maxLen) == -1) /* redundant as written */
		goto end;
	if (engine->jikohoWordLen > engine->jikohoWordLenMax)
		engine->jikohoWordLenMax = engine->jikohoWordLen;

	for (i = 0; i < yomiEnd; i++) {
		if (yomiAttr[i] & YOMI_FIXED) {
			fixed = 1;
			break;
		}
	}
	if (!fixed) {
		if (ReconvOrgMake(engine->reconvOrg) == -1)
			goto end;
		if (KakkoKohoMake() == -1)
			goto end;
		if (KataMake() == -1)
			goto end;
		if (atoHenkanMake(engine->atoHenkanKoho, engine->keyTopKoho) == -1)
			goto end;
	}
end:
	*(engine->jikohoText + engine->jikohoTextSize) = 0;
	*(engine->jikohoText + engine->jikohoTextSize + 1) = 0;
	return 0;
}

/*
 * Adds the words of the dictionaries: those as long as the present one first, then the others from the longest, maxLen.
 * Always returns 0. The functions below return -1 if there is no more room, but for those that say 0.
 */
int CAnalysis::ZzbufSet(short maxLen)
{
	short res;
	short len;
	short wordLen;
	unsigned char hasLen[JIKOHO_YOMI_MAX + 1];
	ANSTBL answer;
	unsigned char *str = &yomi[start + answerPos];
	short i;
	register short n;
	register short j;

	m0string(hasLen, sizeof(hasLen));
	for (j = 0; j < kohoNum; j++) {
		len = koho[kohoOrder[j]].partLen[KOHOPART_WORD];
		hasLen[len] = 1;
	}
	wordLen = yomiEnd - engine->jikoho[0].fuzoLen;
	dicGetCall = DICCALL_HINSI;
	ReadDic(0, wordLen - 1, 1); /* what it finds is not used, but the numerals begin again: suusiCount */

	for (n = wordLen; n > 0; n--) {
		/* NOTE: bug: if no candidate is as long as the present word, the longer ones are never tried. */
		if (!hasLen[n])
			continue;
		dicGetCall = DICCALL_BUN_FIRST;
		/* The bound is redundant as written: no more than JIKOHOTBL_MAX are ever added. */
		for (findHyokiNo = 0; engine->jikohoNum <= JIKOHOTBL_MAX; findHyokiNo++) {
			mstring(findHinsiMask, HINPOS_GODAN, 0xFF);
			for (i = 0; i < HINPOS_KOYU; i++)
				findHinsiMask[i] = 0;
			res = ReadDic(0, n - 1, 1);
			if (res == -1)
				break;
			dicGetCall = DICCALL_BUN_NEXT;
			/* The first candidate of the analysis that the word is good for. */
			for (i = 0; i < kohoNum; i++) {
				kohoCur = kohoOrder[i];
				if (koho[kohoCur].partLen[KOHOPART_WORD] == n
				    && SetDicHin(DICHIN_ALL, &koho[kohoCur], 0, str) == 1) {
					if (HinMatch() == 1) {
						answer = koho[kohoCur];
						copynum(HINPOS_GODAN, findHinsi, answer.hinsi);
						kakariKoho = SepGetAnsKakari(&answer);
						break;
					}
					if (engine->jikohoWordLen < n && findHinsiMask[HINPOS_DOSHI] & ANLHIN_GODAN
					    && findHinsi[HINPOS_DOSHI] & ANLHIN_GODAN)
						engine->jikohoWordLen = n;
				}
			}
			if (i == kohoNum)
				continue;
			if (engine->jikohoWordLen < n)
				engine->jikohoWordLen = n;
			/* NOTE: bug: the error is -1: when there is no more room the search goes on all the same */
			if (!SetKohoBufSub(n))
				return -1;
		}
		if (n == wordLen) {
			hasLen[n] = 0;
			n = maxLen + 1;
		}
	}
	return 0;
}

/*
 * Adds the word found, len characters of the reading, and those that its comments suggest. Returns 1, or -1 if there is
 * no more room.
 */
int CAnalysis::SetKohoBufSub(short len)
{
	tagCMNTGET cmnt;
	int more;
	short pos;
	int hasCmnt = 0;
	unsigned short str[HYOKI_BUF_LEN];
	/* redundant as written */
	const int substed = engine->jikohoNum == 1 && engine->jikoho[0].hyokiNo & HYOKINO_SUBST;

	more = ReadCmntDataFirst(&cmnt);
	if (ZzbufWrite(len, more, 0, &pos, 0) == -1)
		return -1;
	if (more) {
		do {
			if (bIsValidCmnt(cmnt, engine, engine->bunsetuStart))
				hasCmnt = 1;
			else
				continue;
			if (cmntManager->MakeCmntStr(cmnt, str, 0, 0) && !AddCmnt2Koho(pos, str))
				return -1;
			if (cmnt.subKosu > CMNT_KOSU_MAX)
				break;

			short i;

			for (i = 0; i < cmnt.subKosu; i++) {
				findHyokiLen = mstrlen_w(cmnt.sub[i]);
				if (findHyokiLen <= 0 || findHyokiLen > CMNT_SUBST_MAX)
					break;
				mstrcpy_w(findHyoki, cmnt.sub[i]);
				if (engine->unityHyoki)
					zenHanUnityHyoki(findHyoki, &findHyokiLen);
				str[0] = 0; /* these words have no comment of their own */
				if (ZzbufWrite(len, 1, 1, &pos, str) == -1)
					return -1;
				engine->bunsetu[engine->bunsetuStart].cmntSet = 1;
			}
		} while (ReadCmntDataNext(&cmnt));
		if (hasCmnt) {
			engine->jikoho[pos].hyokiNo |= HYOKINO_CMNT;
			engine->bunsetu[engine->bunsetuStart].cmntSet = 1;
		}
	}
	return 1;
}

/* Adds a comment to those of the candidate `no`, if it is not there already. Returns 0 if there is no more room. */
int CAnalysis::AddCmnt2Koho(short no, const unsigned short *cmnt)
{
	short len = mstrlen_w(cmnt);
	const short addSize = (len + (engine->jikoho[no].cmntLen ? 1 : 0)) * 2;
	const short top = engine->jikoho[no].textPos + engine->jikoho[no].hyokiSize + engine->jikoho[no].imiSize;
	unsigned short *const old = new unsigned short[CMNT_TEXT_MAX + 1];

	if (!old)
		return 1;
	CopyUchar2Wchar(engine->jikoho[no].cmntLen, &engine->jikohoText[top], old);

	const int same = IsSameCommentExist(cmnt, len, old, engine->jikoho[no].cmntLen);

	delete old;
	if (same)
		return 1;
	if (engine->jikohoTextSize + addSize > sizeof(engine->jikohoText) - 2)
		return 0;
	if (len + 1 + engine->jikoho[no].cmntLen > CMNT_TEXT_MAX) {
		len = CMNT_TEXT_MAX - (engine->jikoho[no].cmntLen + 1);
		if (len < 2)
			return 1;
	}

	const short end = top + engine->jikoho[no].cmntLen * 2;
	short i;

	copynum(engine->jikohoTextSize - end, &engine->jikohoText[end], &engine->jikohoText[end + addSize]);
	engine->jikohoTextSize += addSize;
	for (i = 0; i < engine->jikohoNum; i++) {
		if (end <= engine->jikoho[i].textPos)
			engine->jikoho[i].textPos += addSize;
	}
	if (engine->jikoho[no].cmntLen) {
		*(engine->jikohoText + end) = CMNT_SEPARATOR;
		*(engine->jikohoText + end + 1) = 0;
		CopyWchar2Uchar(len, cmnt, engine->jikohoText + end + 2);
		engine->jikoho[no].cmntLen += len + 1;
	} else {
		CopyWchar2Uchar(len, cmnt, &engine->jikohoText[end]);
		engine->jikoho[no].cmntLen += len;
	}
	return 1;
}

/* Adds the text that is converted again (reconversion), as it was. */
int CAnalysis::ReconvOrgMake(const unsigned short *org)
{
	short len = yomiEnd;
	short orgLen;

	if (!org || !org[0])
		return 0;
	orgLen = mstrcpy_w(findHyoki, org);
	if (KutouCheck(yomi[len - 1]) == 1) {
		len--;
		orgLen--;
		findHyoki[orgLen] = 0;
	}
	if (len > 0 && orgLen > 0 && zenHanUnityHyoki(findHyoki, &orgLen)) {
		findHyokiLen = orgLen;
		SET_MITOUROKU_NO();
		SET_MITOUROKU_HINSI();
		if (ZzbufWrite(len, 0, 0, 0, 0) == -1)
			return -1;
	}
	return 0;
}

/* Adds the reading as an unknown word, if no word was found; with digits, the present word, for its other widths. */
int CAnalysis::KataMake()
{
	int hasDigit = 0;
	int i;
	register short len;

	if ((engine->jikoho[0].hyokiNo & ~HYOKINO_MASK) == HYOKINO_NO_TANGO && engine->jikohoNum == 1) {
		for (i = 0; i < yomiEnd; i++) {
			if (yomiAttr[i] & YOMI_DIGIT) {
				hasDigit = 1;
				break;
			}
		}
		len = yomiEnd;
		if (KutouCheck(yomi[len - 1]) == 1)
			len--;
		if (len) {
			if (hasDigit) {
				if (engine->jikoho[0].fuzoLen != yomiEnd - len)
					return 0;
				findHyokiNo = engine->jikoho[0].hyokiNo;
				findTime = 0;
				findBunya.size = 0;
				findImi.size = 0;
				kakariKoho = 0;
				copynum(HINSI_ANL_SIZE, engine->jikoho[0].hinsi, findHinsi);
				findHyokiLen = engine->jikoho[0].hyokiSize / 2;
				CopyUchar2Wchar(findHyokiLen, &engine->jikohoText[engine->jikoho[0].textPos],
				    findHyoki);
				findHyoki[findHyokiLen] = 0;
				if (ZzbufWrite(len, 0, 0, 0, 0) == -1)
					return -1;
			} else if (MitoZzbufSet(len, yomi) == -1) {
				return -1;
			}
		}
	}
	return 0;
}

/* Adds the reading, and what remains of it without the particles (josi) that it can have at its end. */
int CAnalysis::MitoZzbufSet(short len, unsigned char *str)
{
	short n;

	if (MitoWrite(len, str) == -1)
		return -1;
	n = len;
	while ((n = JosiCheck(n, str, 0)) != 0) {
		if (MitoWrite(n, str) == -1)
			return -1;
	}
	n = len;
	n = JosiCheck(n, str, 1);
	if (n && MitoWrite(n, str) == -1)
		return -1;
	return 0;
}

/* Adds the first len characters of the reading in katakana, as an unknown word (mitouroku). */
int CAnalysis::MitoWrite(short len, unsigned char *str)
{
	findHyokiLen = Yomi2Hyoki(str, len, findHyoki, HYOKI_BUF_LEN - 1, 0, 0);
	findHyoki[findHyokiLen] = 0;
	SET_MITOUROKU_NO();
	SET_MITOUROKU_HINSI();
	if (ZzbufWrite(len, 0, 0, 0, 0) == -1)
		return -1;
	return 0;
}

/*
 * Returns the length without the shortest particle that can follow a noun, 0 if there is none; skip: how many of them
 * are not taken.
 */
short CAnalysis::JosiCheck(short len, unsigned char *str, short skip)
{
	short josiLen;
	short num;
	short rest;
	FUZODATA fuzo[FUZOREC_MAX];
	int more;
	register short i;

	rest = skip;
	for (josiLen = 1; josiLen < len; josiLen++) {
		num = SearchFuzokugo(fuzo, &more, &str[len - josiLen], josiLen);
		for (i = 0; i < num; i++) {
			if (fuzo[i].data[RENSETU_HINSI] & RENSETU_MEISHI) {
				if (rest > 0) {
					rest--;
					break;
				}
				return len - josiLen;
			}
		}
	}
	return 0;
}

/* Whether it is a full stop or a comma (kutouten). */
int CAnalysis::KutouCheck(unsigned char c)
{
	if (c == KANA_KUTEN || c == KANA_TOUTEN || c == '.' || c == ',')
		return 1;
	else
		return 0;
}

/* Adds the other brackets (kakko) or signs (kigou), if the reading is one of them. */
int CAnalysis::KakkoKohoMake()
{
	short len;
	unsigned short str[KAKKO_BUF_LEN];
	unsigned short *hyoki = 0;

	if (yomiAttr[0] & YOMI_FIXED) /* redundant as written: Jikoho() has tested it */
		return 0;
	if (engine->jikohoNum == 1 && engine->jikoho[0].hyokiNo && IsKakkoYomi(yomi, 1))
		hyoki = GetKakkoHenkanHyoki(yomi[0]);
	else if ((yomiEnd == 1 || (yomiEnd == 2 && engine->jikoho[0].fuzoLen == 1 && KutouCheck(yomi[1]) == 1))
	    && IsKigouYomi(yomi, 1))
		hyoki = GetKigouHenkanHyoki(yomi[0]);
	else
		hyoki = 0; /* redundant as written */

	if (hyoki) {
		len = mstrcpy_w(str, hyoki);
		if (!(engine->zenHanKoho & UNITY_SYMBOL_HAN)) {
			int i;

			/* Without the half-width ones. */
			for (i = 0; i < len && str[i]; i++) {
				if (str[i] < 0x80 || (str[i] >= UCS_HAN_KUTEN && str[i] <= UCS_HAN_HANDAKUTEN)) {
					mstrcpy_w(&str[i], &str[i + 1]);
					i--;
					len--;
				}
			}
			hyoki = str;
		}
		if (engine->unityOn) {
			/* The result is redundant as written. */
			const int changed = engine->UCSZenOrHanUnityString(str, len, str, &len, KAKKO_BUF_LEN - 1);

			str[len] = 0;
			hyoki = str;
		}

		const short wordLen = yomiEnd - engine->jikoho[0].fuzoLen;

		if (wordLen == 1)
			findHyokiLen = 1;
		else
			findHyokiLen = engine->jikoho[0].hyokiSize / 2;
		CopyUchar2Wchar(findHyokiLen, &engine->jikohoText[engine->jikoho[0].textPos], findHyoki);
		findHyoki[findHyokiLen] = 0;

		const unsigned short first = findHyoki[0]; /* redundant as written */

		while (*hyoki) {
			findHyoki[0] = *hyoki;
			SET_MITOUROKU_NO();
			if (ZzbufWriteSub(wordLen, 0, 0, 0, 0) == -1)
				return -1;
			hyoki++;
		}
	}
	return 0;
}

/*
 * Whether the phrase with the word found can be a new candidate: 1 = yes, 0 = there is the same one already, -1 = it is
 * too long. subst: the word is one that the comment of the candidate *pos suggests; hasCmnt: it has a comment, and then
 * *pos = its place.
 */
short CAnalysis::SameCheck(short len, int hasCmnt, int subst, short *pos)
{
	unsigned short *const kohoHyoki = new unsigned short[HYOKI_BUF_LEN + 1];
	unsigned short *const newHyoki = new unsigned short[HYOKI_BUF_LEN + 1];

	if (!kohoHyoki || !newHyoki) {
		delete[] newHyoki;
		delete[] kohoHyoki;
		return 1;
	}

	const short res = SameCheckSub(kohoHyoki, newHyoki, len, hasCmnt, subst, pos);

	delete[] newHyoki;
	delete[] kohoHyoki;
	return res;
}

/*
 * With the two buffers for the written forms. In the candidates that are there already it also notes how much longer
 * the word can be with the same form (longerLen), and gives the number of the new word to one that was
 * learnt with another word or that is not from the dictionaries.
 */
short CAnalysis::SameCheckSub(unsigned short *kohoHyoki, unsigned short *newHyoki, short len, int hasCmnt, int subst,
    short *pos)
{
	short top;
	short fuzoHyokiLen;
	short size;
	short fuzoLen;
	const unsigned long hyokiNo = findHyokiNo;
	int diff;
	register short i;

	longerLen = 0;
	if (MaxTest(kohoCur) == -1)
		return -1;
	if (subst && *pos == 1 && engine->jikoho[0].hyokiNo & HYOKINO_SUBST
	    && engine->jikoho[0].hyokiSize == findHyokiLen * 2 && engine->jikoho[0].textPos == 0
	    && ((unsigned long)engine->jikohoText & 1) == 0
	    && ystrcmp_w(findHyoki, (unsigned short *)&engine->jikohoText[engine->jikoho[0].textPos]) >= 0)
		return 0;

	/* The written forms are compared with the attached words. */
	mstrcpy_w(newHyoki, findHyoki);
	top = start + answerPos;
	fuzoHyokiLen = 0;
	if (yomiEnd - len > 0)
		fuzoHyokiLen = Yomi2Hyoki(&yomi[top + len], yomiEnd - len, &newHyoki[findHyokiLen],
		    HYOKI_BUF_LEN - 1 - findHyokiLen, 1, 0);
	newHyoki[findHyokiLen + fuzoHyokiLen] = 0;

	for (i = subst ? *pos : 0; i < engine->jikohoNum; i++) {
		if (hasCmnt && !subst && pos)
			*pos = i;
		else if (subst && *pos < i && !(engine->jikoho[i].hyokiNo & HYOKINO_SUBST))
			return 1;

		if (findHyokiLen > 0 && engine->jikoho[i].hyokiSize) {
			if (newHyoki[0]
			    != (unsigned short)(*(engine->jikohoText + engine->jikoho[i].textPos)
			        | (*(engine->jikohoText + engine->jikoho[i].textPos + 1) << 8)))
				continue;
		} else {
			/* An empty form has no first character. */
		}
		size = engine->jikoho[i].hyokiSize;
		fuzoLen = engine->jikoho[i].fuzoLen;
		CopyUchar2Wchar(size / 2, &engine->jikohoText[engine->jikoho[i].textPos], kohoHyoki);
		kohoHyoki[size / 2] = 0;
		if (!subst && !(engine->jikoho[i].hyokiNo & HYOKINO_SUBST) && fuzoLen != yomiEnd - len
		    && yystrcmp_w(findHyoki, kohoHyoki) == 0) {
			if (fuzoLen > yomiEnd - len) {
				diff = fuzoLen - (yomiEnd - len);
				if (engine->jikoho[i].longerLen < diff)
					engine->jikoho[i].longerLen = diff;
			} else {
				diff = yomiEnd - len - fuzoLen;
				if (longerLen < diff)
					longerLen = diff;
			}
		}
		fuzoHyokiLen = 0;
		if (fuzoLen > 0)
			fuzoHyokiLen = Yomi2Hyoki(&yomi[top + (yomiEnd - fuzoLen)], fuzoLen, &kohoHyoki[size / 2],
			    HYOKI_BUF_LEN - 1 - size / 2, 1, 0);
		kohoHyoki[size / 2 + fuzoHyokiLen] = 0;
		if (yystrcmp_w(newHyoki, kohoHyoki) != 0)
			continue;

		if (findHyokiNo == HYOKINO_MITOUROKU)
			return 0;
		if (!subst && !(engine->jikoho[i].hyokiNo & HYOKINO_SUBST) && size != findHyokiLen * 2) {
			if (size < findHyokiLen * 2) {
				diff = fuzoLen - (yomiEnd - len);
				if (engine->jikoho[i].longerLen < diff)
					engine->jikoho[i].longerLen = diff;
			} else {
				diff = yomiEnd - len - fuzoLen;
				if (longerLen < diff)
					longerLen = diff;
			}
		}
		if (size == findHyokiLen * 2) {
			if (subst) {
				if (i == *pos)
					return 0;
				if (engine->jikoho[i].hyokiNo & HYOKINO_SUBST)
					return 0;
				return 1;
			} else if (hasCmnt) {
				if (engine->jikoho[i].hyokiNo & HYOKINO_SUBST)
					return 1;
				/* The second test is redundant as written. */
				if (engine->jikoho[i].hyokiNo & HYOKINO_CMNT
				    && !(engine->jikoho[i].hyokiNo & HYOKINO_SUBST) && i > 0) {
					/* It has its comments already. */
				}
			} else {
				if (engine->jikoho[i].hyokiNo & HYOKINO_SUBST)
					return 1;
				if ((engine->jikoho[i].hyokiNo & HYOKINO_LRN_KAKARI && !(hyokiNo & HYOKINO_LRN_KAKARI))
				    || (engine->jikoho[i].hyokiNo & HYOKINO_NO_TANGO && !(hyokiNo & HYOKINO_NO_TANGO)))
					engine->jikoho[i].hyokiNo = hyokiNo;
				/*
				 * The word of the dictionaries takes the place of the one that was made from the
				 * reading.
				 */
				if (engine->jikoho[i].hyokiNo & HYOKINO_MITOUROKU && !(hyokiNo & HYOKINO_MITOUROKU)) {
					engine->jikoho[i].hyokiNo = hyokiNo;
					m0string(engine->jikoho[i].hinsi, sizeof(engine->jikoho[i].hinsi));
					copynum(HINSI_ANL_SIZE, findHinsi, engine->jikoho[i].hinsi);
					engine->jikoho[i].hinsi[HINPOS_MEISHI] &= findHinsiMask[HINPOS_MEISHI];
					engine->jikoho[i].hinsi[HINPOS_FUKUSHI] &= findHinsiMask[HINPOS_FUKUSHI];
					engine->jikoho[i].hinsi[HINPOS_DOSHI] &= findHinsiMask[HINPOS_DOSHI];
					if (!(hyokiNo & HYOKINO_NO_WORD) && kohoCur < KOHO_GROUP) {
						engine->jikoho[i].route = koho[kohoCur].route;
						engine->jikoho[i].katuGobiLen = koho[kohoCur].partLen[KOHOPART_GOBI]
						    - koho[kohoCur].partLen[KOHOPART_WORD];
						if (koho[kohoCur].hinsi[HINPOS_DOSHI]
						    || koho[kohoCur].hinsi[HINPOS_FUKUSHI]
						        & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI))
							engine->jikoho[i].hinsi[HINPOS_KATUYOU] =
							    koho[kohoCur].hinsi[HINPOS_KATUYOU];
					}
				}
			}
			return 0;
		}
	}
	return 1;
}

/*
 * Adds the word found and, if the user wants them, its full-width and half-width forms. len: of the word, in the
 * reading.
 */
int CAnalysis::ZzbufWrite(short len, int hasCmnt, int subst, short *pos, const unsigned short *cmnt)
{
	int i;
	const unsigned long hyokiNo = findHyokiNo;
	short res;

	if (ZzbufWriteSub(len, hasCmnt, subst, pos, cmnt) == -1)
		return -1;
	if (findHyokiNo & HYOKINO_SUUSI)
		return 0;
	if (IsKakkoYomi(yomi, len)
	    || (IsKigouYomi(yomi, len)
	        && (yomiEnd == 1 || (yomiEnd == 2 && engine->jikoho[0].fuzoLen == 1 && KutouCheck(yomi[1]) == 1))))
		return 0;
	for (i = 0; i < len; i++) {
		if (yomiAttr[i] & YOMI_FIXED)
			return 0;
	}

	if (makeZenHanHyoki(1, findHyoki, &findHyokiLen)) {
		if (!subst) {
			if (!(findHyokiNo & HYOKINO_NO_TANGO))
				findHyokiNo = HYOKINO_MITOUROKU;
			findHinsi[HINPOS_AUTO] = ANLHIN_AUTO_MITOROKU;
		}
		res = ZzbufWriteSub(len, 0, subst, pos, 0);
		findHyokiNo = hyokiNo;
		if (res == -1)
			return -1;
	}
	if (makeZenHanHyoki(0, findHyoki, &findHyokiLen)) {
		if (!subst) {
			if (!(findHyokiNo & HYOKINO_NO_TANGO))
				findHyokiNo = HYOKINO_MITOUROKU;
			findHinsi[HINPOS_AUTO] = ANLHIN_AUTO_MITOROKU;
		}
		res = ZzbufWriteSub(len, 0, subst, pos, 0);
		findHyokiNo = hyokiNo;
		if (res == -1)
			return -1;
	}
	return 0;
}

/*
 * Adds the word found, if it is not there yet. The strings go to the end of jikohoText, the entry to its place in
 * jikoho.
 */
int CAnalysis::ZzbufWriteSub(short len, int hasCmnt, int subst, short *pos, const unsigned short *cmnt)
{
	short newPos;
	short i;
	short cmntLen;
	const unsigned long hyokiNo = (long)findHyokiNo | (subst ? HYOKINO_SUBST : 0);
	short no;

	longerLen = 0;
	if (SameCheck(len, hasCmnt, subst, pos) != 1)
		return 0;
	if (cmnt && (hasCmnt || subst))
		cmntLen = mstrlen_w(cmnt);
	else
		cmntLen = 0;
	if (engine->jikohoNum >= JIKOHOTBL_MAX
	    || engine->jikohoTextSize + (findHyokiLen + cmntLen + 1) * 2 >= sizeof(engine->jikohoText) - 2)
		return -1;

	engine->jikoho[engine->jikohoNum].textPos = engine->jikohoTextSize;
	engine->jikoho[engine->jikohoNum].hyokiSize = findHyokiLen * 2;
	CopyWchar2Uchar(findHyokiLen, findHyoki, &engine->jikohoText[engine->jikohoTextSize]);
	engine->jikohoTextSize += findHyokiLen * 2;
	if ((engine->jikoho[engine->jikohoNum].cmntLen = cmntLen) != 0) {
		CopyWchar2Uchar(cmntLen, cmnt, &engine->jikohoText[engine->jikohoTextSize]);
		engine->jikohoTextSize += cmntLen * 2;
	}
	engine->jikoho[engine->jikohoNum].imiSize = 0;
	if (findImi.size && engine->jikohoTextSize + findImi.size <= sizeof(engine->jikohoText) - 2) {
		engine->jikoho[engine->jikohoNum].imiSize = findImi.size;
		copynum(findImi.size, findImi.imi, &engine->jikohoText[engine->jikohoTextSize]);
		engine->jikohoTextSize += findImi.size;
	}
	if (findBunya.size) {
		engine->jikoho[engine->jikohoNum].bunyaSize = findBunya.size;
		copynum(findBunya.size, findBunya.bunya, engine->jikoho[engine->jikohoNum].bunya);
	} else {
		engine->jikoho[engine->jikohoNum].bunyaSize = 0;
	}
	engine->jikoho[engine->jikohoNum].time = findTime;
	engine->jikoho[engine->jikohoNum].hyokiSize = (unsigned char)findHyokiLen * 2; /* redundant as written */
	engine->jikoho[engine->jikohoNum].fuzoLen = yomiEnd - len;
	engine->jikoho[engine->jikohoNum].hyokiNo = hyokiNo;
	engine->jikoho[engine->jikohoNum].kakari = kakariKoho;
	m0string(engine->jikoho[engine->jikohoNum].hinsi, sizeof(engine->jikoho[engine->jikohoNum].hinsi));
	copynum(HINSI_ANL_SIZE, findHinsi, engine->jikoho[engine->jikohoNum].hinsi);
	if (hyokiNo != HYOKINO_MITOUROKU) {
		engine->jikoho[engine->jikohoNum].hinsi[HINPOS_MEISHI] &= findHinsiMask[HINPOS_MEISHI];
		engine->jikoho[engine->jikohoNum].hinsi[HINPOS_FUKUSHI] &= findHinsiMask[HINPOS_FUKUSHI];
		engine->jikoho[engine->jikohoNum].hinsi[HINPOS_DOSHI] &= findHinsiMask[HINPOS_DOSHI];
	}
	engine->jikoho[engine->jikohoNum].longerLen = longerLen;
	engine->jikoho[engine->jikohoNum].route = KOHOROUTE_TAIGEN;
	engine->jikoho[engine->jikohoNum].katuGobiLen = 0;
	if (!(hyokiNo & HYOKINO_NO_WORD) && (no = kohoCur) < KOHO_GROUP) {
		engine->jikoho[engine->jikohoNum].route = koho[no].route;
		engine->jikoho[engine->jikohoNum].katuGobiLen =
		    koho[no].partLen[KOHOPART_GOBI] - koho[no].partLen[KOHOPART_WORD];
		if (koho[no].hinsi[HINPOS_DOSHI] || koho[no].hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI))
			engine->jikoho[engine->jikohoNum].hinsi[HINPOS_KATUYOU] = koho[no].hinsi[HINPOS_KATUYOU];
	}

	newPos = GetKohoPos(len, subst, pos);
	if (hasCmnt && !subst)
		*pos = newPos;
	if (newPos != engine->jikohoNum) {
		HTBL tmp;

		tmp = engine->jikoho[engine->jikohoNum];
		for (i = engine->jikohoNum - 1; i >= newPos; i--)
			engine->jikoho[i + 1] = engine->jikoho[i];
		engine->jikoho[newPos] = tmp;
	}
	engine->jikohoNum++;
	return 0;
}

/*
 * The place of a new candidate, that has been written after the last one: by the time when the word was used, but if
 * the text is of names the proper nouns (koyuu meisi) of the kind of the first candidate go before the others. The
 * words of a comment go after the one with the comment.
 */
short CAnalysis::GetKohoPos(short len, int subst, const short *pos)
{
	short n = engine->jikohoNum;
	const short top = engine->jikohoNum > 1 && engine->jikoho[0].hyokiNo & HYOKINO_SUBST ? 2 : 1;

	if (subst) {
		for (n = *pos + 1; n < engine->jikohoNum; n++) {
			if (!(engine->jikoho[n].hyokiNo & HYOKINO_SUBST))
				break;
		}
	} else if (engine->henkanMode != HENKANMODE_FUKUGO) {
		if (findTime && engine->jikoho[engine->jikohoNum - 1].time < findTime) {
			for (n = top; n < engine->jikohoNum && engine->jikoho[n].time >= findTime; n++)
				;
		}
	} else {
		unsigned char skipKoyu = 0; /* the names to go after, whatever their time is, */
		unsigned char sameKoyu = 0; /* and those to go among */
		unsigned char fuzoLen = engine->jikoho[0].fuzoLen;

		if (fuzoLen == (unsigned char)(yomiEnd - len)) {
			if (engine->fukugoKind == FUKUGO_JINMEI) {
				if (engine->jikoho[0].hinsi[HINPOS_KOYU] & ANLHIN_KOYU_SEI) {
					if (findHinsi[HINPOS_KOYU] & ANLHIN_KOYU_SEI) {
						skipKoyu = 0; /* redundant as written; the same below for each 0 */
						sameKoyu = ANLHIN_KOYU_SEI;
					} else if (findHinsi[HINPOS_KOYU] & ANLHIN_KOYU_MEI
					    || findHinsi[HINPOS_KOYU] & ANLHIN_KOYU_HOKA) {
						skipKoyu = ANLHIN_KOYU_SEI;
						sameKoyu = ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA;
					} else {
						skipKoyu = ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA;
						sameKoyu = 0;
					}
				} else if (engine->jikoho[0].hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MEI) {
					if (findHinsi[HINPOS_KOYU] & ANLHIN_KOYU_MEI) {
						skipKoyu = 0;
						sameKoyu = ANLHIN_KOYU_MEI;
					} else if (findHinsi[HINPOS_KOYU] & ANLHIN_KOYU_SEI
					    || findHinsi[HINPOS_KOYU] & ANLHIN_KOYU_HOKA) {
						skipKoyu = ANLHIN_KOYU_MEI;
						sameKoyu = ANLHIN_KOYU_SEI | ANLHIN_KOYU_HOKA;
					} else {
						skipKoyu = ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA;
						sameKoyu = 0;
					}
				} else if (engine->jikoho[0].hinsi[HINPOS_KOYU] & ANLHIN_KOYU_HOKA) {
					if (findHinsi[HINPOS_KOYU]
					    & (ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA)) {
						skipKoyu = 0;
						sameKoyu = ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA;
					} else {
						skipKoyu = ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA;
						sameKoyu = 0;
					}
				}
			} else if (engine->fukugoKind == FUKUGO_CHIMEI) {
				if (engine->jikoho[0].hinsi[HINPOS_KOYU] & ANLHIN_KOYU_CHIMEI) {
					if (findHinsi[HINPOS_KOYU] & ANLHIN_KOYU_CHIMEI) {
						skipKoyu = 0;
						sameKoyu = ANLHIN_KOYU_CHIMEI;
					} else {
						skipKoyu = ANLHIN_KOYU_CHIMEI;
						sameKoyu = 0;
					}
				}
			} else if (engine->fukugoKind == FUKUGO_ALL) {
				if (engine->jikoho[0].hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MASK) {
					if (findHinsi[HINPOS_KOYU] & ANLHIN_KOYU_MASK) {
						skipKoyu = 0;
						sameKoyu = ANLHIN_KOYU_MASK;
					} else {
						skipKoyu = ANLHIN_KOYU_MASK;
						sameKoyu = 0;
					}
				}
			}

			if (!sameKoyu) {
				if (engine->jikoho[engine->jikohoNum - 1].fuzoLen != fuzoLen
				    || (findTime && engine->jikoho[engine->jikohoNum - 1].time < findTime)) {
					n = top;
					if (skipKoyu) {
						while (n < engine->jikohoNum
						    && engine->jikoho[n].hinsi[HINPOS_KOYU] & skipKoyu
						    && engine->jikoho[n].fuzoLen == fuzoLen)
							n++;
					}
					while (n < engine->jikohoNum && engine->jikoho[n].time >= findTime
					    && engine->jikoho[n].fuzoLen == fuzoLen)
						n++;
				}
			} else {
				n = top;
				if (skipKoyu) {
					while (n < engine->jikohoNum && engine->jikoho[n].hinsi[HINPOS_KOYU] & skipKoyu
					    && engine->jikoho[n].fuzoLen == fuzoLen)
						n++;
				}
				while (n < engine->jikohoNum && engine->jikoho[n].hinsi[HINPOS_KOYU] & sameKoyu
				    && engine->jikoho[n].time >= findTime && engine->jikoho[n].fuzoLen == fuzoLen)
					n++;
			}
		} else if (findTime && engine->jikoho[engine->jikohoNum - 1].time < findTime) {
			n = top;
			while (n < engine->jikohoNum && engine->jikoho[n].fuzoLen == fuzoLen)
				n++;
			while (n < engine->jikohoNum && engine->jikoho[n].time >= findTime)
				n++;
		}
	}
	/* Not between a word and those of its comment. */
	for (; n < engine->jikohoNum; n++) {
		if (!(engine->jikoho[n].hyokiNo & HYOKINO_SUBST))
			break;
	}
	return n;
}

/*
 * Puts the candidates of the analysis that take all the reading in kohoOrder, and removes the others. Returns the
 * length of the longest word.
 */
short CAnalysis::SortKoho()
{
	KHTBL *kh;
	short i;
	short len;
	short maxLen;
	unsigned char *order = kohoOrder;
	short num;

	mstring(order, KOHO_GROUP, KOHOLIST_END);
	maxLen = 0;
	num = 0;
	for (i = KOHO_GROUP - 1; i >= 0; i--) {
		kh = &koho[i];
		if (kh->len < yomiEnd) {
			kh->Clear();
			continue;
		}
		len = kh->partLen[KOHOPART_WORD];
		if (len > maxLen)
			maxLen = len;
		order[num] = i;
		num++;
	}
	kohoNum = num;
	return maxLen;
}

/*
 * Changes a written form as CConvertEngine::zenHanKoho says: to full-width characters (zenkaku) or to half-width ones
 * (hankaku). Returns 1 if there is something new.
 */
int CAnalysis::makeZenHanHyoki(int zen, unsigned short *hyoki, short *len)
{
	int c;
	int n;
	int changed;
	unsigned long flags = 0;
	unsigned char symbols[UNITY_SYMBOL_MAX + 2];
	unsigned char none = 0;
	const unsigned char *zenSymbols = &none;
	const unsigned char *hanSymbols = &none;
	short outLen;
	unsigned short *buf = 0;
	int ok = 1;

	if (!engine->zenHanKoho)
		return 0;

	unsigned short *kinds = new unsigned short[UNITY_BUF_LEN];
	const unsigned long kind = engine->GetUCSStringAttribute(UCSATTR_KIND, hyoki, *len, kinds);

	delete[] kinds;

	n = 0;
	for (c = ' '; c < '0'; c++)
		symbols[n++] = c;
	for (c = ':'; c <= '@'; c++)
		symbols[n++] = c;
	for (c = '['; c <= '`'; c++)
		symbols[n++] = c;
	for (c = '{'; c <= '}'; c++)
		symbols[n++] = c;
	symbols[n++] = '~';
	for (c = KANA_KUTEN; c <= KANA_NAKATEN; c++)
		symbols[n++] = c;
	symbols[n] = 0;

	if (zen) {
		if (!engine->unityOn || !(engine->unityFlags & UNITY_KANA_HAN))
			flags |= engine->zenHanKoho & UNITY_KANA_ZEN;
		flags |= engine->zenHanKoho & UNITY_ALPHA_ZEN;
		flags |= engine->zenHanKoho & UNITY_DIGIT_ZEN;
		if (engine->zenHanKoho & UNITY_SYMBOL_ZEN)
			zenSymbols = symbols;
	} else {
		if (!(kind & KIND_RARE_KATAKANA) && (!engine->unityOn || !(engine->unityFlags & UNITY_KANA_ZEN)))
			flags |= engine->zenHanKoho & UNITY_KANA_HAN;
		flags |= engine->zenHanKoho & UNITY_ALPHA_HAN;
		flags |= engine->zenHanKoho & UNITY_DIGIT_HAN;
		if (engine->zenHanKoho & UNITY_SYMBOL_HAN)
			hanSymbols = symbols;
	}
	if (!flags && !zenSymbols[0] && !hanSymbols[0])
		return 0;

	buf = new unsigned short[UNITY_BUF_LEN];
	changed = UCSZorHUnityString(hyoki, *len, buf, &outLen, UNITY_BUF_LEN - 1, engine->charRule, flags, hanSymbols,
	    zenSymbols);
	if (changed > 0) {
		if (engine->unityOn)
			ok = zenHanUnityHyoki(buf, &outLen);
		if (ok) {
			*len = outLen;
			buf[outLen] = 0;
			mstrcpy_w(hyoki, buf);
		}
	}
	delete[] buf;
	return changed > 0 && ok;
}

/*
 * Adds the forms that the user can give to the reading with a key after the conversion (ato-henkan). kinds: ATOKOHO_*;
 * keyTopKinds: KEYTOPKOHO_*, only when the keys give kana.
 */
int CAnalysis::atoHenkanMake(unsigned short kinds, unsigned short keyTopKinds)
{
	int i;
	unsigned char *str = yomi;
	int len = yomiEnd;
	unsigned char *romaji = engine->romaji;
	int romajiLen = engine->romajiPos[yomiEnd];
	int hasKana = 0;

	for (i = 0; i < len; i++) {
		if (yomiAttr[i] & YOMI_FIXED) /* redundant as written: Jikoho() has tested it */
			return 0;
		if (IS_KANA(str[i]))
			hasKana = 1;
		if (str[i] == KANA_NAKATEN || str[i] == KANA_KAGI_OPEN || str[i] == KANA_KAGI_CLOSE)
			hasKana = 1;
		if (len == 1 && (str[i] == KANA_KUTEN || str[i] == KANA_TOUTEN))
			hasKana = 1;
	}
	if (len > 1 && KutouCheck(yomi[len - 1]) == 1) {
		len--;
		romajiLen--;
	}
	if (len <= 0 || romajiLen <= 0)
		return 0;

	SET_MITOUROKU_NO();
	SET_MITOUROKU_HINSI();
	if (hasKana && kinds & ATOKOHO_HIRAGANA) {
		findHinsi[HINPOS_AUTO] = ANLHIN_AUTO_HIRA;
		if (!addAtoHenkanHyoki(YOMI_HIRAGANA, len, str, len))
			return -1;
	}
	if (hasKana && kinds & ATOKOHO_KATAKANA && (!engine->unityOn || !(engine->unityFlags & UNITY_KANA_HAN))) {
		findHinsi[HINPOS_AUTO] = ANLHIN_AUTO_KATA;
		if (!addAtoHenkanHyoki(YOMI_KATAKANA, len, str, len))
			return -1;
	}
	if (hasKana && kinds & ATOKOHO_KATAKANA_HAN && (!engine->unityOn || !(engine->unityFlags & UNITY_KANA_ZEN))) {
		findHinsi[HINPOS_AUTO] = ANLHIN_AUTO_KATA;
		if (!addAtoHenkanHyoki(YOMI_ALPHA, len, str, len))
			return -1;
	}
	if (kinds & ATOKOHO_ALPHA_ZEN) {
		findHinsi[HINPOS_AUTO] = ANLHIN_AUTO_EIJI;
		if (!addAtoHenkanHyoki(YOMI_KATAKANA, len, romaji, romajiLen)
		    || !addAtoHenkanHyoki(YOMI_KATAKANA | CAPITAL_FLAG(CAPITAL_SWAP), len, romaji, romajiLen)
		    || !addAtoHenkanHyoki(YOMI_KATAKANA | CAPITAL_FLAG(CAPITAL_FIRST), len, romaji, romajiLen)
		    || !addAtoHenkanHyoki(YOMI_KATAKANA | CAPITAL_FLAG(CAPITAL_WORDS), len, romaji, romajiLen))
			return -1;
	}
	if (kinds & ATOKOHO_ALPHA_HAN) {
		findHinsi[HINPOS_AUTO] = ANLHIN_AUTO_EIJI;
		if (!addAtoHenkanHyoki(YOMI_ALPHA, len, romaji, romajiLen)
		    || !addAtoHenkanHyoki(YOMI_ALPHA | CAPITAL_FLAG(CAPITAL_SWAP), len, romaji, romajiLen)
		    || !addAtoHenkanHyoki(YOMI_ALPHA | CAPITAL_FLAG(CAPITAL_FIRST), len, romaji, romajiLen)
		    || !addAtoHenkanHyoki(YOMI_ALPHA | CAPITAL_FLAG(CAPITAL_WORDS), len, romaji, romajiLen))
			return -1;
	}

	if (keyTopKinds) {
		unsigned char *keyTop = new unsigned char[UNITY_BUF_LEN];
		unsigned char *keyTopAttr = new unsigned char[UNITY_BUF_LEN];
		unsigned char *keyTopState = new unsigned char[UNITY_BUF_LEN];
		short keyTopLen;
		short changed;
		int ok = 1;
		int isKana = 0;

		if (engine->kanaInput)
			isKana = 1;
		if (isKana) {
			changed = engine->ChangeReadKeyTop(READKEY_SWAP, len, UNITY_BUF_LEN - 1, str, engine->yomiAttr,
			    engine->yomiState, &keyTopLen, keyTop, keyTopAttr, keyTopState);
			if (changed > 0) {
				ok = 1; /* redundant as written */
				findHyokiNo |= HYOKINO_NO_TANGO;
				findHinsi[HINPOS_AUTO] = 0;
				if (keyTopKinds & KEYTOPKOHO_ZEN
				    && !addAtoHenkanHyoki(YOMI_HIRAGANA, len, keyTop, keyTopLen))
					ok = 0;
				if (ok && keyTopKinds & KEYTOPKOHO_HAN
				    && !addAtoHenkanHyoki(YOMI_ALPHA, len, keyTop, keyTopLen))
					ok = 0;
			}
		}
		delete[] keyTopState;
		delete[] keyTopAttr;
		delete[] keyTop;
		if (!ok)
			return -1;
	}
	return 0;
}

/* flags: of ReadToStringW(); len: how much of the reading str stands for. Returns 0 if there is no more room. */
int CAnalysis::addAtoHenkanHyoki(unsigned long flags, short len, const unsigned char *str, short strLen)
{
	int ok = 1;
	short hyokiLen;
	unsigned short *hyoki = new unsigned short[181];

	hyokiLen = engine->ReadToStringW(flags, str, strLen, hyoki);
	if (zenHanUnityHyoki(hyoki, &hyokiLen)) {
		findHyokiLen = hyokiLen;
		mstrcpy_w(findHyoki, hyoki);
		/* The first test is redundant as written: ZzbufWriteSub() makes it too. */
		if (SameCheck(len, 0, 0, 0) == 1 && ZzbufWriteSub(len, 0, 0, 0, 0) == -1)
			ok = 0;
	}
	delete[] hyoki;
	return ok;
}

/* Gives to a written form the widths that the user wants for each kind of character. Returns 0 for an error. */
int CAnalysis::zenHanUnityHyoki(unsigned short *hyoki, short *len)
{
	if (engine->unityOn) {
		unsigned short *buf = new unsigned short[UNITY_BUF_LEN];
		short outLen;
		const int changed = engine->UCSZenOrHanUnityString(hyoki, *len, buf, &outLen, UNITY_BUF_LEN - 1);

		if (changed) {
			buf[outLen] = 0;
			*len = outLen;
			mstrcpy_w(hyoki, buf);
		}
		delete[] buf;
		if (changed < 0)
			return 0;
	}
	return 1;
}
