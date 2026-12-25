/*
 * CAnalysis: the parallel analysis (para) makes all the candidates (koho) of a phrase: it looks for the words of every
 * length that begin there, and then removes the candidates that cannot be followed by the rest of the reading.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "anltbl.h"
#include "hinsianl.h"
#include "kana.h"
#include "mstrlen.h"

#define PARA_YOMI_MAX 60 /* characters of the reading that are examined */

static void DropFuzo(KHTBL *kh, unsigned int num);

/*
 * Makes the candidates of the next phrase after answers[answerNum - 1], and chooses one: kohoNo, tangoC. Returns 0 if
 * the reading ends too early. With PARAMODE_NEXT it makes the list for the user instead, Jikoho(), and returns 0 too.
 */
int CAnalysis::ParaMake()
{
	short len;
	register short i;
	register short kinshi;

	kinshi = ParaKinshiSet(answerNum - 1);
	len = yomiEnd - start - answerPos > PARA_YOMI_MAX ? PARA_YOMI_MAX : yomiEnd - start - answerPos;
	if (len <= 0)
		return 1;
	readLenMax = len;
	kohoTop = (answerNum - 1) * KOHO_GROUP;
	kohoEnd = kohoTop + KOHO_GROUP;
	if (!KaiBun())
		return 0;
	if (engine->paraMode == PARAMODE_NEXT) {
		for (i = kohoTop; i < kohoEnd; i++)
			KillKoho(&koho[i]);
		return Jikoho();
	}
	uraSearch = 0;
	while (1) {
		const short no = answerNum - 1;

		mstring(kohoListC[no], KOHO_GROUP, KOHOLIST_END);
		kohoNo[no] = PickHyoki(PICKLEN_ANY, kinshi);
		if (kohoNo[no] != -1) {
			mstrcpy_w(tangoC[no].hyoki, findHyoki);
			tangoC[no].hyokiNo = findHyokiNo;
			copynum(HINTBL_SIZE, pickHinsi, hinsiC[no]);
			tangoC[no].imi = findImi;
			tangoC[no].bunya = findBunya;
			godanC[no] = pickGodan;
			copynum(kohoNum, kohoOrder, kohoListC[no]);
			/* The word is a counter: the numeral before it must be a word too, or another one is chosen. */
			if (koho[kohoNo[no]].affix & AFFIX_SUUSI && !JosusiChk(&koho[kohoNo[no]], 1)) {
				koho[kohoNo[no]].Clear();
				continue;
			}
		}
		break;
	}
	return 1;
}

/*
 * Tries the lengths of the phrase, one syllable more each time: YomiMake() leaves the candidates in koho. At the end it
 * begins again after a prefix, for its numeral, or after a numeral, for its counter, as long as there is another one.
 * Returns 0 if the reading ends too early, or before the end of the decided phrase.
 */
int CAnalysis::KaiBun()
{
	short pos;
	short found;
	register short i;
	register short max;

	if (start + answerPos + readLenMax < engine->komagireLen)
		return 0;
	if (answerPos > 0 && start + answerPos < engine->komagireLen)
		return 0;
retry:
	suusiResult = -2;
	unk_8394 = -2;
	found = 1;
	for (;;) {
		if (start + answerPos < engine->komagireLen && readLen == 0) {
			readLen = engine->komagireWordLen;
			readCount++;
			found = YomiMake();
			if (found == 0)
				return 1;
		}
		pos = start + answerPos + readLen;
		max = readLenMax - readLen + 1;
		for (i = 1;; i++) {
			if (Onsetu(pos, i) == 2) {
				readLen += i - 1;
				readCount++;
				found = YomiMake();
				break;
			} else if (i == max) {
				break;
			}
		}
		if (found == 0 && dicEnd == 1) {
			if (start + answerPos < engine->komagireLen)
				return 1;
			settogoLen = 0;
			settogoAffix = 0;
			if (engine->paraMode != PARAMODE_NEXT && engine->paraMode != PARAMODE_KUGIRI && SettouTest()) {
				settogoLen = readLen;
				readLen = 0;
				settogoAffix = affix;
				affix = 0;
			}
			if (JosusiTest())
				goto retry;
			if (settogoLen) {
				readLen = settogoLen;
				affix = settogoAffix;
				goto retry;
			}
			return 1;
		} else if (found >= 0 /* redundant as written; the same below */
		    && ((engine->paraMode == PARAMODE_ALL && i == max) || readLen >= DICYOMI_MAX)) {
			if (start + answerPos < engine->komagireLen) {
				if (pos < engine->komagireLen) { /* redundant as written */
				}
				return 1;
			}
			settogoLen = 0;
			settogoAffix = 0;
			if (SettouTest()) {
				settogoLen = readLen;
				readLen = 0;
				settogoAffix = affix;
				affix = 0;
			}
			if (JosusiTest())
				goto retry;
			if (settogoLen) {
				readLen = settogoLen;
				affix = settogoAffix;
				goto retry;
			}
			return 1;
		} else if (found >= 0 && i == max) {
			if (engine->paraMode == PARAMODE_STEP)
				return 0;
			if (engine->paraMode == PARAMODE_NEXT || engine->paraMode == PARAMODE_KUGIRI)
				return 1;
		}
	}
}

/*
 * Returns 1 if one of the candidates is a numeral (suusi) that has not been tried yet: the counters (josuusi) are to be
 * searched after it.
 */
int CAnalysis::JosusiTest()
{
	short pos;
	short top;
	short end;
	KHTBL *kh;
	register short i;
	register short result;

	result = 0;
	pos = start + answerPos;
	if (engine->paraMode != PARAMODE_NEXT && engine->paraMode != PARAMODE_KUGIRI) {
		for (i = kohoTop; i < kohoEnd; i++) {
			kh = &koho[i];
			if (kh->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI) {
				top = kh->partLen[KOHOPART_SETTOGO];
				end = kh->partLen[KOHOPART_WORD];
				if (engine->henkanMode == HENKANMODE_FUKUGO && engine->fukugoKind == FUKUGO_JINMEI
				    && !(yomiAttr[pos + top] & (YOMI_FIXED | YOMI_DIGIT)))
					continue;
				/*
				 * Of the numerals of one kana that are not digits only "ni" and "yo" can have a
				 * counter.
				 */
				if (end - top == 1 && !(yomiAttr[pos + top] & (YOMI_FIXED | YOMI_DIGIT))
				    && yomi[pos + top] != KANA_NI && yomi[pos + top] != KANA_YO)
					continue;
				if (affix & AFFIX_SUUSI && suusiLen >= end - top)
					continue;
				else if (affix & AFFIX_SETTOGO && !top)
					continue;
				else if (yomiAttr[pos + end] & (YOMI_FIXED | YOMI_DIGIT))
					continue;
				else if (settogoLen) {
					if (settogoLen < end - top) {
						/* It is longer than the prefix in its place. */
					} else {
						continue;
					}
				}
				result = 1;
				readLen = end;
				dicEnd = 0;
				affixed = 1;
				affix |= AFFIX_SUUSI;
				suusiLen = end - top;
				break;
			}
		}
	}
	return result;
}

/* Looks for the numeral of a phrase of the answer: it is left in findHyoki. */
int CAnalysis::ParaJosusi(KHTBL *kh)
{
	return JosusiChk(kh, 0);
}

/*
 * Whether there is a word for the numeral of a candidate; it is left in findHyoki. relative: 1 = the candidate is of
 * the phrase that is being made, 0 = of one of the answer, and `start` is at its numeral.
 */
int CAnalysis::JosusiChk(KHTBL *kh, short relative)
{
	short top;
	short end;
	register short found;

	dicGetCall = DICCALL_TANGO;
	findHyokiNo = 0;
	suusiCount = 0;
	m0string(findHinsiMask, HINTBL_SIZE);
	findHinsiMask[HINPOS_MEISHI] = ANLHIN_SUSHI;
	findHinsiMask[NUM_06] = HINSI6_ALONE;
	end = kh->suusiLen - 1;
	if (relative == 0) {
		top = 0;
	} else {
		top = kh->partLen[KOHOPART_SETTOGO];
		end += top;
	}
	if (ReadDic(top, end, relative) == 1)
		found = 1;
	else
		found = 0;
	return found;
}

/*
 * Shortens or removes a candidate that is probably a wrong division: by the characters after its end, by its numeral,
 * by its word (a stem alone goes away; with attached words, only the parts of speech that these can follow stay), by
 * the attached words, too many or of a wrong reading, by the end of the reading (PARAMODE_KUGIRI: only a candidate that
 * takes all of it stays) and by the decided phrase that is analysed again.
 */
void CAnalysis::KillKoho(KHTBL *kh)
{
	short pos;
	short cut;
	short i;
	unsigned char next;
	unsigned char last;
	unsigned char nextAttr;
	unsigned char lastAttr;
	register short end;

	pos = start + answerPos;
	end = kh->len + pos;
	/* The middle of a kana. */
	if (romajiPos[end] == -1 && end < yomiEnd)
		KohoShort(kh);
	CutMizen(kh);
	end = kh->len + pos;
	lastAttr = yomiAttr[end - 1];
	nextAttr = yomiAttr[end];
	if (end < yomiEnd && nextAttr == lastAttr) {
		last = yomi[end - 1];
		next = yomi[end];
		if (end > 0 && end == engine->komagireLen) /* the end of the decided phrase */
			goto endChecked;
		/* Characters that no phrase begins with. */
		if ((next == KANA_SMALL_TU || next == KANA_N || next == KANA_WO || next == KANA_SMALL_YU) && last != ','
		    && last != '.' && last != KANA_KUTEN && last != KANA_TOUTEN) {
			KohoShort(kh);
			end = kh->len + pos;
			last = yomi[end - 1];
			next = yomi[end];
		}
		/* The particle "yo" ends a sentence: there cannot be a kana after it. */
		if (kh->len != kh->partLen[KOHOPART_WORD] && (last == KANA_YO || last == KANA_SMALL_YO)
		    && next >= KANA_WO && next < KANA_WI) {
			KohoShort(kh);
			end = kh->len + pos;
			next = yomi[end];
		}
		/* "mo" before "no": the word is "mono". */
		if (kh->len - kh->partLen[KOHOPART_GOBI] == 1
		    && (kh->hinsi[HINPOS_DOSHI] || kh->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)
		    && !(kh->hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI) && last == KANA_MO && next == KANA_NO) {
			if (kh->partLen[KOHOPART_GOBI] == 2 && yomi[pos] == KANA_I && yomi[pos + 1] == KANA_I)
				goto endChecked;
			if (kh->partLen[KOHOPART_GOBI] == kh->partLen[KOHOPART_WORD]
			    && kh->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN)
				goto endChecked;
			KohoShort(kh);
			end = kh->len + pos;
			next = yomi[end];
		}
endChecked:
		if (kh->fuzoKind[0] == FUZOKIND_SYUU || kh->fuzoFlags[0] & FUZOFLAG_BEFORE_SIGN) {
			for (i = 0; i < MITTABL1_KOSU; i++) {
				if (next <= MitTabl1[i])
					break;
			}
			if (i < MITTABL1_KOSU && next == MitTabl1[i])
				goto signChecked;
			for (i = 0; i < MITTABL2_KOSU; i++) {
				if (next <= MitTabl2_Kuten[i])
					break;
			}
			if (i < MITTABL2_KOSU && next == MitTabl2_Kuten[i])
				goto signChecked;
			for (i = 0; i < MITTABL3_KOSU; i++) {
				if (next <= MitTabl3[i])
					break;
			}
			if (i < MITTABL3_KOSU && next == MitTabl3[i])
				goto signChecked;
			KohoShort(kh);
		}
signChecked:
		/* "womotu", "nomotu": the word is "motu". */
		if (yomi[end] == KANA_TU && yomi[end - 1] == KANA_MO
		    && (yomi[end - 2] == KANA_WO
		        || (yomi[end - 2] == KANA_NO && !(kh->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN)
		            && !(kh->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN)))
		    && kh->fuzoEnd[1])
			KohoShort(kh);
	}
	if (kh->suusiLen) {
		/* A close bracket is not a counter. */
		next = yomi[pos + kh->partLen[KOHOPART_SETTOGO] + kh->suusiLen];
		for (end = 0; end < sizeof(MigiTbl); end++) {
			if (next == MigiTbl[end]) {
				kh->Clear();
				goto end;
			}
		}
		if (kh->partLen[KOHOPART_SETTOGO]) {
			/* After the name of an era there is a year (nen). */
			i = kh->affix & AFFIX_SETTOGO;
			if ((i == SETTOGO_SYOUWA || i == SETTOGO_TAISYOU || i == SETTOGO_HEISEI || i == SETTOGO_MEIJI)
			    && next != KANA_NE) {
				kh->Clear();
				goto end;
			}
		}
		/* "sengo" is a word: after the war. */
		if (kh->suusiLen == 4 && yomi[pos] == KANA_SE && yomi[pos + 1] == KANA_N && yomi[pos + 2] == KANA_KO
		    && yomi[pos + 3] == KANA_DAKUTEN) {
			kh->Clear();
			goto end;
		}
	}
	if (kh->partLen[KOHOPART_GOBI] == kh->partLen[KOHOPART_WORD] && !kh->fuzoEnd[0]) {
		switch (kh->route & KOHOROUTE_MASK) {
		case KOHOROUTE_KATUYOU:
			if (kh->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN
			    || kh->hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI)) {
				kh->hinsi[HINPOS_FUKUSHI] =
				    kh->hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI);
				kh->hinsi[HINPOS_DOSHI] = kh->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN;
			} else if ((kh->hinsi[HINPOS_DOSHI] & (ANLHIN_SAHEN | ANLHIN_ZAHEN | ANLHIN_SAHEN2)
			               || kh->hinsi[HINPOS_DOSHI] & ANLHIN_KAHEN)
			    && kh->hinsi[HINPOS_KATUYOU] & ~(KATUYOU_MIZEN | KATUYOU_ONBIN | KATUYOU_GOKAN)) {
				/* It is a form of "suru" or of "kuru" that can end a phrase. */
			} else {
				kh->Clear();
				goto end;
			}
			break;
		case KOHOROUTE_TAIGEN:
			kh->hinsi[HINPOS_DOSHI] = 0;
			break;
		}
	}
	if (kh->route & KOHOROUTE_TAIGEN
	    && (kh->hinsi[HINPOS_DOSHI] & (ANLHIN_SAHEN | ANLHIN_ZAHEN)
	        || kh->hinsi[HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U)
	        || kh->hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI))
	    && kh->fuzoEnd[0]) {
		if (!kh->fuzoGokan) {
			kh->hinsi[HINPOS_FUKUSHI] =
			    kh->hinsi[HINPOS_FUKUSHI] & (unsigned char)~(ANLHIN_KEIDO | ANLHIN_KEIDO_TARI);
			kh->hinsi[HINPOS_DOSHI] = 0;
		} else if (kh->hinsi[HINPOS_GODAN + RENSETU_HINSI]
		    & (RENSETU_FUKUSHI | RENSETU_DOKURITU | RENSETU_MEISHI)) {
			kh->hinsi[HINPOS_DOSHI] = kh->hinsi[HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U);
		}
	}
	if (kh->fuzoEnd[0]) {
		cut = FuzoCut(kh);
		if (cut >= 0) {
			while ((short)(kh->len - kh->partLen[KOHOPART_WORD]) > cut)
				KohoShort(kh);
		}
		/* "itte" with two small "tu" */
		if (kh->partLen[KOHOPART_WORD] == 2 && kh->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI && yomi[pos] == KANA_I
		    && yomi[pos + 1] == KANA_SMALL_TU && yomi[pos + 2] == KANA_SMALL_TU && yomi[pos + 3] == KANA_TE) {
			kh->Clear();
			goto end;
		}
		/* "arana" */
		if (kh->partLen[KOHOPART_WORD] == 1 && kh->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN
		    && kh->hinsi[HINPOS_GODAN2] & ANLHIN_GODAN_RA && yomi[pos] == KANA_A && yomi[pos + 1] == KANA_RA
		    && yomi[pos + 2] == KANA_NA) {
			kh->Clear();
			goto end;
		}
		/* "yutta", "yutte" */
		if (kh->partLen[KOHOPART_WORD] == 1 && kh->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN
		    && kh->hinsi[HINPOS_GODAN2] & ANLHIN_GODAN_KA2 && yomi[pos] == KANA_YU
		    && yomi[pos + 1] == KANA_SMALL_TU && (yomi[pos + 2] == KANA_TA || yomi[pos + 2] == KANA_TE)) {
			kh->Clear();
			goto end;
		}
		if ((engine->henkanMode == HENKANMODE_FUKUGO && engine->fukugoKind == FUKUGO_JINMEI)
		    || (engine->henkanMode == HENKANMODE_FUKUGO && engine->fukugoKind == FUKUGO_ALL)) {
			/*
			 * Attached words that can be a given name, or "si" and one, are cut: "tositaka" (but for its
			 * "to"), "tokiyori", "sitakasi", "sitarou", "siteruyo", "siyou", "kana".
			 */
			end = kh->len + pos;
			if ((short)(kh->len - kh->partLen[KOHOPART_WORD]) >= 4) {
				if (yomi[end - 4] == KANA_TO && yomi[end - 3] == KANA_SI && yomi[end - 2] == KANA_TA
				    && yomi[end - 1] == KANA_KA) {
					while (end - pos - 3 < kh->len)
						KohoShort(kh);
				} else if (yomi[end - 4] == KANA_TO && yomi[end - 3] == KANA_KI
				    && yomi[end - 2] == KANA_YO && yomi[end - 1] == KANA_RI) {
					while (end - pos - 4 < kh->len)
						KohoShort(kh);
				} else if ((short)(kh->len - kh->partLen[KOHOPART_WORD]) >= 5
				    && kh->partLen[KOHOPART_GOBI] == kh->partLen[KOHOPART_WORD]
				    && ((yomi[end - 4] == KANA_SI && yomi[end - 3] == KANA_TA
				            && yomi[end - 2] == KANA_KA && yomi[end - 1] == KANA_SI)
				        || (yomi[end - 4] == KANA_SI && yomi[end - 3] == KANA_TA
				            && yomi[end - 2] == KANA_RO && yomi[end - 1] == KANA_U)
				        || (yomi[end - 4] == KANA_SI && yomi[end - 3] == KANA_TE
				            && yomi[end - 2] == KANA_RU && yomi[end - 1] == KANA_YO))) {
					while (end - pos - 4 < kh->len)
						KohoShort(kh);
				} else if (kh->partLen[KOHOPART_GOBI] == kh->partLen[KOHOPART_WORD]
				    && yomi[end - 3] == KANA_SI && yomi[end - 2] == KANA_YO
				    && yomi[end - 1] == KANA_U) {
					while (end - pos - 3 < kh->len)
						KohoShort(kh);
				}
			}
			end = kh->len + pos;
			if ((short)(kh->len - kh->partLen[KOHOPART_WORD]) >= 2 && yomi[end - 2] == KANA_KA
			    && yomi[end - 1] == KANA_NA)
				KohoShort(kh);
		}
	}
	if (engine->paraMode == PARAMODE_KUGIRI && kh->len < (unsigned char)yomiEnd) {
		kh->Clear();
		goto end;
	}
	if (pos + kh->len < engine->komagireLen) {
		kh->Clear();
		goto end;
	}
	if (engine->komagireMode != KOMAGIRE_FORCE && pos < engine->komagireLen
	    && pos + kh->len - 1 >= engine->komagireLen) {
		if (!IsTatinaoriFuzokugo(yomi + engine->komagireLen, kh->len + pos - engine->komagireLen)) {
			kh->Clear();
			goto end;
		} else if (IsTatinaoriException(kh, pos)) {
			kh->Clear();
			goto end;
		}
	}
end:;
}

/*
 * Whether what was typed after a decided phrase can be attached to it (tatinaori): 0 if it is more often a new phrase.
 */
int CAnalysis::IsTatinaoriFuzokugo(const unsigned char *str, short len)
{
	unsigned char c;
	short i;

	if (!(str[len - 1] >= KANA_WO && str[len - 1] < KANA_WI))
		len--;
	if (len < 2)
		return 1;
	c = str[0];
	for (i = 0; NoTatinaoriFuzoData[i].len; i++) {
		if (c > NoTatinaoriFuzoData[i].yomi[0])
			continue;
		else if (c < NoTatinaoriFuzoData[i].yomi[0])
			break;

		const short wordLen = NoTatinaoriFuzoData[i].len;
		short j;

		if ((wordLen < len && !(str[wordLen] == KANA_DAKUTEN || str[wordLen] == KANA_HANDAKUTEN))
		    || (wordLen == len && NoTatinaoriFuzoData[i].whole)) {
			for (j = 1; j < wordLen; j++) {
				if (str[j] != NoTatinaoriFuzoData[i].yomi[j])
					break;
			}
			if (j >= wordLen) {
				if (len >= 3 && str[0] == KANA_SI && str[1] == KANA_TA && str[2] == KANA_I)
					return 1;
				return 0;
			}
		}
	}
	if (len >= 2 /* redundant as written */ && str[0] == KANA_YO && str[1] == KANA_U
	    && engine->komagirePreKakari == KAKARI_RENTAI)
		return 0;
	return 1;
}

/*
 * Whether a candidate that goes on after the decided phrase is not to be made all the same: the user has already taken
 * these attached words away from the phrase, or with what stands before them another division is more likely.
 */
int CAnalysis::IsTatinaoriException(const KHTBL *kh, short pos)
{
	const short len = kh->len + pos - engine->komagireLen;
	const unsigned char *const str = &yomi[engine->komagireLen];
	const short fuzoLen = kh->len - kh->partLen[KOHOPART_GOBI];

	if (!engine->komagireDecEnable)
		return 0;
	if (IsInputEnd(kh, pos)) {
		if (!answers[answerNum - 1].len && SearchFuzoOut(&yomi[pos], len, &answers[answerNum - 1], kh))
			return 1;
		else
			return 0;
	}
	if (len >= 2 && str[0] == KANA_TA && !(len >= 2 /* redundant as written */ && str[1] == KANA_DAKUTEN)
	    && engine->komagirePreKakari == KAKARI_RENYOU)
		return 1;
	if (len == 1) {
		if (str[0] == KANA_NO && fuzoLen - len > 0 && str[-1] == KANA_TE) /* "te|no" */
			return 1;
	} else if (len == 2) {
		if (str[0] == KANA_TE && str[1] == KANA_DAKUTEN) {
			if (fuzoLen - len >= 2 && str[-2] == KANA_KA && str[-1] == KANA_RA) /* "kara|de" */
				return 1;
		} else if (str[0] == KANA_KA && str[1] == KANA_DAKUTEN) {
			if ((fuzoLen - len > 0 && str[-1] == KANA_TO) || str[-1] == KANA_MO) /* "to|ga", "mo|ga" */
				return 1;
		}
	}
	return 0;
}

/* Whether the reading, or its sentence, ends after a candidate. */
int CAnalysis::IsInputEnd(const KHTBL *kh, short pos)
{
	short i;
	const unsigned char last = yomi[pos + kh->len - 1];
	const unsigned char next = yomi[pos + kh->len];

	if (yomiEnd <= pos + kh->len || yomiAttr[pos + kh->len] & YOMI_FIXED)
		return 1;
	for (i = 0; i < MITTABL2_KOSU; i++) {
		if (last == MitTabl2_Kuten[i] || next == MitTabl2_Kuten[i])
			return 1;
	}
	for (i = 0; i < MITTABL1_KOSU; i++) {
		if (next == MitTabl1[i])
			return 1;
	}
	for (i = 0; i < MITTABL3_KOSU; i++) {
		if (next == MitTabl3[i])
			return 1;
	}
	return 0;
}

/*
 * Drops from the end of a candidate the attached words after which another one must follow, for example the form of a
 * verb before a negation (mizen). Returns 1 if the candidate is removed, because its ending is a form of this sort.
 */
int CAnalysis::CutMizen(KHTBL *kh)
{
	short i;
	short result;

	result = 0;
	if (kh->fuzoEnd[0]) {
		for (i = 0; i < 4; i++) {
			if (!(kh->fuzoEnd[i] & FUZOEND_NOT_END))
				break;
		}
		if (i > 0)
			DropFuzo(kh, i);
	}
	if (!kh->fuzoEnd[0] && kh->route & KOHOROUTE_KATUYOU
	    && ((kh->hinsi[HINPOS_KATUYOU] & ~(KATUYOU_ONBIN | KATUYOU_GOKAN)) == KATUYOU_MIZEN
	        || (kh->hinsi[HINPOS_KATUYOU] & ~(KATUYOU_ONBIN | KATUYOU_GOKAN)) == KATUYOU_KATEI
	        || ((kh->hinsi[HINPOS_DOSHI] || kh->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO
	                || kh->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO_TARI)
	            && kh->hinsi[HINPOS_KATUYOU] & KATUYOU_ONBIN))) {
		kh->Clear();
		result++;
	}
	return result;
}

/* Returns how many of the characters after the word of a candidate can stay, if LongFuzo has them, or -1. */
int CAnalysis::FuzoCut(KHTBL *kh)
{
	unsigned char str[144];
	register short i;
	register short wordLen;

	wordLen = kh->partLen[KOHOPART_WORD];
	for (i = 0; i + wordLen < kh->fuzoEnd[0]; i++)
		str[i] = yomi[start + answerPos + wordLen + i];
	str[i] = 0;
	for (i = 0; i < LONGFUZO_KOSU; i++) {
		if (!yystrcmp(LongFuzo[i], str))
			return ShortFuzo[i];
	}
	return -1;
}

/*
 * Drops the last attached word of a candidate, and those before it that cannot be the last one. A candidate without
 * attached words is removed.
 */
void CAnalysis::KohoShort(KHTBL *kh)
{
	if (!kh->fuzoEnd[0]) {
		kh->Clear();
	} else {
		DropFuzo(kh, 1);
		if (!kh->fuzoEnd[0]) {
			if (kh->route & KOHOROUTE_KATUYOU) {
				kh->fuzoKind[0] = kh->hinsi[HINPOS_KATUYOU];
				CutMizen(kh);
			}
		} else {
			CutMizen(kh);
		}
	}
}

/* Drops the last num attached words of a candidate: the longest of the lengths that it can have. */
static void DropFuzo(KHTBL *kh, unsigned int num)
{
	unsigned int i;

	if (!num)
		return;
	kh->fuzoNum = kh->fuzoNum - num;
	copynum(4 - num, &kh->fuzoEnd[num], kh->fuzoEnd);
	copynum(4 - num, &kh->fuzoKind[num], kh->fuzoKind);
	copynum(4 - num, &kh->fuzoFlags[num], kh->fuzoFlags);
	for (i = 0; i < num; i++) {
		kh->fuzoEnd[3 - i] = 0;
		kh->fuzoKind[3 - i] = 0;
		kh->fuzoFlags[3 - i] = 0;
	}
	if (kh->route & KOHOROUTE_TAIGEN || kh->route & KOHOROUTE_DOKURITU) {
		for (i = 0; i < num; i++) {
			copynum(3, kh->fuzoHinsi[0], &kh->hinsi[HINPOS_GODAN]);
			copynum(6, kh->fuzoHinsi[1], kh->fuzoHinsi[0]);
			m0string(kh->fuzoHinsi[2], 3);
		}
	}
	kh->len = kh->fuzoEnd[0] ? kh->fuzoEnd[0] & FUZOEND_LEN : kh->partLen[KOHOPART_GOBI];
}
