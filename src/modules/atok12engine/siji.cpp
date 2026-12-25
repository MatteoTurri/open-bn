/*
 * CSiji: the pointing words (siji): "this", "that". It looks back for the noun that one stands for, the antecedent
 * (senkousi), and with it chooses among the words that sound like the one after the pointing word. First come the
 * classes that keep the phrases to look back at.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "constmgr.h"
#include "cmntbuf.h"
#include "constsiji.h"
#include "canalysis.h"
#include "catjosi.h"
#include "cattbl.h"
#include "cconvertengine.h"
#include "hinsianl.h"
#include "htbl2.h"
#include "kana.h"
#include "mstrlen.h"
#include "siji.h"
#include <string.h>

/* The first characters of the pointing words, and "no" after them. */
#define UCS_KO 0x3053
#define UCS_SO 0x305D
#define UCS_A 0x3042
#define UCS_DO 0x3069
#define UCS_NO 0x306E

#define UCS_SHARP UCS_ZEN('#') /* the mark of InsertSharpInHyoki() */

#define PAIR_HYOKI_MAX 64 /* characters that a pairHyoki can have, with the mark and the end */

/* Meanings (imi) of the words. */
#define IMI_CHIMEI_1 0xA0C8 /* a place whose name ends with the word, as a town */
#define IMI_CHIMEI_2 0xA0C9
#define IMI_CHIMEI_3 0xA0CA
#define IMI_CHIMEI_4 0xA0CB
#define IMI_A088 0xA088 /* no pointing word stands for such a noun */
#define IMI_A18F 0xA18F /* the same; and not allowed right before the predicate of "kore" */
#define IMI_A0D4 0xA0D4 /* not allowed right before the predicate of "kore" */

/* What is between a pointing word and its noun: GetKakariKind() */
#define KAKARIKIND_OTHER 0
#define KAKARIKIND_MEISI 1 /* another noun */
#define KAKARIKIND_RENTAI 2 /* a word that modifies the noun */

static int HasImi(const IMI_INF &imi, unsigned short no);
static int HasImi(unsigned char size, const unsigned char *imi, unsigned short no);
static int HasCommonImi(const IMI_INF &a, const IMI_INF &b);
static int MatchHinsi(const unsigned char (&a)[16], const unsigned char (&b)[16]);
static void SetImi(HTBL2 &info, const IMI_INF &imi);
static void SetBunya(HTBL2 &info, const BUN_INF &bunya);
static short FindString(CPUChar str, unsigned char **table);
static short GetKakariKind(const HTBL2 &info);

short CRingShort::m_sMod = RING_BUNSETU_SIZE;

/* Whether a word has a meaning. */
static int HasImi(const IMI_INF &imi, unsigned short no)
{
	return HasImi(imi.size, imi.imi, no);
}

static int HasImi(unsigned char size, const unsigned char *imi, unsigned short no)
{
	unsigned char i;

	for (i = 0; i < size; i += 2) {
		if ((*(imi + i) << 8 | *(imi + i + 1)) == no)
			return 1;
	}
	return 0;
}

static int HasCommonImi(const IMI_INF &a, const IMI_INF &b)
{
	unsigned short no;
	unsigned char i;

	for (i = 0; i < a.size; i += 2) {
		no = a.imi[i] << 8 | a.imi[i + 1];
		if (HasImi(b, no))
			return 1;
	}
	return 0;
}

/* Whether a word with the parts of speech b can take the place of one that has a. */
static int MatchHinsi(const unsigned char (&a)[16], const unsigned char (&b)[16])
{
	if (a[HINPOS_MEISHI] == ANLHIN_SETSUBIGO)
		return b[HINPOS_MEISHI] & ANLHIN_SETSUBIGO;
	if (a[HINPOS_MEISHI] == ANLHIN_JOSUSHI)
		return b[HINPOS_MEISHI] & ANLHIN_JOSUSHI;
	if (a[HINPOS_MEISHI] == ANLHIN_SETTOGO)
		return b[HINPOS_MEISHI] & ANLHIN_SETTOGO;
	if (a[HINPOS_MEISHI] == ANLHIN_KANSUSHI)
		return b[HINPOS_MEISHI] & ANLHIN_KANSUSHI;
	if (a[HINPOS_MEISHI] == ANLHIN_KANSUSHI) /* redundant as written */
		return b[HINPOS_MEISHI] & ANLHIN_KANSUSHI;
	if (a[HINPOS_MEISHI])
		return b[HINPOS_MEISHI] || b[HINPOS_DOSHI] & ANLHIN_SAHEN;
	return 0;
}

static void SetImi(HTBL2 &info, const IMI_INF &imi)
{
	info.imiSize = imi.size;
	copynum(imi.size, imi.imi, info.imi);
}

static void SetBunya(HTBL2 &info, const BUN_INF &bunya)
{
	info.bunyaSize = bunya.size;
	copynum(bunya.size, bunya.bunya, info.bunya);
}

/* The number of the string in a table that ends with 0, or -1. */
static short FindString(CPUChar str, unsigned char **table)
{
	short i;

	for (i = 0; table[i]; i++) {
		if (str == CPUChar(table[i]))
			return i;
	}
	return -1;
}

/* KAKARIKIND_* */
static short GetKakariKind(const HTBL2 &info)
{
	unsigned char kakari = info.kakari;

	if (kakari == KAKARI_MEISHI || kakari == KAKARI_MEISHI_2 || kakari == KAKARI_SUUSI || kakari == KAKARI_JOSUUSI
	    || kakari == KAKARI_SETSUBIGO || (kakari == KAKARI_RENYOU && info.fuzoLen == 0))
		return KAKARIKIND_MEISI;
	else if (kakari == KAKARI_RENTAI)
		return KAKARIKIND_RENTAI;
	return KAKARIKIND_OTHER;
}

void CPUChar::CopyToPsz(unsigned char *dst) const
{
	copynum(len, p, dst);
	*(dst + len) = 0;
}

void CPUChar::CopyToPwz(unsigned short *dst) const
{
	copynum(len, p, dst);
	dst[len / 2] = 0;
}

void CPUChar::CopyToMem(unsigned char *dst) const
{
	copynum(len, p, dst);
}

void CPUChar::Set(unsigned char *str, short size)
{
	p = str;
	len = size;
}

void CPUChar::SetFromTable(unsigned char *str, const short *pos, short no)
{
	p = str + pos[no];
	len = *(pos + no + 1) - pos[no];
}

void CPUChar::SetFromPsz(unsigned char *str)
{
	p = str;
	len = mstrlen(str);
}

void CPUChar::SetFromPwz(unsigned short *str)
{
	p = (unsigned char *)str;
	len = mstrlen_w(str) * 2;
}

int CPUChar::operator==(const CPUChar &other) const
{
	short i;

	if (len != other.len)
		return 0;
	for (i = 0; i < len; i++) {
		if (*(p + i) != *(other.p + i))
			return 0;
	}
	return 1;
}

int CPUChar::IsSetubiOf(const CPUChar &other) const
{
	if (len > other.len)
		return 0;
	return *this == other.RightOf(len);
}

int CPUChar::Append(const CPUChar &other, short sizeMax)
{
	if (len + other.len > sizeMax)
		return 0;
	copynum(other.len, other.p, p + len);
	len += other.len;
	return 1;
}

int CPUChar::AppendPwz(unsigned short *str, short sizeMax)
{
	return Append(CPUChar(str), sizeMax);
}

int CPUChar::AppendConverted(const CPUChar &other, CConvertEngine *engine, short sizeMax)
{
	unsigned short *dst;
	int n;

	if (len + other.len * 2 > sizeMax)
		return 0;
	dst = (unsigned short *)(p + len);
	n = engine->hkcvt_w(1, other.p, other.len, dst);
	if (engine->unityOn) {
		short dstLen;
		const short max = (sizeMax - len) / 2 - 1;
		const short result = engine->UCSZenOrHanUnityString(dst, n, dst, &dstLen, max);

		if (result < 0 && max <= dstLen)
			return 0;
		dst[dstLen] = 0;
		n = dstLen;
	}
	len += n * 2;
	return 1;
}

void CBunsetuData::GetTangoInfo(TANGO_INF &tango)
{
	GetCucJirituHyoki().CopyToPwz(tango.hyoki);
	tango.hyokiNo = hyokiNo;
	tango.imi = imi;
	tango.bunya = bunya;
}

void CBunsetuData::SetData(const CPUChar &yomi, const CPUChar &attr, const CPUChar &hyoki, const HTBL2 &info)
{
	this->yomi = yomi;
	this->attr = attr;
	this->hyoki = hyoki;
	yomiLen = yomi.GetLen();
	hyokiLen = hyoki.GetLen();
	jirituYomiLen = yomiLen - info.fuzoLen;
	jirituHyokiLen = info.hyokiSize;
	route = info.route;
	kakari = info.kakari;
	hyokiNo = info.hyokiNo;
	imi.size = info.imiSize;
	bunya.size = info.bunyaSize;
	copynum(info.imiSize, info.imi, imi.imi);
	copynum(info.bunyaSize, info.bunya, bunya.bunya);
	copynum(sizeof(hinsi), info.hinsi, hinsi);
}

int CBunsetuData::IsTaigen()
{
	int result = hinsi[HINPOS_MEISHI];

	result = result || hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN;
	return result;
}

CRingUCharBuf::CRingUCharBuf()
{
	size = RING_YOMI_SIZE;
	head = 0;
	tail = 0;
}

int CRingUCharBuf::CheckTail(short len)
{
	short pos = tail + len < size ? tail : 0;
	short used = (size + pos - head) % size;

	/* NOTE: bug: if pos goes back to 0 and head is still 0, the ring looks empty: the oldest strings are lost. */
	return used + len < size;
}

unsigned char *CRingUCharBuf::AddTail(const CPUChar &str)
{
	short len = str.GetLen();
	short pos;
	short used;
	unsigned char *dst;

	if (len < 0 || len >= size) /* redundant as written; the same below: the caller has asked CheckTail() */
		return 0;
	pos = tail + len < size ? tail : 0;
	used = (size + pos - head) % size;
	if (used + len >= size)
		return 0;
	dst = buf + pos;
	str.CopyToMem(dst);
	tail = pos + len;
	return dst;
}

CRingBunsetuBuf::CRingBunsetuBuf(const CConvertEngine *engine, CAnalysis *analysis)
        : engine(engine), analysis(analysis), head(0), tail(0), bunNum(0), saved(0)
{}

/* Adds a phrase; the oldest ones go away if there is no room. */
void CRingBunsetuBuf::Set(const CBunsetuData &src)
{
	while (!AddTail(src))
		DelHead();
}

int CRingBunsetuBuf::AddTail(const CBunsetuData &src)
{
	if (tail + 1 == head)
		return 0;
	if (!yomiBuf.CheckTail(src.yomiLen))
		return 0;
	if (!attrBuf.CheckTail(src.yomiLen))
		return 0;
	if (!hyokiBuf.CheckTail(src.hyokiLen))
		return 0;

	unsigned char *yomi = yomiBuf.AddTail(src.GetCucYomi());
	unsigned char *attr = attrBuf.AddTail(src.GetCucAtr());
	unsigned char *hyoki = hyokiBuf.AddTail(src.GetCucHyoki());
	CBunsetuData *dst = &data[tail.Get()];

	*dst = src;
	dst->yomi = yomi;
	dst->attr = attr;
	dst->hyoki = hyoki;
	dst->bunNo = bunNum;
	tail += 1;
	return 1;
}

int CRingBunsetuBuf::DelHead()
{
	CBunsetuData *bunsetu;

	if (IsEmpty())
		return 0;
	head += 1;
	bunsetu = GetPBD(head);
	yomiBuf.SetHead(bunsetu->yomi);
	attrBuf.SetHead(bunsetu->attr);
	hyokiBuf.SetHead(bunsetu->hyoki);
	return 1;
}

int CRingBunsetuBuf::CheckCategory(const CRingShort &no)
{
	short num = tail - head;
	short pos = no - head;

	return pos < num;
}

void CRingBunsetuBuf::AddKAI(short start, short end)
{
	short i;
	CPUChar yomi;
	CPUChar attr;
	CPUChar hyoki;
	CBunsetuData bunsetu;

	for (i = start; i < end; i++) {
		yomi.SetFromTable(analysis->engine->decYomi, analysis->engine->decYomiPos, i);
		attr.SetFromTable(analysis->engine->decYomiAttr, analysis->engine->decYomiPos, i);
		hyoki.SetFromTable(analysis->engine->decHyoki, analysis->engine->decHyokiPos, i);
		if (yomi.GetLen() > 0 && attr.GetLen() > 0 && hyoki.GetLen() > 0) {
			bunsetu.SetData(yomi, attr, hyoki, analysis->engine->decBunsetu[i]);
			Set(bunsetu);
		}
	}
}

void CRingBunsetuBuf::AddDEC(short start, short end)
{
	short i;
	CPUChar yomi;
	CPUChar attr;
	CPUChar hyoki;
	CBunsetuData bunsetu;

	for (i = start; i < end; i++) {
		yomi.SetFromTable(analysis->engine->decideYomi, analysis->engine->decideYomiPos, i);
		attr.SetFromTable(analysis->engine->decideYomiAttr, analysis->engine->decideYomiPos, i);
		hyoki.SetFromTable((unsigned char *)analysis->engine->decideHyoki, analysis->engine->decideHyokiPos, i);
		if (yomi.GetLen() > 0 && attr.GetLen() > 0 && hyoki.GetLen() > 0) {
			bunsetu.SetData(yomi, attr, hyoki, analysis->engine->decideBunsetu[i]);
			Set(bunsetu);
		}
	}
	bunNum += 1;
}

void CRingBunsetuBuf::SaveState()
{
	savedTail = tail;
	savedBunNum = bunNum;
	saved = 1;
}

int CRingBunsetuBuf::UndoState()
{
	CBunsetuData *bunsetu;

	if (!saved)
		return 0;
	/* NOTE: bug: after 40 phrases or more the ring has gone round: some of them stay. */
	if (savedTail == tail)
		return 0;
	bunsetu = GetPBD(savedTail);
	yomiBuf.SetTail(bunsetu->yomi);
	attrBuf.SetTail(bunsetu->attr);
	hyokiBuf.SetTail(bunsetu->hyoki);
	tail = savedTail;
	bunNum = savedBunNum;
	return 1;
}

CBunsetuData *CRingBunsetuBuf::GetPBD(const CRingShort &no)
{
	return &data[no.Get()];
}

short CRingBunsetuBuf::GetBunCount(const CRingShort &no)
{
	return bunNum - GetPBD(no)->bunNo;
}

CRingShort CRingBunsetuBuf::GetBunTou(const CRingShort &no)
{
	CRingShort prev = no - 1;

	if (!CheckCategory(prev))
		return no;

	CRingShort bunNo = GetPBD(prev)->bunNo;
	CRingShort i = no;

	for (; i != head; i -= 1) {
		if (GetPBD(i - 1)->bunNo != bunNo)
			break;
	}
	return i;
}

int CRingBunsetuBuf::IsTaigenDome(const CRingShort &no)
{
	if (no == tail - 1)
		return 1;

	CBunsetuData *bunsetu = GetPBD(no);
	CBunsetuData *next = GetPBD(no + 1);

	if (bunsetu->bunNo != next->bunNo)
		return 1;

	unsigned char c = *next->yomi;

	if (c == '(' || c == ')' || c == '{' || c == '}' || c == '[' || c == ']' || c == KANA_KAGI_OPEN
	    || c == KANA_KAGI_CLOSE)
		return 1;
	return 0;
}

/*
 * How likely the phrase is to be the antecedent, from 3 to 0, or -1 if its word is not one of the dictionaries: what
 * the sentence is about comes first (the particles "ha", "ga" and "wo"), then the other nouns.
 */
int CRingBunsetuBuf::GetSenkousiPoint(const CRingShort &no)
{
	CBunsetuData *bunsetu;
	unsigned char kakari;
	short pos;
	short i;
	unsigned char *fuzo;
	unsigned char len;
	int kutouten; /* set, never read */
	unsigned char last;

	bunsetu = GetPBD(no);
	kakari = bunsetu->kakari;
	if (bunsetu->hyokiNo == 0)
		return -1;
	if (bunsetu->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN)
		return 1;
	if (kakari == KAKARI_HA)
		return 3;
	fuzo = bunsetu->yomi + bunsetu->jirituYomiLen;
	len = bunsetu->yomiLen - bunsetu->jirituYomiLen;
	kutouten = 0;
	if (len == 0)
		return IsTaigenDome(no) ? 2 : 0;
	last = *(fuzo + len - 1);
	if (IS_KUTOUTEN(last)) {
		kutouten = 1;
		len--;
		if (len == 0)
			return 2;
	}
	/* "desu", "dearu" */
	if (len >= 3 && *(fuzo + len - 3) == KANA_TE && *(fuzo + len - 2) == KANA_DAKUTEN
	    && *(fuzo + len - 1) == KANA_SU)
		return 3;
	if (len >= 4 && *(fuzo + len - 4) == KANA_TE && *(fuzo + len - 3) == KANA_DAKUTEN && *(fuzo + len - 2) == KANA_A
	    && *(fuzo + len - 1) == KANA_RU)
		return 3;
	/* The other ones at the beginning, then at the end of what is attached to the word: "deha", */
	if (len >= 3) {
		for (i = 0; i < 2; i++) {
			pos = i * (len - 3);
			if (*(fuzo + pos) == KANA_TE && *(fuzo + pos + 1) == KANA_DAKUTEN
			    && *(fuzo + pos + 2) == KANA_HA)
				return 1;
		}
	}
	/* "kara", "niha", "ga", */
	if (len >= 2) {
		for (i = 0; i < 2; i++) {
			pos = i * (len - 2);
			if (*(fuzo + pos) == KANA_KA && *(fuzo + pos + 1) == KANA_RA)
				return 1;
			if (*(fuzo + pos) == KANA_NI && *(fuzo + pos + 1) == KANA_HA)
				return 3;
			if (*(fuzo + pos) == KANA_KA && *(fuzo + pos + 1) == KANA_DAKUTEN)
				return 3;
		}
	}
	/* "ha", "to", "ka", "ya", "wo", "ni", "he", "mo", */
	if (len) { /* redundant as written */
		for (i = 0; i < 2; i++) {
			pos = i * (len - 1);
			if (*(fuzo + pos) == KANA_HA)
				return 3;
			if (*(fuzo + pos) == KANA_TO)
				return 2;
			if (*(fuzo + pos) == KANA_KA)
				return 2;
			if (*(fuzo + pos) == KANA_YA)
				return 2;
			if (*(fuzo + pos) == KANA_WO)
				return 3;
			if (*(fuzo + pos) == KANA_NI)
				return 1;
			if (*(fuzo + pos) == KANA_HE)
				return 1;
			if (*(fuzo + pos) == KANA_MO)
				return 2;
		}
	}
	/* "da", "de" */
	if (len >= 2) {
		for (i = 0; i < 2; i++) {
			pos = i * (len - 2);
			if (*(fuzo + pos) == KANA_TA && *(fuzo + pos + 1) == KANA_DAKUTEN)
				return 1;
			if (*(fuzo + pos) == KANA_TE && *(fuzo + pos + 1) == KANA_DAKUTEN)
				return 1;
		}
	}
	return 0;
}

/*
 * The order in which the phrases from `start` to `end` - 1 are examined: by GetSenkousiPoint(), not below pointMin (the
 * callers give 0 or 1). Those with 3 or 2 from the first, the others from the last. Returns order: numbers from
 * `start`, then -1.
 */
short *CRingBunsetuBuf::SetSenkousiOrder(const CRingShort &start, const CRingShort &end, short pointMin)
{
	short i;
	short num;
	short orderNum;
	CRingShort no;
	short point[RINGBUNSETU_SIZE];

	for (no = start, num = 0; no != end; no += 1, num++)
		point[num] = GetSenkousiPoint(no);
	orderNum = 0;
	for (i = 0; i < num; i++) {
		if (point[i] == 3)
			order[orderNum++] = i;
	}
	if (pointMin >= 3) { /* redundant as written; the same below for 2 */
		order[orderNum++] = -1;
		return order;
	}
	for (i = 0; i < num; i++) {
		if (point[i] == 2)
			order[orderNum++] = i;
	}
	if (pointMin >= 2) {
		order[orderNum++] = -1;
		return order;
	}
	for (i = num - 1; i >= 0; i--) {
		if (point[i] == 1)
			order[orderNum++] = i;
	}
	if (pointMin >= 1) {
		order[orderNum++] = -1;
		return order;
	}
	for (i = num - 1; i >= 0; i--) {
		if (point[i] == 0)
			order[orderNum++] = i;
	}
	order[orderNum++] = -1;
	return order;
}

/*
 * A new sentence begins if the engine has forgotten the phrases already decided (decEnable), unless the last one ends
 * with a comma. Returns 1 if so.
 */
int CRingBunsetuBuf::CheckPreKakuFlg()
{
	if (analysis->engine->decEnable)
		return 0;
	if (IsEmpty())
		return 0;

	CBunsetuData *bunsetu = GetPBD(tail - 1);

	if (bunNum != bunsetu->bunNo)
		return 0;

	unsigned char last = bunsetu->GetCucYomi().RightOf(1).GetUChar(0);

	if (IS_TOUTEN(last))
		return 0;
	bunNum += 1;
	return 1;
}

/*
 * The words that come from the history take the data of the dictionary. One that has another of them after it, and
 * those that no dictionary has, are not good for an antecedent: hyokiNo is 0. Returns 1 if something changed.
 */
int CRingBunsetuBuf::Normalize()
{
	unsigned long rireki = HYOKINO_RIREKI;
	unsigned long notDic = HYOKINO_MITOUROKU | HYOKINO_SUUSI | HYOKINO_SOTO | HYOKINO_SUBST;

	if (IsEmpty())
		return 0;

	CRingShort no;
	CBunsetuData *bunsetu;
	CPUChar hyoki;
	int found;
	int changed = 0;

	for (no = head; no != tail; no += 1) {
		bunsetu = GetPBD(no);
		if (bunsetu->hyokiNo & notDic) {
			bunsetu->hyokiNo = 0;
			changed |= 1;
			continue;
		}
		if (!(bunsetu->hyokiNo & rireki))
			continue;
		if (no + 1 != tail && GetPBD(no + 1)->hyokiNo & rireki) {
			bunsetu->hyokiNo = 0;
			changed |= 1;
			continue;
		}
		bunsetu->GetCucJirituYomi().CopyToPsz(analysis->findYomi);
		analysis->dicGetCall = DICCALL_BUN_FIRST;
		found = 0;
		while (analysis->DicGet() != -1) {
			analysis->dicGetCall = DICCALL_BUN_NEXT;
			hyoki.Set((unsigned char *)analysis->findHyoki, analysis->findHyokiLen * 2);
			if (hyoki != bunsetu->GetCucJirituHyoki())
				continue;
			bunsetu->hyokiNo = analysis->findHyokiNo;
			bunsetu->imi = analysis->findImi;
			bunsetu->bunya = analysis->findBunya;
			copynum(sizeof(analysis->findHinsi), analysis->findHinsi, bunsetu->hinsi);
			bunsetu->kakari = KAKARI_NONE;
			found = 1;
			break;
		}
		if (found && !(bunsetu->hyokiNo & rireki)) {
			/* The word of the dictionary is there now. */
		} else {
			/* There is none, or it comes from the history too. */
		}
		changed |= found;
	}
	return changed;
}

/* "this", "these", "such", "like this", "this kind of", */
unsigned short wzKONO[] = { 0x3053, 0x306E, 0 };
unsigned short wzKORERA[] = { 0x3053, 0x308C, 0x3089, 0 };
unsigned short wzKONNA[] = { 0x3053, 0x3093, 0x306A, 0 };
unsigned short wzKONOYOU[] = { 0x3053, 0x306E, 0x3088, 0x3046, 0 };
unsigned short wzKOUI[] = { 0x3053, 0x3046, 0x3044, 0 };
/* The same for "that", */
unsigned short wzSONO[] = { 0x305D, 0x306E, 0 };
unsigned short wzSORERA[] = { 0x305D, 0x308C, 0x3089, 0 };
unsigned short wzSONNA[] = { 0x305D, 0x3093, 0x306A, 0 };
unsigned short wzSONOYOU[] = { 0x305D, 0x306E, 0x3088, 0x3046, 0 };
unsigned short wzSOUI[] = { 0x305D, 0x3046, 0x3044, 0 };
/* for "that over there", */
unsigned short wzANO[] = { 0x3042, 0x306E, 0 };
unsigned short wzARERA[] = { 0x3042, 0x308C, 0x3089, 0 };
unsigned short wzANNA[] = { 0x3042, 0x3093, 0x306A, 0 };
unsigned short wzANOYOU[] = { 0x3042, 0x306E, 0x3088, 0x3046, 0 };
unsigned short wzAAI[] = { 0x3042, 0x3042, 0x3044, 0 };
/* and for "which". */
unsigned short wzDONO[] = { 0x3069, 0x306E, 0 };
unsigned short wzDORERA[] = { 0x3069, 0x308C, 0x3089, 0 };
unsigned short wzDONNA[] = { 0x3069, 0x3093, 0x306A, 0 };
unsigned short wzDONOYOU[] = { 0x3069, 0x306E, 0x3088, 0x3046, 0 };
unsigned short wzDOUI[] = { 0x3069, 0x3046, 0x3044, 0 };

unsigned short wzLimit[] = { 0xFF0A, 0 }; /* a full-width asterisk, not used */

unsigned short *CSiji::m_ppwzRentaiSijisi_JiHyoki[] = {
	wzKONO,
	wzKORERA,
	wzKONNA,
	wzKONOYOU,
	wzKOUI,
	wzSONO,
	wzSORERA,
	wzSONNA,
	wzSONOYOU,
	wzSOUI,
	wzANO,
	wzARERA,
	wzANNA,
	wzANOYOU,
	wzAAI,
	wzDONO,
	wzDORERA,
	wzDONNA,
	wzDONOYOU,
	wzDOUI,
	0,
};

unsigned char *CSiji::m_ppszRentaiSijisi_FzYomi[] = {
	(unsigned char *)"",
	(unsigned char *)"\xC9", /* "no" */
	(unsigned char *)"",
	(unsigned char *)"\xC5", /* "na" */
	(unsigned char *)"\xB3", /* "u" */
};

/* "this" and "these" as nouns, and the same for the other three. */
unsigned short wzKORE[] = { 0x3053, 0x308C, 0 };
unsigned short wzSORE[] = { 0x305D, 0x308C, 0 };
unsigned short wzARE[] = { 0x3042, 0x308C, 0 };
unsigned short wzDORE[] = { 0x3069, 0x308C, 0 };

unsigned short *CSiji::m_ppwzMeisiSijisi_JiHyoki[] = {
	wzKORE,
	wzKORERA,
	wzSORE,
	wzSORERA,
	wzARE,
	wzARERA,
	wzDORE,
	wzDORERA,
	0,
};

/* The last word comes after the end of the list, so it is not ignored. */
unsigned char *CSiji::m_ppszRentai_Ignore_Yomi[] = {
	(unsigned char *)"\xBE\xB2", /* "sei" */
	(unsigned char *)"\xB3\xC1", /* "uchi" */
	(unsigned char *)"\xD8\xAE\xB3\xCE\xB3", /* "ryouhou" */
	0,
	(unsigned char *)"\xB9\xDD", /* "ken" */
};

unsigned char *CSiji::m_ppszMeisi_Ignore_Yomi[] = {
	(unsigned char *)"\xB1\xB9\xDE", /* "age" */
	(unsigned char *)"\xBA\xB4", /* "koe" */
	0,
};

unsigned short CSiji::m_pusMeisi_Ignore_Imi[] = {
	0xA089,
	0xA0BA,
	0xA0BB,
	0xA0BC,
	0xA0BD,
	0xA183,
	IMI_A18F,
	0xA0B4,
	0xA0B5,
	IMI_CHIMEI_1,
	IMI_CHIMEI_2,
	IMI_CHIMEI_3,
	IMI_CHIMEI_4,
	0xA0CC,
	0xA0CD,
	0xA0CE,
	0xA0CF,
	0xA0D1,
	0xA0DB,
	0xA174,
	0xA185,
	0xA18E,
	0x1101,
	0xA188,
	0xA189,
	0xA18A,
	0xA0B1,
	0xA0DF,
	0xA18D,
	0xA18B,
	0xA18C,
	0xA08A,
	IMI_A088,
	0,
};

CSiji::CSiji(const CConvertEngine *engine, CAnalysis *analysis)
        : engine(engine), analysis(analysis), buf(engine, analysis), running(0), catKind(0)
{}

/*
 * CManager::LoopStc() calls it when all the reading is converted, after SepAgain(), whose agnBunsetu it uses. It takes
 * the phrases in order, also those already decided, and puts each one in the ring `buf`. At a pointing word:
 * - "kono kikai" (RentaiMain): the noun takes the written form that the same word had before ("kikai" = machine, not
 *   occasion), or the word with a wider meaning than the antecedent; after "sono" or "sorera no" also the one that goes
 *   with the antecedent (a category).
 * - "kore wo yomu" (MeisiMain): the predicate takes the word that goes with the antecedent.
 * The antecedent is looked for from the nearest sentence back, in each one in the order of SetSenkousiOrder(). In the
 * end the phrases of the reading leave the ring (if they are less than 40), because they can still change.
 */
int CSiji::Entry()
{
	short i;
	short fits;
	int result = 0; /* redundant as written */

	buf.CheckPreKakuFlg();
	analysis->AgnSetBunsetuPos();
	analysis->agnScopeStart = 0;
	analysis->agnScopeEnd = 0;
	analysis->agnLocalStart = 0;
	analysis->agnLocalEnd = 0;
	buf.SaveState();
	running = 1;
	while (1) {
		for (i = analysis->agnScopeStart; i < analysis->agnBunsetuNum - 1; i++) {
			if (analysis->agnBunsetu[i].kugiri & AGNKUGIRI_NOT_TOUTEN)
				break;
		}
		analysis->agnScopeEnd = i;
		fits = SetTotenPos(analysis->agnScopeStart, analysis->agnScopeEnd);
		if (fits != 1) { /* redundant as written */
			/* Too many clauses: it cannot happen. */
		}
		result = Main();
		analysis->agnScopeStart = analysis->agnScopeEnd + 1;
		if (analysis->agnScopeStart >= analysis->agnBunsetuNum)
			break;
	}
	running = 0;
	buf.UndoState();
	return result;
}

/* A sentence: from agnScopeStart to agnScopeEnd of CAnalysis. */
int CSiji::Main()
{
	short num = 0; /* set, never read */
	short type;
	CPUChar hyoki;
	CPUChar yomi;
	CBunsetuData bunsetu;
	HTBL2 *info;
	int isSoreni;
	unsigned char kakari;
	unsigned short soreni[] = { 0x305D, 0x308C, 0x306B, 0 };
	CPUChar strSoreni(soreni);

	for (short i = analysis->agnScopeStart; i <= analysis->agnScopeEnd; i++) {
		info = GetWordInfo(i, 0);
		yomi = GetKanaString(i);
		hyoki = GetMentionString(i);
		if (!buf.IsEmpty() && i != analysis->agnScopeEnd) {
			/* "soreni" is one word for the dictionary: take it for "sore" with the particle "ni" */
			isSoreni = 0;
			if (hyoki.LeftOf(info->hyokiSize) == strSoreni) {
				if (!(analysis->agnBunsetu[i].kugiri & AGNKUGIRI_TOUTEN)
				    && !(analysis->agnBunsetu[i + 1].kugiri & AGNKUGIRI_TOUTEN_ONLY)) {
					info->hyokiSize -= 2;
					info->fuzoLen += 1;
					kakari = analysis->agnBunsetu[i].kakari;
					analysis->agnBunsetu[i].kakari =
					    analysis->agnBunsetu[i].kakari | (AGNKAKARI_OK | AGNKAKARI_JOSI);
					isSoreni = 1;
				}
			}
			type = GetSijisiType(hyoki.LeftOf(info->hyokiSize), yomi.RightOf(info->fuzoLen));
			if (type) {
				SetTotenFromTo(i);
				buf.Normalize();
				indexSi = i;
				if (type == SIJISI_RENTAI)
					num += RentaiMain(i);
				else
					num += MeisiMain(i);
			}
			if (isSoreni) {
				info->hyokiSize += 2;
				info->fuzoLen -= 1;
				analysis->agnBunsetu[i].kakari = kakari;
			}
		}
		bunsetu.SetData(yomi, GetKanaAttribute(i), hyoki, *info);
		buf.Set(bunsetu);
	}
	buf.IncBunNum();
	return 0;
}

int CSiji::GetSijisiType(CPUChar word, CPUChar fuzo)
{
	short i;
	short type = 0;
	short top = 0; /* redundant as written */
	short kind = 0;  /* unused, but part of the layout */
	unsigned short c;
	short start;  /* unused, but part of the layout */
	short end;  /* unused, but part of the layout */
	short count;  /* unused, but part of the layout */

	catKinds = 0;
	c = word.GetWChar(0);
	if (c == UCS_KO)
		type = SIJITYPE_KO;
	if (c == UCS_SO)
		type = SIJITYPE_SO;
	if (c == UCS_A)
		type = SIJITYPE_A;
	if (c == UCS_DO)
		type = SIJITYPE_DO;
	if (!type)
		return SIJISI_NONE;

	top = (type - 1) * SIJI_RENTAI_FORMS;
	for (i = 0; i < SIJI_RENTAI_FORMS; i++) {
		if (word == CPUChar(m_ppwzRentaiSijisi_JiHyoki[top + i])
		    && fuzo == CPUChar(m_ppszRentaiSijisi_FzYomi[i])) {
			unsigned char fuzoYomi[3];  /* unused, but part of the layout */
			short fuzoLen;  /* unused, but part of the layout */

			catKinds = SIJICAT_KANZEN | SIJICAT_JOUIGO | SIJICAT_RENTAI;
			if (i >= 2)
				return SIJISI_RENTAI;
			if (type != SIJITYPE_SO)
				return SIJISI_RENTAI;
			catKinds |= SIJICAT_DAIKOU;
			if (i == 0)
				catKinds |= SIJICAT_SONO;
			return SIJISI_RENTAI;
		}
	}

	top = (type - 1) * SIJI_MEISI_FORMS;
	unsigned short hyoki[4];  /* unused, but part of the layout */
	unsigned char de[] = { KANA_TE, KANA_DAKUTEN, 0 };
	short len = fuzo.GetLen();
	if (!(len > 0 && len < 4 && fuzo != CPUChar(de)))
		return SIJISI_NONE;
	for (i = 0; i < SIJI_MEISI_FORMS; i++) {
		if (word == CPUChar(m_ppwzMeisiSijisi_JiHyoki[top + i])) {
			catKinds = SIJICAT_DAIKOU | SIJICAT_MEISI;
			return SIJISI_MEISI;
		}
	}
	return SIJISI_NONE;
}

/*
 * From the phrase with the comma before the pointing word, that is taken too, to the one with the next comma. A comma
 * right after the pointing word does not count.
 */
void CSiji::SetTotenFromTo(short no)
{
	short i;
	unsigned char kugiri;

	if (no == analysis->agnScopeStart) {
		analysis->agnLocalStart = analysis->agnScopeStart;
	} else {
		for (i = no - 1; analysis->agnScopeStart + 1 <= i; i--) {
			kugiri = analysis->agnBunsetu[i].kugiri;
			if (kugiri & AGNKUGIRI_TOUTEN)
				break;
			if (kugiri & AGNKUGIRI_TOUTEN_ONLY) {
				i--;
				break;
			}
		}
		analysis->agnLocalStart = i;
	}
	for (i = no; i < analysis->agnScopeEnd; i++) {
		kugiri = analysis->agnBunsetu[i].kugiri;
		if (i > no && kugiri & AGNKUGIRI_TOUTEN)
			break;
		if (i > no + 1 && kugiri & AGNKUGIRI_TOUTEN_ONLY)
			break;
	}
	analysis->agnLocalEnd = i;
}

/* The noun is in the next phrase, or after a word that modifies it, or after one or two other nouns. */
short CSiji::RentaiMain(short no)
{
	CPUChar stem;
	unsigned char c;
	unsigned char kakari;
	unsigned char uke;
	short num[2] = { 0 };
	int swapped;
	HTBL2 saved;
	HTBL2 *info;
	short kind;
	short i;

	meisiNum = rentaiNum = 0;
	for (i = no + 1; i <= analysis->agnLocalEnd; i++) {
		c = GetKanaString(i).GetUChar(0);
		if (c == ']' || c == KANA_KAGI_CLOSE || c == '"')
			break;
		if (i - no > 1) {
			kind = GetKakariKind(*GetWordInfo(i - 1, 0));
			if (kind == KAKARIKIND_MEISI)
				meisiNum++;
			else if (kind == KAKARIKIND_RENTAI)
				rentaiNum++;
			else
				break;
			if (rentaiNum > 1 || meisiNum > 2)
				break;
			if (rentaiNum > 0 && meisiNum > 0)
				break;
		}
		if (i < analysis->agnActiveStart) {
			if (analysis->AgnGetCatState(i) && analysis->AgnGetCatPos(i) & CATPOS_SIJI)
				break; /* CSiji has already given it a word */
			else
				continue;
		}
		if (CheckCat(no, i))
			continue;
		indexSe = i;
		yomiSe = GetKanaString(i);
		stem = yomiSe.LeftWithout(GetWordInfo(i, 0)->fuzoLen);
		if (FindString(stem, m_ppszRentai_Ignore_Yomi) != -1)
			continue;

		swapped = 0;
		info = GetWordInfo(i, 0);
		{
			/* A second "kono", after "sono", can be "ko no" (of the child): try that word in its place. */
			CPUChar hyoki = GetMentionString(i);
			unsigned short first = hyoki.GetWChar(0);

			if (hyoki.GetLen() == 4 && hyoki.GetWChar(1) == UCS_NO
			    && (first == UCS_KO || first == UCS_SO || first == UCS_A || first == UCS_DO)) {
				HTBL2 *daian = GetWordInfo(i, 2);

				if (daian->fuzoLen != BUNSETU2_NONE) {
					copynum(sizeof(saved), info, &saved);
					copynum(sizeof(saved), daian, info);
					swapped = 1;
				}
			}
		}
		/* AgnKkrGetKakari() and AgnKkrGetUke() want these bits. */
		kakari = analysis->agnBunsetu[no].kakari;
		uke = analysis->agnBunsetu[i].uke;
		analysis->agnBunsetu[no].kakari = analysis->agnBunsetu[no].kakari | (AGNKAKARI_OK | AGNKAKARI_JOSI);
		analysis->agnBunsetu[i].uke =
		    analysis->agnBunsetu[i].uke | (AGNUKE_DOSI | AGNUKE_KEIYOSI | AGNUKE_DOSI_2 | AGNUKE_KEIYOSI_2);
		if (SetSenkousiAreaForRentaiKeitai())
			num[1]++;
		analysis->agnBunsetu[no].kakari = kakari;
		analysis->agnBunsetu[i].uke = uke;
		/* NOTE: bug: also when a word was found: the new written form gets the data of the pointing word. */
		if (swapped)
			copynum(sizeof(saved), &saved, info);
		if (num[1] > 0)
			break;
	}
	return num[0] + num[1]; /* num[0] is always 0 */
}

/* First with the pointing word and the predicate alone, then with the other phrase that has the same predicate. */
short CSiji::MeisiMain(short no)
{
	CPUChar stem;
	int found = 0;

	keitai = 0;
	if (analysis->AgnSetYogenPos(&analysis->agnYogenPos, &analysis->agnYogenPos2, analysis->agnLocalStart,
	        analysis->agnLocalEnd)
	    != 1)
		return 0;

	short kkr = GetKkrSyoForMeisiKeitai(no);
	if (kkr != -1 && !CheckCat(no, kkr)) {
		indexSe = kkr;
		yomiSe = GetKanaString(kkr);
		stem = yomiSe.LeftWithout(GetWordInfo(kkr, 0)->fuzoLen);
		if (FindString(stem, m_ppszMeisi_Ignore_Yomi) == -1)
			found = SetSenkousiAreaForMeisiKeitai();
		if (!found)
			kkr = -1;
	}

	short kaku = GetKakuSyoForMeisiKeitai(no);
	if (kaku != -1) {
		indexSe = kaku;
		yomiSe = GetKanaString(kaku);
		stem = yomiSe.LeftWithout(GetWordInfo(kaku, 0)->fuzoLen);
		if (FindString(stem, m_ppszMeisi_Ignore_Yomi) == -1)
			found = SetSenkousiAreaForMeisiKeitai();
		if (!found)
			kaku = -1;
	}
	if (kkr == kaku && kkr == -1)
		return 0;
	if (kkr == kaku && kkr != -1 /* redundant as written */)
		return 1;
	return 2;
}

int CSiji::CheckCat(short si, short se)
{
	int state = analysis->AgnGetCatState(se) != 0;
	unsigned char pos = analysis->AgnGetCatPos(se);

	if (se - si == 1 && pos & CATPOS_PREV)
		state = pos & ~CATPOS_PREV;
	if (se - si == 2 && pos & CATPOS_PREV2)
		state = pos & ~CATPOS_PREV2;
	return state;
}

int CSiji::GetKkrSyoForMeisiKeitai(short no)
{
	short i;
	short yogen = analysis->agnYogenPos2 != -1 ? analysis->agnYogenPos2 : analysis->agnYogenPos;
	HTBL2 *info;

	if (!(analysis->agnBunsetu[no].kakari & (AGNKAKARI_JOSI | AGNKAKARI_JOSI_2)))
		return -1;
	if (yogen > 0) { /* redundant as written */
		info = GetWordInfo(yogen - 1, 0);
		if (info->hinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI)
			return -1;
		if (HasImi(info->imiSize, info->imi, IMI_A18F))
			return -1;
		if (HasImi(info->imiSize, info->imi, IMI_A0D4))
			return -1;
	}
	for (i = no + 1; i <= yogen; i++) {
		if (i < analysis->agnActiveStart)
			continue;
		if (!(analysis->agnBunsetu[i].uke & (AGNUKE_DOSI | AGNUKE_KEIYOSI | AGNUKE_DOSI_2 | AGNUKE_KEIYOSI_2)))
			continue;
		if (CheckKkrSyoForMeisiKeitai(no, i) != 1)
			continue;
		keitai = SIJIKEITAI_KAKARI;
		return i;
	}
	return -1;
}

int CSiji::CheckKkrSyoForMeisiKeitai(short si, short se)
{
	if (analysis->AgnChkKkrJosi(si + 1, se - 1, analysis->agnBunsetu[si].josi & CATJOSI_CASE) != 1)
		return 0;
	if (analysis->AgnChkDosiNotRentai(si, se) != 1)
		return 0;
	if (analysis->AgnChkNextWord(si, se) != 1)
		return 0;
	/* Redundant as written: si is always indexSi, so this always returns and what comes after it never runs. */
	if ((!analysis->agnBunsetu[se].catPos && !(analysis->agnBunsetu[si + 1].catPos & CATPOS_PREV)
	        && !(analysis->agnBunsetu[si + 2].catPos & CATPOS_PREV2))
	    || si == indexSi) {
		if (analysis->agnBunsetu[si].josi & CATJOSI_HA && se != analysis->agnYogenPos
		    && se != analysis->agnYogenPos2)
			return 0;
		return 1;
	}
	if (se == analysis->agnYogenPos && !(analysis->agnBunsetu[si + 1].catPos & CATPOS_PREV)
	    && !(analysis->agnBunsetu[si + 2].catPos & CATPOS_PREV2)
	    && analysis->agnBunsetu[si].josi & (CATJOSI_WO | CATJOSI_NI)) {
		/* The category is only with who does it. */
		if (analysis->agnBunsetu[se - 1].josi & CATJOSI_GA && analysis->agnBunsetu[se].catPos & CATPOS_PREV
		    && analysis->AgnChkImiHumanAll(se - 1) == 1)
			return 1;
		if (se - si > 2 && analysis->agnBunsetu[se - 2].josi & CATJOSI_GA
		    && analysis->agnBunsetu[se].catPos & CATPOS_PREV2 && analysis->AgnChkImiHumanAll(se - 2) == 1)
			return 1;
		return 0;
	}
	return 0;
}

int CSiji::GetKakuSyoForMeisiKeitai(short no)
{
	short first;
	short second;
	short i;

	if (!(analysis->agnBunsetu[analysis->agnYogenPos].uke & (AGNUKE_DOSI | AGNUKE_DOSI_2)))
		return -1;
	if (analysis->agnYogenPos - analysis->agnLocalStart < 2)
		return -1;
	/* The two phrases that go with the predicate, from the last one. */
	first = -1;
	second = -1;
	for (i = analysis->agnYogenPos - 1; i >= analysis->agnLocalStart; i--) {
		if (!(analysis->agnBunsetu[i].kakari & (AGNKAKARI_OK | AGNKAKARI_OK_2)))
			continue;
		if (second == -1) {
			if (analysis->agnLocalStart + 1 <= i) {
				second = i;
				continue;
			} else {
				break;
			}
		}
		if (first == -1) { /* redundant as written; the same below */
			if (analysis->agnLocalStart <= i)
				first = i;
			break;
		}
	}
	if (first != -1 && second != -1 /* redundant as written */) {
		if (first == no) {
			keitai = SIJIKEITAI_KAKU_X;
			indexOther = second;
			return analysis->agnYogenPos;
		}
		if (second == no) {
			keitai = SIJIKEITAI_KAKU_Y;
			indexOther = first;
			return analysis->agnYogenPos;
		}
	}
	return -1;
}

/* Only the way SIJICAT_KANZEN, for the word indexSe. Nothing calls it. */
int CSiji::MatchSenkousiForKanzenIcchi()
{
	CRingShort end = buf.GetTail();
	CRingShort start = end; /* redundant as written */
	CPUChar stem;
	HTBL2 *info;
	short *order;
	short bunCount;
	short i = 0;

	while (1) {
		start = buf.GetBunTou(end);
		if (start == end)
			break;
		bunCount = buf.GetBunCount(start);
		if (bunCount > SENKOUSI_BUN_MAX)
			break;
		order = buf.SetSenkousiOrder(start, end, 0);
		for (state = 0; state < 2; state++) {
			info = GetWordInfo(indexSe, state);
			if (info->fuzoLen == BUNSETU2_NONE)
				continue;
			if (!HinTaigen(info->hinsi))
				continue;
			stem = yomiSe.LeftWithout(info->fuzoLen);
			for (i = 0; order[i] != -1; i++) {
				if (CatKanzenIcchi(start + order[i], stem, info->hinsi))
					return 1;
			}
		}
		i++;
		end = start;
	}
	return 0;
}

int CSiji::SetSenkousiAreaForRentaiKeitai()
{
	short i;
	short bunCount;
	CRingShort tail = buf.GetTail();
	CRingShort end = tail;
	CRingShort start = tail; /* redundant as written */
	short toten = GetNumOfToten(indexSi);

	/* From the second clause on, only what begins with the clause before, if that is 3 phrases back or more. */
	if (toten > 0) {
		short len = indexSi - (toten == 1 ? analysis->agnScopeStart : totenPos[toten - 2] + 1);

		/* The ring has as many places: with the greatest len `start` is `end`, and nothing is examined. */
		if (len > SENKOUSI_DISTANCE_MAX)
			len = SENKOUSI_DISTANCE_MAX;
		if (len >= 3) {
			start = end - len;
			return MatchSenkousiForRentaiKeitai(start, end, 0);
		}
	}
	for (i = 0; 1; i++) { /* redundant as written: nothing reads i */
		start = buf.GetBunTou(end);
		if (start == end)
			break;
		bunCount = buf.GetBunCount(start);
		if (bunCount > SENKOUSI_BUN_MAX)
			break;
		if (tail - start > SENKOUSI_DISTANCE_MAX) { /* redundant as written: the ring is not longer */
			start = tail - SENKOUSI_DISTANCE_MAX;
			if (tail - end >= SENKOUSI_DISTANCE_MAX)
				return 0;
		}
		if (MatchSenkousiForRentaiKeitai(start, end, bunCount))
			return 1;
		end = start;
	}
	return 0;
}

int CSiji::MatchSenkousiForRentaiKeitai(const CRingShort &start, const CRingShort &end, short bunCount)
{
	short i;
	CRingShort no;
	HTBL2 *info;
	short *order = buf.SetSenkousiOrder(start, end, 0);
	CPUChar stem;
	int hasImi;
	short uke;

	for (state = 0; state < 2; state++) {
		info = GetWordInfo(indexSe, state);
		if (info->fuzoLen == BUNSETU2_NONE)
			continue;
		if (!HinTaigen(info->hinsi))
			continue;
		stem = yomiSe.LeftWithout(info->fuzoLen);
		if (catKinds & SIJICAT_KANZEN && bunCount <= SENKOUSI_BUN_KANZEN) { /* redundant as written */
			for (i = 0; order[i] != -1; i++) {
				no = start + order[i];
				if (CatKanzenIcchi(no, stem, info->hinsi))
					return 1;
			}
		}
		/* Redundant as written: catKinds never has this way. */
		if (catKinds & SIJICAT_BUBUN && bunCount <= SENKOUSI_BUN_BUBUN) {
			for (i = 0; order[i] != -1; i++) {
				no = start + order[i];
				if (CatBubunIcchi(no, stem, info->hinsi))
					return 1;
			}
		}
		analysis->AgnKkrMatInit(indexSi, indexSe);
		analysis->agnUkeKoho = state == 0 ? AGNKOHO_1 : AGNKOHO_2;
		analysis->agnUkePos = indexSe; /* redundant as written */
		uke = analysis->AgnKkrGetUke();
		if (uke != 1)
			continue;
		if (catKinds & SIJICAT_JOUIGO /* redundant as written */ && bunCount <= SENKOUSI_BUN_JOUIGO) {
			hasImi = !(info->hinsi[HINPOS_APPINFO] & ANLHIN_NO_IMI);
			if (!hasImi)
				continue;
			for (i = 0; order[i] != -1; i++) {
				no = start + order[i];
				if (CatJouigoKaigo(no, stem, info->hinsi))
					return 1;
			}
		}
		if ((state == 0 || state == 1) /* redundant as written */ && catKinds & SIJICAT_DAIKOU
		    && bunCount <= SENKOUSI_BUN_DAIKOU) {
			keitai = SIJIKEITAI_KAKARI;
			for (i = 0; order[i] != -1; i++) {
				no = start + order[i];
				/* The further back, the more likely it has to be. */
				if (buf.GetSenkousiPoint(no) < bunCount)
					continue;
				if (CatDaikouSiji(no))
					return 1;
			}
		}
	}
	return 0;
}

int CSiji::SetSenkousiAreaForMeisiKeitai()
{
	CRingShort tail = buf.GetTail();
	CRingShort end = tail;
	CRingShort start = tail; /* redundant as written */
	short i;
	short bunCount;
	short toten = GetNumOfToten(indexSi);

	if (toten > 0) {
		short len = indexSi - (toten == 1 ? analysis->agnScopeStart : totenPos[toten - 2] + 1);

		/* The ring has as many places: with the greatest len `start` is `end`, and nothing is examined. */
		if (len > SENKOUSI_DISTANCE_MAX)
			len = SENKOUSI_DISTANCE_MAX;
		if (len >= 3) {
			start = end - len;
			return MatchSenkousiForMeisiKeitai(start, end, 0);
		}
	}
	for (i = 0; 1; i++) { /* redundant as written: nothing reads i */
		start = buf.GetBunTou(end);
		if (start == end)
			break;
		bunCount = buf.GetBunCount(start);
		if (bunCount > SENKOUSI_BUN_MEISI)
			break;
		if (tail - start > SENKOUSI_DISTANCE_MAX) { /* redundant as written: the ring is not longer */
			start = tail - SENKOUSI_DISTANCE_MAX;
			if (tail - end >= SENKOUSI_DISTANCE_MAX)
				return 0;
		}
		if (MatchSenkousiForMeisiKeitai(start, end, bunCount))
			return 1;
		end = start;
	}
	return 0;
}

int CSiji::MatchSenkousiForMeisiKeitai(const CRingShort &start, const CRingShort &end, short bunCount)
{
	short i;
	HTBL2 *info;
	short *order = buf.SetSenkousiOrder(start, end, 1);
	CRingShort no;
	short uke;

	for (state = 0; state < 2; state++) {
		info = GetWordInfo(indexSe, state);
		if (info->fuzoLen == BUNSETU2_NONE)
			continue;
		analysis->agnUkeKoho = state == 0 ? AGNKOHO_1 : AGNKOHO_2;
		if (keitai == SIJIKEITAI_KAKARI) {
			analysis->AgnKkrMatInit(indexSi, indexSe);
			if (analysis->AgnChkRejectReigaiYomi(indexSe, analysis->agnUkeKoho) == 1)
				uke = analysis->AgnKkrGetUke();
			else
				uke = 0;
		} else if (keitai == SIJIKEITAI_KAKU_X) {
			analysis->AgnKakuMatInit(indexSi, indexOther, indexSe);
			uke = analysis->AgnKakuGetUke();
		} else if (keitai == SIJIKEITAI_KAKU_Y) {
			analysis->AgnKakuMatInit(indexOther, indexSi, indexSe);
			uke = analysis->AgnKakuGetUke();
		}
		if (uke == 1) {
			for (i = 0; order[i] != -1; i++) {
				no = start + order[i];
				if (buf.GetSenkousiPoint(no) < bunCount - 1)
					continue;
				if (CatDaikouSiji(no))
					return 1;
			}
		}
	}
	return 0;
}

int CSiji::CatKanzenIcchi(const CRingShort &no, const CPUChar &stem, const unsigned char (&hinsi)[16])
{
	unsigned char hinsiSe[16];

	senkousi = buf.GetPBD(no);
	copynum(sizeof(hinsiSe), hinsi, hinsiSe);
	/* Without another noun before it, a suffix or a counter counts as any noun. */
	if (!meisiNum)
		hinsiSe[HINPOS_MEISHI] |= ANLHIN_MEISHI;
	if (!MatchHinsi(hinsiSe, senkousi->hinsi))
		return 0;
	if (stem != senkousi->GetCucJirituYomi())
		return 0;
	/* A numeral stays as it is. */
	if (hinsiSe[HINPOS_MEISHI] & ANLHIN_SUSHI && senkousi->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)
		return 1;

	CPUChar hyoki;
	IMI_INF imi;
	unsigned char dicHinsi[16];
	short result;
	int found = 0; /* unused, but part of the layout */

	InitYomiOfDic(stem);
	while (1) {
		result = GetHyokiFromDic(hyoki, dicHinsi, imi);
		if (result == -1)
			return 0;
		if (hyoki != senkousi->GetCucJirituHyoki())
			continue;
		if (!MatchHinsi(hinsiSe, dicHinsi))
			continue;
		break;
	}

	TANGO_INF tango;

	GetTangoInfoFromDic(tango);
	catKind = SIJICAT_KANZEN;
	CatGenteiSiji(tango, dicHinsi);
	catKind = 0;
	return 1;
}

/* It never runs, because catKinds never has SIJICAT_BUBUN. */
int CSiji::CatBubunIcchi(const CRingShort &no, const CPUChar &stem, const unsigned char (&hinsi)[16])
{
	int isAll = 0; /* redundant as written: it is never 1 */

	senkousi = buf.GetPBD(no);
	if (!senkousi->IsTaigen())
		return 0;

	CPUChar yomi = senkousi->GetCucJirituYomi();
	CPUChar hyoki = senkousi->GetCucJirituHyoki();

	if (!stem.IsSetubiOf(yomi))
		return 0;

	CPUChar dicHyoki;
	IMI_INF imi;
	unsigned char dicHinsi[16];
	short result;
	int isSetubigo = 0;

	InitYomiOfDic(stem);
	while (1) {
		result = GetHyokiFromDic(dicHyoki, dicHinsi, imi);
		if (result == -1)
			return 0;
		if (!dicHyoki.IsSetubiOf(hyoki))
			continue;
		if (dicHinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO)
			isSetubigo = 1;
		if (!(dicHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU))
			continue;
		if (!MatchHinsi(hinsi, dicHinsi))
			continue;
		break;
	}

	TANGO_INF tango;
	unsigned char tangoHinsi[16];

	GetTangoInfoFromDic(tango);
	copynum(sizeof(tangoHinsi), dicHinsi, tangoHinsi);

	/* The word can be a suffix in another entry of the dictionary. */
	CPUChar tangoHyoki(tango.hyoki);

	while (1) {
		result = GetHyokiFromDic(dicHyoki, dicHinsi, imi);
		if (result == -1)
			break;
		if (dicHyoki == tangoHyoki && dicHinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO)
			isSetubigo = 1;
	}
	if (!isAll && tangoHyoki.GetLen() == hyoki.GetLen())
		return 0;
	if (!isAll) {
		/* What is before it in the antecedent has to be a prefix or, if the word can be a suffix, a noun. */
		CPUChar restYomi = yomi.LeftWithout(stem.GetLen());
		CPUChar restHyoki = hyoki.LeftWithout(tangoHyoki.GetLen());

		InitYomiOfDic(restYomi);
		while (1) {
			result = GetHyokiFromDic(dicHyoki, dicHinsi, imi);
			if (result == -1)
				return 0;
			if (dicHyoki != restHyoki)
				continue;
			if (dicHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU && isSetubigo)
				break;
			if (dicHinsi[HINPOS_MEISHI] & ANLHIN_SETTOGO)
				break;
		}
	}
	catKind = SIJICAT_BUBUN;
	CatGenteiSiji(tango, tangoHinsi);
	catKind = 0;
	return 1;
}

/* The words are in the second group of kyoTbl: CAnalysis::AgnKkrGetUke() has put them there. */
int CSiji::CatJouigoKaigo(const CRingShort &no, const CPUChar &stem, const unsigned char (&hinsi)[16])
{
	short i;
	short j;
	short pos;
	unsigned char k;
	short list;
	short num;
	KYO_TBL *kyo;
	unsigned short imi;
	unsigned short listImi;

	senkousi = buf.GetPBD(no);
	if (!senkousi->IsTaigen())
		return 0;
	if (senkousi->imi.size == 0)
		return 0;
	for (i = KYOGROUP_B * KYOTBL_GROUP; analysis->kyoTbl[i].kind != KYOKIND_END; i++) {
		kyo = &analysis->kyoTbl[i];
		if (kyo->kind != KYOKIND_DIC)
			continue;
		m0string(&analysis->catLocB, sizeof(analysis->catLocB));
		analysis->CatGetLoc(&analysis->catLocB, i);
		if ((list = analysis->catLocB.jouigoList) == 0)
			continue;
		num = analysis->kyoBuf[list];
		for (k = 0; k < senkousi->imi.size; k += 2) {
			imi = senkousi->imi.imi[k] << 8 | senkousi->imi.imi[k + 1];
			pos = list + 1;
			for (j = 0; j < num; j++) {
				listImi = analysis->kyoBuf[pos] << 8 | analysis->kyoBuf[pos + 1];
				if (imi == listImi && MatchHinsi(hinsi, kyo->hinsi)) {
					TANGO_INF tango;

					GetTangoInfoFromKyo(tango, analysis->kyoBuf, *kyo);

					CPUChar hyoki(tango.hyoki);

					if (CheckCity(senkousi->GetCucJirituHyoki(), hyoki, imi)) {
						catKind = SIJICAT_JOUIGO;
						CatGenteiSiji(tango, kyo->hinsi);
						catKind = 0;
						return 1;
					}
				}
				pos += CATREC_JOUIGO_SIZE;
			}
		}
	}
	return 0;
}

int CSiji::CheckCity(const CPUChar &name, const CPUChar &word, unsigned short imi)
{
	if (imi != IMI_CHIMEI_1 && imi != IMI_CHIMEI_2 && imi != IMI_CHIMEI_3 && imi != IMI_CHIMEI_4)
		return 1;
	return name.RightOf(word.GetLen()) == word;
}

void CSiji::GetTangoInfoFromKyo(TANGO_INF &tango, const unsigned char *buf, const KYO_TBL &kyo)
{
	tango.hyokiNo = kyo.hyokiNo;
	CPUChar((unsigned char *)buf + kyo.hyokiPos, (short)kyo.hyokiLen * 2).CopyToPwz(tango.hyoki);
	tango.imi.size = kyo.imiSize;
	copynum(tango.imi.size, kyo.imiPos + 1 + buf, tango.imi.imi);
	tango.bunya.size = kyo.bunyaSize;
	copynum(tango.bunya.size, buf + kyo.bunyaPos, tango.bunya.bunya);
	return;
}

int CSiji::CatGenteiSiji(const TANGO_INF &tango, const unsigned char (&hinsi)[16])
{
	analysis->AgnKkrMatInit(indexSi, indexSe);
	analysis->subKoho[2 + state].Clear();
	analysis->kohoB = &analysis->subKoho[2 + state];
	analysis->defaultKohoB = &analysis->subKoho[2 + state];
	analysis->catB->tango = tango;
	copynum(sizeof(analysis->catB->hinsi), hinsi, analysis->catB->hinsi);

	CPUChar hyoki = senkousi->GetCucJirituHyoki();

	hyoki.CopyToPwz(analysis->catB->pairHyoki);

	CPUChar yomi = GetKanaString(indexSe);
	CPUChar attr = GetKanaAttribute(indexSe);

	analysis->kohoB->len = yomi.GetLen();

	HTBL2 *info = GetWordInfo(indexSe, state);

	analysis->kohoB->partLen[KOHOPART_WORD] = analysis->kohoB->len - info->fuzoLen;

	short kohoNo = state == 0 ? AGNKOHO_1 : AGNKOHO_2;
	short result = analysis->AgnChgUke(indexSi, indexSe, yomi, attr, analysis->kohoB, analysis->catB, kohoNo);

	return result != 0;
}

/* Compares the word with the antecedent, as if this stood where the pointing word is. */
int CSiji::CatDaikouSiji(const CRingShort &no)
{
	short result = CATRES_NONE;
	short kakari = 0; /* redundant as written */

	senkousi = buf.GetPBD(no);
	if (!senkousi->IsTaigen())
		return 0;
	if (catKinds & SIJICAT_MEISI
	    && FindString(senkousi->GetCucJirituHyoki(), (unsigned char **)m_ppwzMeisiSijisi_JiHyoki) != -1)
		return 0;
	if (!(catKinds & SIJICAT_SONO) && !IsImiMeisiKeitai(senkousi->imi))
		return 0;
	if (catKinds & SIJICAT_MEISI && senkousi->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN && !senkousi->kakari)
		return 0;
	if (catKinds & SIJICAT_RENTAI && (HasImi(senkousi->imi, IMI_A088) || HasImi(senkousi->imi, IMI_A18F)))
		return 0;
	if (senkousi->hinsi[HINPOS_KOYU] & (ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA))
		return 0;
	if (senkousi->hinsi[NUM_04] & HINSI4_NOT_SENKOUSI)
		return 0;
	if (!MergeSenkousiSijisi())
		return 0;

	catKind = SIJICAT_DAIKOU;
	analysis->agnKakariKoho = AGNKOHO_1;
	if (keitai == SIJIKEITAI_KAKARI) {
		kakari = analysis->AgnKkrGetKakari();
		if (kakari == 1)
			result = analysis->AgnKkrMatBunsetu();
	} else if (keitai == SIJIKEITAI_KAKU_X || keitai == SIJIKEITAI_KAKU_Y) {
		kakari = analysis->AgnKakuGetKakari();
		if (kakari == 1)
			result = analysis->AgnKakuMatBunsetu();
	} else {
	}
	catKind = 0;
	return result == CATRES_FOUND;
}

int CSiji::IsImiMeisiKeitai(const IMI_INF &imi)
{
	short j;
	unsigned char high;
	unsigned short no;
	unsigned char i;

	for (i = 0; i < imi.size; i += 2) {
		high = imi.imi[i];
		if (high == IMI_HUMAN) /* only "sono" stands for a person */
			return 0;
		no = high << 8 | imi.imi[i + 1];
		for (j = 0; m_pusMeisi_Ignore_Imi[j]; j++) {
			if (no == m_pusMeisi_Ignore_Imi[j])
				return 0;
		}
	}
	return 1;
}

int CSiji::MergeSenkousiSijisi()
{
	unsigned char no[] = { KANA_NO, 0 };
	CPUChar strNo(no, 1);
	HTBL2 *info = GetWordInfo(indexSi, 0);
	CPUChar fuzo = GetKanaString(indexSi).RightOf(info->fuzoLen);
	/* It stays as it is when `fuzo` changes: only the attributes of the word are read. */
	CPUChar fuzoAttr = GetKanaAttribute(indexSi).RightOf(info->fuzoLen);

	if (catKinds & SIJICAT_SONO)
		fuzo = strNo;
	/* The noun of a verb with "suru" goes without "no". */
	if (fuzo == strNo
	    && (senkousi->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_SAHEN || senkousi->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN))
		fuzo.SetFromPsz((unsigned char *)"");
	yomiK.Set(yomiKBuf, 0);
	if (!yomiK.Append(senkousi->GetCucJirituYomi(), sizeof(yomiKBuf)))
		return 0;
	if (!yomiK.Append(fuzo, sizeof(yomiKBuf)))
		return 0;
	attrK.Set(attrKBuf, 0);
	if (!attrK.Append(senkousi->GetCucJirituAtr(), sizeof(attrKBuf)))
		return 0;
	if (!attrK.Append(fuzoAttr, sizeof(attrKBuf)))
		return 0;
	hyokiK.Set(hyokiKBuf, 0);
	if (!hyokiK.Append(senkousi->GetCucJirituHyoki(), SIJI_HYOKI_SIZE - 2))
		return 0;
	if (!hyokiK.AppendConverted(fuzo, analysis->engine, SIJI_HYOKI_SIZE - 2))
		return 0;
	copynum(sizeof(infoK), info, &infoK);
	infoK.hyokiSize = senkousi->jirituHyokiLen;
	infoK.fuzoLen = fuzo.GetLen();
	infoK.hyokiNo = senkousi->hyokiNo;
	copynum(sizeof(infoK.hinsi), senkousi->hinsi, infoK.hinsi);
	SetImi(infoK, senkousi->imi);
	SetBunya(infoK, senkousi->bunya);
	if (infoK.hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN) {
		infoK.hinsi[HINPOS_DOSHI] &= ~ANLHIN_SAHEN;
		infoK.hinsi[HINPOS_MEISHI] |= ANLHIN_MEISHI_SAHEN;
	}
	return 1;
}

void CSiji::InitYomiOfDic(const CPUChar &yomi)
{
	analysis->dicGetCall = DICCALL_BUN_FIRST; /* redundant as written */
	yomi.CopyToPsz(analysis->findYomi);
	dicNum = 0;
}

short CSiji::GetHyokiFromDic(CPUChar &hyoki, unsigned char (&hinsi)[16], IMI_INF &imi)
{
	short result;

	analysis->dicGetCall = dicNum == 0 ? DICCALL_BUN_FIRST : DICCALL_BUN_NEXT;
	result = analysis->DicGet();
	hyoki.Set((unsigned char *)analysis->findHyoki, analysis->findHyokiLen * 2);
	copynum(sizeof(analysis->findHinsi), analysis->findHinsi, hinsi);
	imi = analysis->findImi;
	dicNum++;
	return result;
}

void CSiji::GetTangoInfoFromDic(TANGO_INF &tango)
{
	tango.hyokiNo = analysis->findHyokiNo;
	tango.imi = analysis->findImi;
	tango.bunya = analysis->findBunya;
	mstrcpy_w(tango.hyoki, analysis->findHyoki);
}

/* A clause ends with a comma after "ga", "mo" or "aru ijou". After eight of them all the rest is one. Returns 1. */
int CSiji::SetTotenPos(short start, short end)
{
	HTBL2 *info;
	HTBL2 *next;
	CPUChar word;
	CPUChar fuzo;
	unsigned char *p;
	unsigned short izyou[] = { 0x4EE5, 0x4E0A, 0 };
	CPUChar strIzyou(izyou);
	short i;
	short num;

	for (i = start, num = 0; i <= end && num < TOTEN_MAX - 2; i++) {
		info = GetWordInfo(i, 0);
		word = GetMentionString(i).LeftOf(info->hyokiSize);
		fuzo = GetKanaString(i).RightOf(info->fuzoLen);
		if (analysis->agnBunsetu[i].kugiri & AGNKUGIRI_TOUTEN) {
			next = i != end ? GetWordInfo(i + 1, 0) : 0;
			if (fuzo.GetLen() > 0)
				fuzo = fuzo.LeftWithout(1);
		} else if (i < end && analysis->agnBunsetu[i + 1].kugiri & AGNKUGIRI_TOUTEN_ONLY) {
			next = i != end - 1 ? GetWordInfo(i + 2, 0) : 0;
		} else {
			continue;
		}
		if (fuzo.GetLen() == 0 && next) {
			/* "... de aru ijou" (since it is ...) */
			if (word == strIzyou && i - 1 >= start && GetWordInfo(i - 1, 0)->fuzoLen >= 2) {
				p = GetKanaString(i - 1).RightOf(2);
				if (*p == KANA_A && *(p + 1) == KANA_RU)
					totenPos[num++] = i;
			}
			/* Redundant as written: without attached words nothing below applies. */
			if ((info->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU
			        || info->hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO)
			    && (next->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU
			        || next->hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO))
				continue;
		}
		/* "ga" and "mo" end a clause after a predicate, not alone after a noun. */
		if (fuzo.GetLen() >= 2) {
			p = fuzo.RightOf(2);
			if (*p == KANA_KA && *(p + 1) == KANA_DAKUTEN) {
				if (fuzo.GetLen() == 2 && info->hinsi[HINPOS_MEISHI])
					continue;
				totenPos[num++] = i;
			}
		}
		if (fuzo.GetLen() > 0 && fuzo.RightOf(1).GetUChar(0) == KANA_MO) {
			if (fuzo.GetLen() == 1 && info->hinsi[HINPOS_MEISHI])
				continue;
			totenPos[num++] = i;
		}
	}
	if (num > 0 && totenPos[num - 1] == end) {
		totenPos[num++] = -1;
		return num < TOTEN_MAX;
	}
	totenPos[num++] = end;
	totenPos[num++] = -1;
	return num <= TOTEN_MAX;
}

/* The number in totenPos of the end of the clause that has the phrase. */
short CSiji::GetNumOfToten(short no)
{
	short i;

	for (i = 0; totenPos[i] != -1; i++) {
		if (no <= totenPos[i])
			return i;
	}
	return -1;
}

void CSiji::SepOutKohoAgn2()
{
	if (analysis->subKohoAgn2.state) {
		analysis->engine->outDaian.hyokiSize = 0;
		analysis->engine->outDaian.fuzoLen =
		    analysis->subKohoAgn2.len - analysis->subKohoAgn2.partLen[KOHOPART_WORD];
		analysis->engine->outDaian.hyokiNo = 0;
		copynum(sizeof(analysis->engine->outDaian.hinsi), analysis->subKohoAgn2.hinsi,
		    analysis->engine->outDaian.hinsi);
		analysis->engine->outDaian.route = analysis->subKohoAgn2.route;
		analysis->engine->outDaian.katuGobiLen =
		    analysis->subKohoAgn2.partLen[KOHOPART_GOBI] > analysis->subKohoAgn2.partLen[KOHOPART_WORD]
		    ? analysis->subKohoAgn2.partLen[KOHOPART_GOBI] - analysis->subKohoAgn2.partLen[KOHOPART_WORD]
		    : 0;
		analysis->engine->outDaian.kakari = analysis->subKohoAgn2.kakari;
		/* The lengths are still those of the phrase before, but nothing uses them in bunsetuDaian. */
		analysis->engine->outDaian.tangokanLen = analysis->engine->jikohoWordLen;
		analysis->engine->outDaian.wordLenMax = analysis->engine->jikohoWordLenMax;
		analysis->engine->outDaian.imiSize = 0;
		analysis->engine->outDaian.bunyaSize = 0;
		analysis->engine->outDaian.repNo = 0;
	} else {
		analysis->engine->outDaian.fuzoLen = BUNSETU2_NONE;
	}
}

/*
 * Looks for a noun with attached words, that do not begin with "to" or "ka". It cannot be as long as the word of koho,
 * unless that is a numeral. koho has to be a noun, a numeral, an adjectival noun, an adverb or a word as "kono".
 * Returns 1 if there is one, with its number in subKoho.
 */
int CSiji::SepSftAgn2SelectKohoB(short *no, KHSUB *koho)
{
	if (koho->partLen[KOHOPART_SETTOGO] || koho->suusiLen)
		return 0;

	unsigned char (&hinsi)[16] = koho->hinsi;
	unsigned char wordLen = koho->partLen[KOHOPART_WORD];

	if (!(hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL || hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI
	        || hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO || hinsi[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI
	        || hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI))
		return 0;

	KHSUB *kh;
	unsigned char len;
	unsigned char c;
	short i;

	for (i = analysis->bunNo * SUBKOHO_GROUP; 1; i++) {
		kh = &analysis->subKoho[i];
		if (!kh->state)
			break;
		if (kh->partLen[KOHOPART_SETTOGO] || kh->suusiLen)
			continue;
		len = kh->partLen[KOHOPART_WORD];
		c = *(analysis->yomi + (analysis->start + len));
		if (kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL
		    && (wordLen != len || hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI) && len < kh->len && c != KANA_TO
		    && c != KANA_KA) {
			*no = i;
			return 1;
		}
	}
	return 0;
}

/* Only while a word is given to a phrase (catKind). Returns 0, and an empty form, if there is no room. */
int CSiji::InsertSharpInHyoki(unsigned short *hyoki)
{
	short i;

	if (!catKind) /* redundant as written */
		return 1;
	i = mstrlen_w(hyoki);
	if (i + 2 > PAIR_HYOKI_MAX) {
		*hyoki = 0;
		return 0;
	}
	for (; i >= 0; i--)
		*(hyoki + i + 1) = *(hyoki + i);
	*hyoki = UCS_SHARP;
	return 1;
}

/* A pointing word that modifies a noun, for which the antecedent stands: the word has to be a noun. */
int CSiji::CheckRentaiKeitai(const unsigned char (&hinsi)[16])
{
	if (catKind & SIJICAT_DAIKOU && catKinds & SIJICAT_RENTAI) {
		if (hinsi[HINPOS_MEISHI])
			return 1;
		return 0;
	}
	return 1;
}

CPUChar CSiji::GetKanaString(short no)
{
	unsigned char *str;
	short len = analysis->AgnGetKanaString(no, &str);

	return CPUChar(str, len);
}

CPUChar CSiji::GetKanaAttribute(short no)
{
	unsigned char *attr;
	short len = analysis->AgnGetKanaAttribute(no, &attr);

	return CPUChar(attr, len);
}

CPUChar CSiji::GetMentionString(short no)
{
	unsigned short *str;
	short len = analysis->AgnGetMentionString(no, &str);

	return CPUChar((unsigned char *)str, len * 2);
}

HTBL2 *CSiji::GetWordInfo(short no, short daian)
{
	short i;

	if (daian == 0)
		return analysis->AgnGetWordInfo(no);
	i = no - analysis->agnActiveStart;
	if (daian == 1)
		return &analysis->engine->bunsetu2[i];
	if (daian == 2)
		return &analysis->engine->bunsetuDaian[i];
	return 0;
}
