/*
 * CAnalysis: the inflected ending (katuyou gobi) and the attached words (fuzokugo) after a word of the reading: those
 * that the tables have there and that can follow what stands before them.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "fuzo.h"
#include "kana.h"
#include "mstrlen.h"

void CAnalysis::ParseFuzoInit()
{
	fuzoBufNum = 0;
	if (engine->kougoMode == 1 && engine->henkanMode != HENKANMODE_FUKUGO)
		fuzoTable = &KougoFuzoTable;
	else
		fuzoTable = &HyoujunFuzoTable;
}

/* Makes a candidate with each ending that the word can have. str is the reading of the phrase. */
void CAnalysis::ParseKatuGobi(KHTBL *kh, const unsigned char *str)
{
	int i;
	short top;

	top = kh->partLen[KOHOPART_WORD];
	const short end = kh->parsedLen - 1;
	int num;
	int more;
	unsigned char gobi[FUZOREC_MAX][KATUGOBI_SIZE];
	int ok;

	if (kh->route == KOHOROUTE_HENKAKU) {
		/* The stem changes too: the search begins from it. */
		top--;
		if (str[top] == KANA_DAKUTEN)
			top--;
	}
	num = SearchKatuGobi(gobi, &more, str + top, end - top + 1);
	for (i = 0; i < num; i++) {
		ok = 0; /* redundant as written */
		const unsigned char keido = gobi[i][KATUGOBI_FUKUSHI] & kh->hinsi[HINPOS_FUKUSHI];
		const unsigned char doshi = gobi[i][KATUGOBI_DOSHI] & kh->hinsi[HINPOS_DOSHI];
		if (kh->route == KOHOROUTE_HENKAKU) {
			ok = doshi & (ANLHIN_SAHEN2 | ANLHIN_KAHEN);
		} else {
			ok = 0;
			if (keido & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI)
			    || doshi & (unsigned char)~(ANLHIN_SAHEN2 | ANLHIN_KAHEN))
				ok = 1;
			/* An adjective whose stem is "i" can only be "ii". */
			if (ok && doshi & ANLHIN_KEIYOSHI && str[0] == KANA_I && kh->partLen[KOHOPART_WORD] == 1
			    && str[1] != KANA_I)
				ok = 0;
		}
		if (ok) {
			copynum(KATUGOBI_SIZE, gobi[i], katuGobi);
			KohoMake(KOHOMAKE_GOBI);
		}
	}
	if (num <= 0 && !more)
		kh->state = KOHOSTATE_DONE;
}

/* Looks for the attached words that end where the part to examine does (parsedLen). */
void CAnalysis::ParseFuzokugo(KHTBL *kh, const unsigned char *str)
{
	const unsigned short top = fuzoBufNum;

	ParseFuzoFirst(kh, str);
	if (ParseFuzoCore(kh, str))
		FuzoSetKoho(kh, top);
	else
		kh->state = KOHOSTATE_DONE;
}

void CAnalysis::ParseFuzoFirst(const KHTBL *kh, const unsigned char *str)
{
	fuzoBufNo = FUZO_NONE;
	m0string(fuzoData, FUZODATA_SIZE);
	FuzoHinSet(kh, katuGobi);
}

/* Writes in gobi what the word gives to the attached word after it: RENSETU_*. */
void CAnalysis::FuzoHinSet(const KHTBL *kh, unsigned char *gobi)
{
	m0string(gobi, FUZODATA_SIZE);
	if (kh->hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI)
		gobi[RENSETU_HINSI] |= RENSETU_FUKUSHI;
	if (kh->hinsi[HINPOS_FUKUSHI] & (ANLHIN_RENTAISHI | ANLHIN_SETSUZOKUSHI | ANLHIN_KANDOSHI | ANLHIN_TANKANJI)
	    || kh->hinsi[HINPOS_MEISHI] & (ANLHIN_SETTOGO | ANLHIN_KANSUSHI))
		gobi[RENSETU_HINSI] |= RENSETU_DOKURITU;
	if (kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL)
		gobi[RENSETU_HINSI] |= RENSETU_MEISHI;
	if (kh->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)
		gobi[RENSETU_HINSI] |= RENSETU_SUSHI;
	if (kh->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN && kh->hinsi[HINPOS_GODAN2] & ANLHIN_GODAN_HA)
		gobi[RENSETU_KEIDO] |= RENSETU_GODAN_HA;
	gobi[RENSETU_KEIDO] |= kh->hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI);
	gobi[RENSETU_DOSHI] = kh->hinsi[HINPOS_DOSHI];
	gobi[RENSETU_KATUYOU] = kh->hinsi[HINPOS_KATUYOU];
	if (kh->route & KOHOROUTE_TAIGEN
	    && (kh->hinsi[HINPOS_DOSHI] & (ANLHIN_SAHEN | ANLHIN_ZAHEN)
	        || kh->hinsi[HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U)
	        || kh->hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI)))
		gobi[RENSETU_KATUYOU] = KATUYOU_GOKAN;
}

/*
 * Examines what follows the word or each of the attached words found the last time, when the reading was shorter. What
 * is found goes to fuzoBuf; returns whether there is something.
 */
int CAnalysis::ParseFuzoCore(const KHTBL *kh, const unsigned char *str)
{
	FUZO_KOHO *const cur = &fuzoCur;
	int no;
	int found;

	found = 0;
	if (kh->fuzoLen == 0) {
		m0string(cur, sizeof(*cur));
		cur->len = kh->partLen[KOHOPART_GOBI];
		cur->no = FUZO_NONE;
		cur->next = FUZO_NONE;
		cur->fuzoKind[0] = kh->fuzoKind[0];
		if (FuzoCheck(kh, str))
			found = 1;
	} else {
		for (no = kh->fuzoTop;; no = (no + 1) % FUZOBUF_SIZE) {
			/* Without the word that could be added to it, and with it. */
			*cur = fuzoBuf[no];
			if (cur->hasNext) {
				cur->hasNext = 0;
				if (FuzoCheck(kh, str))
					found = 1;
			}
			*cur = fuzoBuf[no];
			if (FuzoCheck(kh, str))
				found = 1;
			if (no == kh->fuzoLast)
				break;
		}
	}
	return found;
}

/*
 * Looks for one attached word after those of fuzoCur that ends where the part to examine does. If there is none but a
 * longer one can begin so, fuzoCur is kept for the next time. Returns 0 if there is neither.
 */
int CAnalysis::FuzoCheck(const KHTBL *kh, const unsigned char *str)
{
	FUZO_KOHO *const cur = &fuzoCur;
	int i;
	int num;
	FUZODATA fuzo[FUZOREC_MAX];
	int more;

	if (cur->hasNext) {
		cur->hasNext = 0;
		cur->len = kh->fuzoLen;
		cur->no = cur->next;
		cur->next = FUZO_NONE;
	}
	/* An attached word cannot be across the end of the decided phrase. */
	if (start + answerPos + cur->len < engine->komagireLen
	    && start + answerPos + kh->parsedLen - 1 >= engine->komagireLen)
		return 0;

	num = SearchFuzokugo(fuzo, &more, str + cur->len, kh->parsedLen - cur->len);
	for (i = 0; i < num; i++) {
		/* Of an attached word that inflects, the forms that end a sentence are not kept. */
		if ((fuzo[i].data[FUZODATA_KIND] & KATUYOU_GOKAN) == 0)
			fuzo[i].data[FUZODATA_KIND] &= (unsigned char)~(KATUYOU_SYUSI | KATUYOU_MEIREI);
		if (FuzoRensetuOK(kh, &fuzo[i], str)) {
			FuzoSetFuzoKoho(kh, &fuzo[i], more);
			return 1;
		}
	}
	if ((num == 0 || num <= i) && more) { /* the tests of num are redundant as written */
		FuzoSetFuzoKoho(kh, 0, more);
		return 1;
	}
	return 0;
}

/* Whether an attached word can follow (rensetu) the last one of fuzoCur or, if it is the first one, the word. */
int CAnalysis::FuzoRensetuOK(const KHTBL *kh, const FUZODATA *fuzo, const unsigned char *str)
{
	static const unsigned char bitMask[] = { 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01 };

	if (fuzoCur.no == FUZO_NONE) {
		if (FuzoJiritugoRensetuOK(fuzo->data) && !JiritugoRensetuException(kh, str))
			return 1;
	} else {
		const short prev = fuzoCur.no;
		short no;

		no = fuzo->no;
		const short head = fuzoTable->head[prev];
		const short tail = fuzoTable->tail[prev];
		if (head <= no && no <= tail) {
			const unsigned int bit = fuzoTable->base[prev] + no - head;
			if (bitMask[bit % 8] & fuzoTable->value[bit / 8])
				return 1;
		}
	}
	return 0;
}

/* The same for the first one, after the word (jiritugo = a word that stands alone). */
int CAnalysis::FuzoJiritugoRensetuOK(const unsigned char *data)
{
	const unsigned char *const gobi = katuGobi;

	if (gobi[RENSETU_HINSI] & data[RENSETU_HINSI]) {
		return 1;
	} else if (gobi[RENSETU_KEIDO] & data[RENSETU_KEIDO] || gobi[RENSETU_DOSHI] & data[RENSETU_DOSHI]) {
		if ((gobi[RENSETU_KATUYOU] & data[RENSETU_KATUYOU]) & ~KATUYOU_ONBIN) {
			if ((gobi[RENSETU_DOSHI] & data[RENSETU_DOSHI])
			    & (ANLHIN_ICHIDAN | ANLHIN_SAHEN | ANLHIN_ZAHEN | ANLHIN_SAHEN2 | ANLHIN_KAHEN))
				return 1;
			else if ((gobi[RENSETU_KATUYOU] & KATUYOU_ONBIN) == (data[RENSETU_KATUYOU] & KATUYOU_ONBIN)
			    && (!(gobi[RENSETU_KEIDO] & RENSETU_GODAN_HA) || data[RENSETU_KEIDO] & RENSETU_GODAN_HA))
				return 1;
		}
	}
	return 0;
}

/* What the forms of the tables allow after a word and is wrong. */
int CAnalysis::JiritugoRensetuException(const KHTBL *kh, const unsigned char *str)
{
	const int pos = fuzoCur.len;
	const unsigned char prev = pos ? str[pos - 1] : 0;
	unsigned char next;
	unsigned char next2;

	next = str[pos];
	next2 = str[pos + 1];
	const int gobiLen = kh->partLen[KOHOPART_GOBI] - kh->partLen[KOHOPART_WORD];

	/* "suru": "seru" and "reru" go after "sa", "nai" after "si", "rareru", "nu", "zu" and "n" after "se". */
	if ((kh->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN && gobiLen == 1)
	    || (kh->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN2 && gobiLen == 0)) {
		if (prev != KANA_SA && (next == KANA_SE || next == KANA_RE))
			return 1;
		else if (prev != KANA_SI && next == KANA_NA)
			return 1;
		else if (prev != KANA_SE && next == KANA_RA && next2 == KANA_RE)
			return 1;
		else if (prev != KANA_SE && next == KANA_NU)
			return 1;
		else if (prev != KANA_SE && next == KANA_SU && next2 == KANA_DAKUTEN)
			return 1;
		else if (prev != KANA_SE && next == KANA_N)
			return 1;
	}
	/* The adjectives: "te" goes after "ku"; there is no "n" after "ki". */
	if (kh->hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI) {
		if (gobiLen == 2 && prev != KANA_KU && next == KANA_TE)
			return 1;
		if (gobiLen == 1 && prev == KANA_KI && next == KANA_N)
			return 1;
	}
	/* "tou" and the verbs like it: "-uti" */
	if (kh->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN && gobiLen == 1 && kh->hinsi[HINPOS_GODAN2] & ANLHIN_GODAN_WA2
	    && kh->hinsi[HINPOS_KATUYOU] & (KATUYOU_RENYOU | KATUYOU_ONBIN) && prev == KANA_U && next == KANA_TI)
		return 1;
	if (engine->kougoMode != 1)
		return 0;

	/*
	 * The colloquial forms: "wakannai" but not "wakan" with another word, "sanha" but not "san" with another one.
	 */
	if (kh->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN) {
		if (gobiLen == 1 && kh->hinsi[HINPOS_GODAN2] & ANLHIN_GODAN_RA
		    && kh->hinsi[HINPOS_KATUYOU] & KATUYOU_MIZEN && prev == KANA_N
		    && (next != KANA_NA || (next2 != KANA_I && next2 != KANA_KI)))
			return 1;
		if (gobiLen == 1 && kh->hinsi[HINPOS_GODAN] & ANLHIN_GODAN_SA
		    && kh->hinsi[HINPOS_KATUYOU] & KATUYOU_MIZEN && prev == KANA_SA && next == KANA_N
		    && next2 != KANA_HA)
			return 1;
		/* "-ukai" */
		if (gobiLen == 1 && kh->hinsi[HINPOS_GODAN] & ANLHIN_GODAN_WA
		    && kh->hinsi[HINPOS_KATUYOU] & KATUYOU_SYUSI && prev == KANA_U && next == KANA_KA
		    && next2 == KANA_I)
			return 1;
	}
	/* A noun with "tara", if it does not end with "n". */
	if ((kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL || kh->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI) && prev != KANA_N
	    && next == KANA_TA && next2 == KANA_RA)
		return 1;
	/* A stem in "hi" with "teku". */
	if (kh->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN && gobiLen == 0 && kh->hinsi[HINPOS_KATUYOU] & KATUYOU_RENYOU
	    && prev == KANA_HI && next == KANA_TE && next2 == KANA_KU)
		return 1;
	return 0;
}

/* Puts fuzoCur in fuzoBuf, with the attached word fuzo after it or, if fuzo is 0, to go on with a longer reading. */
void CAnalysis::FuzoSetFuzoKoho(const KHTBL *kh, const FUZODATA *fuzo, int more)
{
	int i;
	FUZO_KOHO *const koho = &fuzoBuf[fuzoBufNum % FUZOBUF_SIZE];

	if (fuzo) {
		fuzoBufNo = fuzoBufNum % FUZOBUF_SIZE;
		copynum(FUZODATA_SIZE, fuzo, fuzoData);
		*koho = fuzoCur;
		koho->hasNext = 1;
		koho->next = fuzo->no;
		for (i = 3; i > 0; i--) {
			koho->fuzoEnd[i] = koho->fuzoEnd[i - 1];
			koho->fuzoKind[i] = koho->fuzoKind[i - 1];
			koho->fuzoFlags[i] = koho->fuzoFlags[i - 1];
		}
		koho->fuzoEnd[0] = kh->parsedLen;
		koho->fuzoKind[0] = fuzo->data[FUZODATA_KIND];
		koho->fuzoFlags[0] = fuzo->data[FUZODATA_FLAGS];
		koho->fuzoNum++;
		if (!FuzoEndOK(fuzo->data))
			koho->fuzoEnd[0] |= FUZOEND_NOT_END;
		fuzoBufNum++;
	} else {
		*koho = fuzoCur;
		koho->hasNext = 0;
		koho->next = FUZO_NONE;
		fuzoBufNum++;
	}
}

/* Whether a phrase can end with this attached word. */
int CAnalysis::FuzoEndOK(const unsigned char *data)
{
	if ((data[FUZODATA_KIND] & KATUYOU_GOKAN) == 0
	    && (data[FUZODATA_KIND] == KATUYOU_MIZEN || data[FUZODATA_KIND] == KATUYOU_KATEI
	        || data[FUZODATA_KIND] & KATUYOU_ONBIN))
		return 0;
	if (data[FUZODATA_FLAGS] & FUZOFLAG_NOT_END)
		return 0;
	return 1;
}

/* The candidate gets what was found, from top on in fuzoBuf. */
void CAnalysis::FuzoSetKoho(KHTBL *kh, unsigned short top)
{
	kh->fuzoTop = top % FUZOBUF_SIZE;
	kh->fuzoLast = (fuzoBufNum - 1) % FUZOBUF_SIZE;
	kh->fuzoLen = kh->parsedLen;
	if (fuzoBufNo != FUZO_NONE) {
		const FUZO_KOHO *const koho = &fuzoBuf[fuzoBufNo];

		kh->len = kh->parsedLen;
		copynum(sizeof(kh->fuzoEnd), koho->fuzoEnd, kh->fuzoEnd);
		copynum(sizeof(kh->fuzoKind), koho->fuzoKind, kh->fuzoKind);
		copynum(sizeof(kh->fuzoFlags), koho->fuzoFlags, kh->fuzoFlags);
		kh->fuzoNum = koho->fuzoNum;
		if (kh->route & (KOHOROUTE_TAIGEN | KOHOROUTE_DOKURITU)) {
			copynum(sizeof(kh->fuzoHinsi[0]) * 2, kh->fuzoHinsi[0], kh->fuzoHinsi[1]);
			copynum(sizeof(kh->fuzoHinsi[0]), &kh->hinsi[HINPOS_GODAN], kh->fuzoHinsi[0]);
			if (koho->no == FUZO_NONE)
				copynum(3, fuzoData, &kh->hinsi[HINPOS_GODAN]); /* RENSETU_HINSI to RENSETU_DOSHI */
			if (kh->fuzoEnd[1] == 0)
				kh->fuzoGokan = fuzoData[RENSETU_KATUYOU] & KATUYOU_GOKAN;
		}
	}
	/* After a word that stands alone no longer attached words are looked for, but for the interjections. */
	if (kh->route & KOHOROUTE_DOKURITU && !(kh->hinsi[HINPOS_FUKUSHI] & ANLHIN_KANDOSHI))
		kh->state = KOHOSTATE_DONE;
}

/* Nothing calls it: ParaMake() uses the function with the reading of the attached words. */
int CAnalysis::IsTatinaoriFuzokugo()
{
	return 1;
}
