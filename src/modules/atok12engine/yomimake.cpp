/*
 * CAnalysis: the words that the dictionaries have for a reading become the candidates (koho) of the phrase that is
 * being made.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "anltbl.h"
#include "kana.h"
#include "mstrlen.h"

/* The kind of KohoWrite(). */
#define KOHOWRITE_HENKAKU 0 /* a verb whose stem changes too: "kuru", "suru" */
#define KOHOWRITE_WORD 1
#define KOHOWRITE_GOBI 2  /* the candidate kohoCur with its ending */
#define KOHOWRITE_AFFIX 3 /* the word after a prefix or a numeral */

/*
 * Examines the first readLen characters of the phrase, prefix and numeral included: the words with this reading become
 * new candidates, and those that are there already are tried with the endings and the attached words that end here.
 * Returns how many candidates can go on, plus one if the dictionaries have only longer words that begin so.
 */
int CAnalysis::YomiMake()
{
	KHTBL *kh;
	short i;
	short found;
	short num;
	short affixLen;
	register short attr;

	num = 0;
	affixLen = 0;
	if (affix & AFFIX_SUUSI)
		affixLen = suusiLen;
	if (affix & AFFIX_SETTOGO)
		affixLen += ToYomiLn[(affix & AFFIX_SETTOGO) - 1];
	dicYomiStart = start + answerPos + affixLen;
	dicYomiEnd = start + answerPos + readLen - 1;
	attr = AtrCheck(YOMI_FIXED);
	if (attr == ATRCHK_MIXED || attr == ATRCHK_HEAD) {
		if (engine->paraMode != PARAMODE_KUGIRI) {
			dicEnd = 1;
			if (attr == ATRCHK_MIXED)
				return 0;
		}
	}
	if (KutouCheck(yomi[dicYomiEnd]) || dicYomiEnd - dicYomiStart >= DICYOMI_MAX)
		dicEnd = 1;
	if (!dicEnd) {
		m0string(dicHinsi, HINTBL_SIZE);
		dicGetCall = DICCALL_HINSI;
		if (start + answerPos < engine->komagireLen && readLen != engine->komagireWordLen)
			found = -1;
		else
			found = ReadDic(affixLen, readLen - 1, 1);
		if (found == 0 || engine->paraMode == PARAMODE_NEXT)
			tangokan = 0;
		if (found > 0) {
			KohoMake(KOHOMAKE_WORD);
			if (!affixLen)
				plainLen = readLen;
		} else if (found == 0) {
			num++;
		} else if (found == -1) {
			dicEnd = 1;
		}
	}
	/* What was typed as it is cannot be attached to a word that ends before it. */
	if (attr == ATRCHK_ALL) {
		for (kohoCur = kohoTop; kohoCur < kohoEnd; kohoCur++) {
			if (koho[kohoCur].parsedLen < readLen)
				koho[kohoCur].state = KOHOSTATE_DONE;
		}
	}
	if (attr == ATRCHK_NONE || attr == ATRCHK_HEAD) {
		for (kohoCur = kohoTop; kohoCur < kohoEnd; kohoCur++) {
			kh = &koho[kohoCur];
			if (kh->state & (KOHOSTATE_GOBI | KOHOSTATE_FUZO) && kh->parsedLen < readLen) {
				kh->parsedLen = readLen;
				if (kh->state == KOHOSTATE_GOBI)
					ParseKatuGobi(kh, &yomi[start + answerPos]);
				else if (kh->state == KOHOSTATE_FUZO)
					ParseFuzokugo(kh, &yomi[start + answerPos]);
			}
		}
	}
	for (i = kohoTop; i < kohoEnd; i++) {
		if (koho[i].state & (KOHOSTATE_GOBI | KOHOSTATE_FUZO))
			num++;
	}
	return num;
}

/*
 * Makes the candidates of the word that the dictionaries have just given, one for each way in which it can go on; or
 * that of the word kohoCur with the ending found after it. step: KOHOMAKE_*.
 */
void CAnalysis::KohoMake(short step)
{
	if (step == KOHOMAKE_WORD) {
		/* The words that stand alone, and the single characters. */
		if (affixed == 0
		    && (dicHinsi[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI || dicHinsi[HINPOS_FUKUSHI] & ANLHIN_SETSUZOKUSHI
		        || dicHinsi[HINPOS_FUKUSHI] & ANLHIN_KANDOSHI
		        || dicHinsi[HINPOS_MEISHI] & (ANLHIN_SETTOGO | ANLHIN_KANSUSHI))) {
			kohoCur = KohoWrite(KOHOWRITE_WORD, KOHOSTATE_FUZO, KOHOROUTE_DOKURITU);
			koho[kohoCur].hinsi[HINPOS_FUKUSHI] = koho[kohoCur].hinsi[HINPOS_FUKUSHI]
			    & (ANLHIN_RENTAISHI | ANLHIN_SETSUZOKUSHI | ANLHIN_KANDOSHI);
			koho[kohoCur].hinsi[HINPOS_MEISHI] =
			    koho[kohoCur].hinsi[HINPOS_MEISHI] & (ANLHIN_SETTOGO | ANLHIN_KANSUSHI);
		}
		if (affixed == 0 && dicHinsi[HINPOS_FUKUSHI] & ANLHIN_TANKANJI) {
			kohoCur = KohoWrite(KOHOWRITE_WORD, KOHOSTATE_FUZO, KOHOROUTE_DOKURITU);
			koho[kohoCur].hinsi[HINPOS_FUKUSHI] = koho[kohoCur].hinsi[HINPOS_FUKUSHI] & ANLHIN_TANKANJI;
		}
		/*
		 * The verbs. The stem of one of one step (ichidan) is a form already. The test of affix is redundant
		 * as written: there are only SETTOGO_KOSU prefixes.
		 */
		if ((affixed == 0 || (affixed == 1 && (affix & AFFIX_SETTOGO) == 11))
		    && (dicHinsi[HINPOS_DOSHI] & ANLHIN_GODAN || dicHinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN)) {
			kohoCur = KohoWrite(KOHOWRITE_WORD, KOHOSTATE_GOBI, KOHOROUTE_KATUYOU);
			if (dicHinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN) {
				katuGobi[KATUGOBI_FUKUSHI] = 0;
				katuGobi[KATUGOBI_DOSHI] = ANLHIN_ICHIDAN;
				katuGobi[KATUGOBI_GODAN] = 0;
				katuGobi[KATUGOBI_GODAN2] = 0;
				katuGobi[KATUGOBI_KATUYOU] = KATUYOU_MIZEN | KATUYOU_RENYOU;
				KohoWrite(KOHOWRITE_GOBI, KOHOSTATE_FUZO, KOHOROUTE_KATUYOU);
			}
		}
		if (affixed == 0 && (dicHinsi[HINPOS_DOSHI] & ANLHIN_SAHEN2 || dicHinsi[HINPOS_DOSHI] & ANLHIN_KAHEN)) {
			kohoCur = KohoWrite(KOHOWRITE_HENKAKU, KOHOSTATE_GOBI, KOHOROUTE_HENKAKU);
			ParseKatuGobi(&koho[kohoCur], &yomi[start + answerPos]);
		}
		/* The nouns in "suru" and the adjectives: the stem with attached words, and the stem with an ending. */
		if (affixed == 0
		    && (dicHinsi[HINPOS_DOSHI] & (ANLHIN_SAHEN | ANLHIN_ZAHEN)
		        || dicHinsi[HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U)
		        || dicHinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI))) {
			kohoCur = KohoWrite(KOHOWRITE_WORD, KOHOSTATE_FUZO, KOHOROUTE_TAIGEN);
			koho[kohoCur].hinsi[HINPOS_KOYU] = 0;
			koho[kohoCur].hinsi[HINPOS_MEISHI] = 0;
			koho[kohoCur].hinsi[HINPOS_FUKUSHI] =
			    koho[kohoCur].hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI);
			if (!(dicHinsi[HINPOS_DOSHI] & ANLHIN_GODAN) && !(dicHinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN)) {
				kohoCur = KohoWrite(KOHOWRITE_WORD, KOHOSTATE_GOBI, KOHOROUTE_KATUYOU);
				koho[kohoCur].hinsi[HINPOS_KOYU] = 0;
				koho[kohoCur].hinsi[HINPOS_MEISHI] = 0;
				koho[kohoCur].hinsi[HINPOS_FUKUSHI] =
				    koho[kohoCur].hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI);
			}
		}
		/* The nouns and the adverbs. */
		if (affixed == 0
		    && (dicHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL || dicHinsi[HINPOS_MEISHI] & ANLHIN_SUSHI
		        || dicHinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI)) {
			kohoCur = KohoWrite(KOHOWRITE_WORD, KOHOSTATE_FUZO, KOHOROUTE_TAIGEN);
			koho[kohoCur].hinsi[HINPOS_FUKUSHI] =
			    koho[kohoCur].hinsi[HINPOS_FUKUSHI] & (unsigned char)~(ANLHIN_KEIDO | ANLHIN_KEIDO_TARI);
			koho[kohoCur].hinsi[HINPOS_DOSHI] = 0;
		}
		/* The numeral after a prefix, the counter after a numeral. */
		if ((affixed != 0 && affix != 0 && !(affix & AFFIX_SUUSI) && dicHinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)
		    || (affix & AFFIX_SUUSI && dicHinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI))
			KohoWrite(KOHOWRITE_AFFIX, KOHOSTATE_FUZO, KOHOROUTE_TAIGEN);
	} else if (koho[kohoCur].route == KOHOROUTE_HENKAKU) {
		KohoWrite(KOHOWRITE_GOBI, KOHOSTATE_FUZO, KOHOROUTE_HENKAKU);
	} else {
		KohoWrite(KOHOWRITE_GOBI, KOHOSTATE_FUZO, KOHOROUTE_KATUYOU);
	}
}

/* Writes a candidate and returns its number. kind: KOHOWRITE_*; state, route: of the candidate. */
short CAnalysis::KohoWrite(short kind, unsigned char state, unsigned char route)
{
	short no;
	short len;

	no = GetFreeKoho(kohoCur);

	KHTBL *const kh = &koho[no];

	kh->state = state;
	kh->route = route;
	if (kind == KOHOWRITE_HENKAKU) {
		kh->partLen[KOHOPART_WORD] = readLen;
		kh->partLen[KOHOPART_GOBI] = readLen;
		kh->len = kh->parsedLen = readLen;
		kh->hinsi[HINPOS_DOSHI] = dicHinsi[HINPOS_DOSHI] & (ANLHIN_SAHEN2 | ANLHIN_KAHEN);
		kh->hinsi[HINPOS_APPINFO] = dicHinsi[HINPOS_APPINFO];
	} else if (kind == KOHOWRITE_WORD) {
		copynum(HINTBL_SIZE, dicHinsi, kh->hinsi);
		switch (route & KOHOROUTE_MASK) {
		case KOHOROUTE_TAIGEN:
			kh->hinsi[HINPOS_MEISHI] = kh->hinsi[HINPOS_MEISHI] & (ANLHIN_MEISHI_ALL | ANLHIN_SUSHI);
			kh->hinsi[HINPOS_FUKUSHI] =
			    kh->hinsi[HINPOS_FUKUSHI] & (ANLHIN_FUKUSHI | ANLHIN_KEIDO | ANLHIN_KEIDO_TARI);
			kh->hinsi[HINPOS_DOSHI] = kh->hinsi[HINPOS_DOSHI]
			    & (ANLHIN_SAHEN | ANLHIN_ZAHEN | ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U);
			break;
		case KOHOROUTE_DOKURITU:
			kh->hinsi[HINPOS_MEISHI] = kh->hinsi[HINPOS_MEISHI] & (ANLHIN_SETTOGO | ANLHIN_KANSUSHI);
			kh->hinsi[HINPOS_FUKUSHI] = kh->hinsi[HINPOS_FUKUSHI]
			    & (ANLHIN_RENTAISHI | ANLHIN_SETSUZOKUSHI | ANLHIN_KANDOSHI | ANLHIN_TANKANJI);
			kh->hinsi[HINPOS_DOSHI] = 0;
			break;
		case KOHOROUTE_KATUYOU:
			kh->hinsi[HINPOS_MEISHI] = 0;
			kh->hinsi[HINPOS_FUKUSHI] = kh->hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI);
			kh->hinsi[HINPOS_DOSHI] =
			    kh->hinsi[HINPOS_DOSHI] & (unsigned char)~(ANLHIN_SAHEN2 | ANLHIN_KAHEN);
			break;
		}
		kh->partLen[KOHOPART_WORD] = readLen;
		kh->partLen[KOHOPART_GOBI] = readLen;
		kh->len = kh->parsedLen = readLen;
	} else if (kind == KOHOWRITE_GOBI) {
		*kh = koho[kohoCur];
		kh->state = state;
		kh->route = route;
		copynum(KATUGOBI_SIZE, katuGobi, &kh->hinsi[HINPOS_FUKUSHI]);
		kh->fuzoKind[0] = katuGobi[KATUGOBI_KATUYOU];
		kh->partLen[KOHOPART_GOBI] = kh->len = kh->parsedLen = readLen;
	} else {
		kh->partLen[KOHOPART_WORD] = readLen;
		kh->partLen[KOHOPART_GOBI] = readLen;
		m0string(kh->hinsi, sizeof(kh->hinsi)); /* redundant as written */
		kh->len = kh->parsedLen = readLen;
		if (affix & AFFIX_SUUSI) {
			len = 0;
			kh->affix = affix;
			if (affix & AFFIX_SETTOGO)
				len = kh->partLen[KOHOPART_SETTOGO] = ToYomiLn[(affix & AFFIX_SETTOGO) - 1];
			kh->suusiLen = suusiLen;
			/* There is a word without a numeral as long, or one that takes the prefix and the numeral. */
			if (readLen <= plainLen || (len && len + suusiLen <= plainLen)) {
				if ((affix & AFFIX_SETTOGO) == SETTOGO_DAI) {
					/* It stays, whatever words there are. */
				} else {
					kh->Clear();
					goto end;
				}
			}
			kh->hinsi[HINPOS_MEISHI] = ANLHIN_JOSUSHI;
		} else {
			kh->affix = affix;
			kh->partLen[KOHOPART_SETTOGO] = ToYomiLn[(affix & AFFIX_SETTOGO) - 1];
			kh->hinsi[HINPOS_MEISHI] = ANLHIN_SUSHI;
		}
	}
	if (kind != KOHOWRITE_GOBI)
		KaeruChk(kh);
end:
	return no;
}

/* Notes the short stem (tan-gokan) of a candidate; for a numeral that ends with "ni", the reading without it. */
void CAnalysis::KaeruChk(KHTBL *kh)
{
	if (tangokan) {
		kh->tangokanLen = readLen - tangokan;
	} else {
		if (suusiResult != 1 && !(kh->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI))
			return;
		if (readLen >= 3 && !kh->fuzoEnd[0] && !kh->partLen[KOHOPART_SETTOGO] && !kh->suusiLen
		    && yomi[start + answerPos + readLen - 1] == KANA_NI)
			kh->tangokanLen = readLen - 1;
	}
}
