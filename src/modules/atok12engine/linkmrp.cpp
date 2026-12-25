/*
 * CLinkMrp: joins the morphemes of the text around the cursor, as the application divides it, into the phrase that ends
 * or begins there. The one before the cursor is then taken as just decided, the one after it is converted with the
 * reading that the user is typing.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "kana.h"
#include "linkmrp.h"
#include "mstrlen.h"

/* In characters */
#define MRP_HYOKI_MAX 64 /* the longest word of a phrase */
#define MRP_YOMI_MAX 32  /* its reading, and its attached words */

/* The per cent sign, half width and full width. */
unsigned short wcPercent1[2];
unsigned short wcPercent2[2];

CLinkMrp::CLinkMrp(CAnalysis *analysis)
{
	yomiStart = 0;
	yomiLen = 0;
	hyokiStart = 0;
	hyokiLen = 0;
	wordHinsi = 0;
	this->analysis = analysis;
}

CLinkMrp::~CLinkMrp()
{}

int CLinkMrp::CreateBunsetu(unsigned short *hyoki, unsigned char *yomi, int num, int csr, long *hyokiPos, long *yomiPos,
    unsigned short *hinsi, int dir, int &yomiStart, int &yomiLen, int &hyokiStart, int &hyokiLen, HTBL2 *&info)
{
	int i;
	int j;
	int no = 0;
	int first = 0;
	int last = 0;
	unsigned short wordHyoki[MRP_HYOKI_MAX + 1];
	unsigned char wordYomi[MRP_YOMI_MAX + 1];
	unsigned char fuzo[MRP_YOMI_MAX + 1];
	short word;
	short found;

	m0string_w(wcPercent1, 2);
	m0string_w(wcPercent2, 2);
	wcPercent1[0] = '%';
	wcPercent2[0] = UCS_ZEN('%');
	this->yomiLen = 0;
	this->hyokiLen = 0;
	no = GetCsrPos(hyokiPos, mstrlen_w(hyoki), csr, num, dir);
	if (no == -1)
		return 0;
	if (!(no >= 0 && no < num))
		return 0;
	/* In the middle of the text, the phrase before the cursor has to end there. */
	if (dir == MRPDIR_BACK && hyokiPos[num] != csr) {
		if (!(IS_MRP_JIRITU(hinsi[no + 1]) || (hinsi[no + 1] & MRPHIN_MASK) >= MRPHIN_KIGOU
		        || ((hinsi[no] & MRPHIN_MASK) > 0
		            && (hinsi[no] & MRPHIN_MASK) < MRPHIN_SUUSI
		            /* redundant as written */
		            && (IS_MRP_JIRITU(hinsi[no]) || (hinsi[no] & MRPHIN_MASK) >= MRPHIN_KIGOU))))
			return 0;
	}
	if (dir == MRPDIR_BACK)
		last = no;
	if (dir == MRPDIR_FORWARD)
		first = no;
	HtblInit(info);
	/* One more morpheme at each round; `i` never changes, and the loop ends where the phrase does. */
	for (i = no; i < num; no += dir) {
		if (!AddBunsetu(hyoki, yomi, num, csr, hyokiPos, yomiPos, hinsi, dir, no, info)) {
			if (dir == MRPDIR_BACK)
				first = no;
			else if (dir == MRPDIR_FORWARD)
				last = no;
			if (first > last)
				return 0;
			word = SetDataMember(first, last, hyokiPos, yomiPos, hinsi, info);
			if (!(word >= 0 && word < num))
				return 0;
			yomiStart = this->yomiStart;
			yomiLen = this->yomiLen;
			hyokiStart = this->hyokiStart;
			hyokiLen = this->hyokiLen;
			if (hyokiLen <= 0)
				return 0;
			if (!(hyokiPos[word + 1] - hyokiPos[word] <= MRP_HYOKI_MAX
			        && yomiPos[word + 1] - yomiPos[word] <= MRP_YOMI_MAX))
				return 0;

			m0string_w(wordHyoki, MRP_HYOKI_MAX + 1);
			m0string(wordYomi, MRP_YOMI_MAX + 1);
			for (j = 0; j < hyokiPos[word + 1] - hyokiPos[word]; j++)
				wordHyoki[j] = hyoki[hyokiPos[word] + j];
			for (j = 0; j < yomiPos[word + 1] - yomiPos[word]; j++)
				wordYomi[j] = yomi[yomiPos[word] + j];
			analysis->dicGetCall = DICCALL_HINSI;
			mstrcpy(analysis->findYomi, wordYomi);
			analysis->DicGet();
			analysis->except.init(0, analysis->engine, analysis->dic);
			/* From here on `word` is the result: whether the dictionaries have it. */
			found = analysis->SepRepDicGet(wordYomi, wordHyoki, wordHinsi, &info->hyokiNo);
			if (found == 1)
				word = 1;
			else if (found == 0)
				word = 0;
			if (info->fuzoLen == 0)
				return word;

			m0string(fuzo, MRP_YOMI_MAX + 1);
			if (info->fuzoLen > MRP_YOMI_MAX)
				return 0;
			for (j = 0; j < info->fuzoLen; j++)
				fuzo[j] = yomi[yomiPos[last + 1] - info->fuzoLen + j];
			if ((info->hinsi[HINPOS_DOSHI] || info->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)
			    && YogenRentaiChk(fuzo, info->fuzoLen)) {
				info->kakari = KAKARI_RENTAI;
			} else if (info->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_SAHEN
			    && info->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN) {
				/* The attached words say whether it is a noun or a verb. */
				if (analysis->GakYogenSahenChk(fuzo, info->fuzoLen))
					info->hinsi[HINPOS_MEISHI] &= ~ANLHIN_MEISHI_SAHEN;
				else
					info->hinsi[HINPOS_DOSHI] &= ~ANLHIN_SAHEN;
			}
			/* The same for an adjectival noun. */
			if (info->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI && info->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO) {
				if (analysis->GakYogenKeidouChk(fuzo, info->fuzoLen))
					info->hinsi[HINPOS_MEISHI] &= ~ANLHIN_MEISHI;
				else
					info->hinsi[HINPOS_FUKUSHI] &= ~ANLHIN_KEIDO;
			}
			return word;
		}
	}
	return 0;
}

int CLinkMrp::AddBunsetu(unsigned short *hyoki, unsigned char *yomi, int num, int csr, long *hyokiPos, long *yomiPos,
    unsigned short *hinsi, int dir, int &no, HTBL2 *&info)
{
	unsigned short str[MRP_HYOKI_MAX + 1]; /* the second one of the two */
	short front;
	short back;
	short i;
	short hasStr = 0;

	if (!GetHinsi(hinsi, no, num, dir, front, back))
		return 0;

	if (dir == MRPDIR_BACK && no + 1 < num) {
		m0string_w(str, MRP_HYOKI_MAX + 1);
		/* NOTE: bug: a morpheme longer than MRP_HYOKI_MAX goes beyond the end of str; the same below. */
		for (i = 0; i < hyokiPos[no + 1] - hyokiPos[no]; i++)
			str[i] = hyoki[hyokiPos[no] + i];
		hasStr++;
	} else if (no + 2 < num) { /* NOTE: bug: must be <=: a per cent sign that ends the text is not seen */
		m0string_w(str, MRP_HYOKI_MAX + 1);
		for (i = 0; i < hyokiPos[no + 2] - hyokiPos[no + 1]; i++)
			str[i] = hyoki[hyokiPos[no + 1] + i];
		hasStr++;
	}

	if (hasStr > 0 && ChkSusiPercent(str, front, back))
		return PlsSusiPercent(dir);
	if (ChkAnyKutou(front, back))
		return PlsAnyKutou(dir);
	if (ChkTeineiJiritu(front, back))
		return PlsTeineiJiritu(dir);
	if (ChkAnyHojo(front, back))
		return 1;
	if (ChkHojoGobiFuzo(front, back))
		return 1;
	if (ChkJirituGobiFuzo(front, back))
		return 1;
	if (ChkGobiFuzoFuzo(front, back))
		return 1;
	return 0;
}

/* The morpheme that ends or begins at the cursor, -1 if there is none; len: of the text. */
int CLinkMrp::GetCsrPos(long *hyokiPos, int len, int csr, int num, int dir)
{
	int i;

	if (csr == 0 && dir == MRPDIR_BACK)
		return -1;
	if (len == csr && dir == MRPDIR_FORWARD)
		return -1;
	for (i = 0; i <= num; i++) {
		if (dir == MRPDIR_FORWARD && hyokiPos[i] == csr)
			return i;
		if (dir == MRPDIR_BACK && hyokiPos[i] == csr)
			return i - 1;
	}
	return -1;
}

/* Reads the parts of speech of the morpheme `no` and of the one beside it. Returns 0 if one is missing or unknown. */
int CLinkMrp::GetHinsi(unsigned short *hinsi, int no, int num, int dir, short &front, short &back)
{
	if (dir == MRPDIR_FORWARD)
		front = hinsi[no] & MRPHIN_MASK;
	else
		back = hinsi[no] & MRPHIN_MASK;
	no += dir;
	if (!(no >= 0 && no < num))
		return 0;
	if (dir == MRPDIR_FORWARD)
		back = hinsi[no] & MRPHIN_MASK;
	else
		front = hinsi[no] & MRPHIN_MASK;
	if (!(front > 0 && front < MRPHIN_KOSU && back > 0 && back < MRPHIN_KOSU))
		return 0;
	return 1;
}

/* A numeral and the per cent sign (hyoki: the second morpheme). */
int CLinkMrp::ChkSusiPercent(unsigned short *hyoki, short front, short back)
{
	if ((yystrcmp_w(hyoki, wcPercent1) == 0 || yystrcmp_w(hyoki, wcPercent2) == 0)
	    && (front & MRPHIN_MASK) == MRPHIN_SUUSI)
		return 1;
	else
		return 0;
}

/* Anything and a comma or a full stop. */
int CLinkMrp::ChkAnyKutou(short front, short back)
{
	if (back == MRPHIN_KUTEN || back == MRPHIN_TOUTEN)
		return 1;
	else
		return 0;
}

/* A polite prefix and a word. */
int CLinkMrp::ChkTeineiJiritu(short front, short back)
{
	if ((front == MRPHIN_TEINEI_1 || front == MRPHIN_TEINEI_2) && IS_MRP_JIRITU(back))
		return 1;
	else
		return 0;
}

/* Anything and an auxiliary word. */
int CLinkMrp::ChkAnyHojo(short front, short back)
{
	if (IS_MRP_HOJO(back))
		return 1;
	else
		return 0;
}

int CLinkMrp::ChkHojoGobiFuzo(short front, short back)
{
	if (IS_MRP_HOJO(front) && (IS_MRP_GOBI(back) || IS_MRP_FUZO(back)))
		return 1;
	else
		return 0;
}

int CLinkMrp::ChkJirituGobiFuzo(short front, short back)
{
	if (IS_MRP_JIRITU(front) && (IS_MRP_GOBI(back) || IS_MRP_FUZO(back)))
		return 1;
	else
		return 0;
}

int CLinkMrp::ChkGobiFuzoFuzo(short front, short back)
{
	if ((IS_MRP_GOBI(front) || IS_MRP_FUZO(front)) && (IS_MRP_GOBI(back) || IS_MRP_FUZO(back)))
		return 1;
	else
		return 0;
}

/* Before the cursor the phrase stops at the per cent sign, without the numeral. */
int CLinkMrp::PlsSusiPercent(int dir)
{
	if (dir == MRPDIR_BACK)
		return 0;
	else
		return 1;
}

/* After the cursor the phrase stops before the comma or the full stop. */
int CLinkMrp::PlsAnyKutou(int dir)
{
	if (dir == MRPDIR_BACK)
		return 1;
	else
		return 0;
}

/* Before the cursor the phrase begins with the word, without its prefix. */
int CLinkMrp::PlsTeineiJiritu(int dir)
{
	if (dir == MRPDIR_BACK)
		return 0;
	else
		return 1;
}

int CLinkMrp::PlsDousiFuzoTbl(int dir, int &no)
{
	if (dir == MRPDIR_BACK)
		no--;
	return 1;
}

/* From the third morpheme on everything counts as attached words. */
int CLinkMrp::SetDataMember(int first, int last, long *hyokiPos, long *yomiPos, unsigned short *hinsi, HTBL2 *&info)
{
	short word = -1;
	short i;
	short type;
	short hin;

	for (i = first; i <= last; i++) {
		type = ChkMrpType(hinsi[i] & MRPHIN_MASK, hinsi, i);
		if (type == MRPTYPE_JIRITU) {
			word = i;
			hin = hinsi[i] & MRPHIN_MASK;
			if (!(hin >= 0 /* redundant as written */ && hin < HINCONV_KOSU))
				return -1; /* a sign, or a piece of another kind */
			wordHinsi = HinConvTable[hin];
			analysis->CatChkUsrHin(info->hinsi, wordHinsi);
		}
		if (i == first || i == first + 1)
			SetData2(yomiPos[first], yomiPos[i + 1] - yomiPos[i], hyokiPos[first],
			    hyokiPos[i + 1] - hyokiPos[i], type, info);
		else
			SetData(yomiPos[first], yomiPos[i + 1] - yomiPos[i], hyokiPos[first],
			    hyokiPos[i + 1] - hyokiPos[i], 0, yomiPos[i + 1] - yomiPos[i], 0, info);
	}
	return word;
}

void CLinkMrp::SetData(long yomiStart, long yomiLen, int hyokiStart, int hyokiLen, long hyokiSize, long fuzoLen, long,
    HTBL2 *&info)
{
	this->yomiStart = yomiStart;
	this->yomiLen += yomiLen;
	this->hyokiStart = hyokiStart;
	this->hyokiLen += hyokiLen;
	info->hyokiSize += hyokiSize;
	info->fuzoLen += fuzoLen;
}

void CLinkMrp::SetData2(long yomiStart, long yomiLen, long hyokiStart, long hyokiLen, short type, HTBL2 *&info)
{
	this->yomiStart = yomiStart;
	this->yomiLen += yomiLen;
	this->hyokiStart = hyokiStart;
	this->hyokiLen += hyokiLen;
	if (type & MRPTYPE_GOBI)
		info->fuzoLen += yomiLen;
	else if (type & (MRPTYPE_GOBI /* redundant as written */ | MRPTYPE_FUZO))
		info->fuzoLen += yomiLen;
	else
		info->hyokiSize += (unsigned char)hyokiLen * 2;
}

void CLinkMrp::HtblInit(HTBL2 *&info)
{
	m0string(info, sizeof(HTBL2));
}

/* Returns MRPTYPE_*; `no` is the number of the morpheme in hinsiTbl. An ending after an auxiliary word is a FUZO. */
int CLinkMrp::ChkMrpType(short hinsi, unsigned short *hinsiTbl, int no)
{
	short prev;

	if (IS_MRP_JIRITU(hinsi))
		return MRPTYPE_JIRITU;
	if (no > 0 && (prev = hinsiTbl[no - 1] & MRPHIN_MASK) != 0 && IS_MRP_HOJO(prev) && IS_MRP_GOBI(hinsi))
		return MRPTYPE_FUZO;
	if (IS_MRP_GOBI(hinsi))
		return MRPTYPE_GOBI;
	else if (IS_MRP_FUZO(hinsi) || IS_MRP_HOJO(hinsi))
		return MRPTYPE_FUZO;
	else
		return MRPTYPE_JIRITU;
}

int CLinkMrp::YogenRentaiChk(unsigned char *yomi, int len)
{
	unsigned char c;

	/* By its last kana, without the mark after it. */
	c = yomi[len - 1];
	if (len >= 2 && (c == KANA_DAKUTEN || c == KANA_HANDAKUTEN))
		c = yomi[len - 2];
	if (c == KANA_I || c == KANA_TA || c == KANA_NA || c == KANA_U || c == KANA_KU || c == KANA_SU || c == KANA_TU
	    || c == KANA_NU || c == KANA_FU || c == KANA_MU || c == KANA_RU)
		return 1;
	return 0;
}
