/*
 * CKouseiCmntData: the comments that are data for the proofreading (kousei): how their strings are read, and the list
 * of those of the phrases on the screen.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "constkousei.h"
#include "canalysis.h"
#include "kana.h"
#include "kouseicmntdata.h"
#include "kouseidata.h"
#include "mstrlen.h"

static int GetPartLen(const unsigned short *str);
static unsigned char *MakeYomi(const unsigned short *str, int len);

CKouseiCmntData::CKouseiCmntData(int bunsetuPos, const tagCMNTGET &cmnt)
{
	this->bunsetuPos = bunsetuPos;
	next = 0;
	id = cmnt.id;
	if (cmnt.subKosu > CMNT_KOSU_MAX) {
		id = CMNT_NONE;
		return; /* redundant as written */
	}
}

CKouseiCmntData::~CKouseiCmntData()
{}

CGoyouCmntData::CGoyouCmntData(int bunsetuPos, const tagCMNTGET &cmnt) : CKouseiCmntData(bunsetuPos, cmnt)
{
	int i;
	int len;
	const unsigned short *p;
	int parts;
	unsigned short type;

	comment = 0;
	matchDataNum = 0;
	for (i = 0; i < CMNT_KOSU_MAX; i++) {
		match[i].fuzo = 0;
		match[i].yomi = 0;
		match[i].hyoki = 0;
		match[i].renyoSyusyokuOK = 0;
	}
	if (id != CMNT_GOYOU || !cmnt.str[0] || !cmnt.subKosu
	    || cmnt.subKosu > CMNT_KOSU_MAX) /* redundant as written */
		return;
	len = mstrlen_w(cmnt.str);
	comment = new unsigned short[len + 1];
	mstrcpy_w(comment, cmnt.str);
	for (i = 0; i < cmnt.subKosu; i++) {
		parts = 0; /* redundant as written */
		for (parts = 1, p = cmnt.sub[i]; *p; p++) {
			if (WC_HALFWIDTH_COMMA == *p)
				parts++;
		}
		if (parts != GOYOU_PART_NUM)
			continue;
		p = cmnt.sub[i];
		len = GetPartLen(p);
		if (len > 0)
			match[matchDataNum].fuzo = MakeYomi(p, len);
		p += len + 1;
		len = GetPartLen(p);
		/* Two digits: whether a modifier can stand between the words, and the type. */
		match[matchDataNum].renyoSyusyokuOK = WC_HALFWIDTH_0 != *p;
		type = p[1] - WC_HALFWIDTH_0;
		match[matchDataNum].type = type;
		p += len + 1;
		len = GetPartLen(p);
		if (len > 0)
			match[matchDataNum].yomi = MakeYomi(p, len);
		p += len + 1;
		len = GetPartLen(p);
		if (len > 0) {
			match[matchDataNum].hyoki = new unsigned short[len + 1];
			mstrcpy_w(match[matchDataNum].hyoki, p);
		}
		matchDataNum++;
	}
}

CGoyouCmntData::~CGoyouCmntData()
{
	int i;

	delete comment;
	for (i = 0; i < CMNT_KOSU_MAX; i++) {
		delete match[i].fuzo;
		delete match[i].yomi;
		delete match[i].hyoki;
	}
}

/* The characters up to the comma. */
static int GetPartLen(const unsigned short *str)
{
	int i;

	for (i = 0; str[i] && WC_HALFWIDTH_COMMA != str[i]; i++)
		;
	return i;
}

/* From UCS-2 to the 8-bit characters of a reading (yomi). Returns 0 if one of them cannot be in it. */
static unsigned char *MakeYomi(const unsigned short *str, int len)
{
	int i;
	unsigned char *const yomi = new unsigned char[len + 1];
	unsigned char *dst;

	if (!yomi)
		return 0;
	for (i = 0, dst = yomi; i < len; i++) {
		if (str[i] >= ' ' && str[i] <= '~') {
			*dst++ = str[i];
		} else if (WC_HALFWIDTH_KANA_START <= str[i] && str[i] <= WC_HALFWIDTH_KANA_END) {
			*dst++ = (unsigned char)(str[i] - WC_HALFWIDTH_KANA_START) + KANA_KUTEN;
		} else {
			delete yomi;
			return 0;
		}
	}
	*dst = 0;
	return yomi;
}

CKanaCmntData::CKanaCmntData(int bunsetuPos, const tagCMNTGET &cmnt) : CKouseiCmntData(bunsetuPos, cmnt)
{
	trueYomi = 0; /* redundant as written */

	const int len = mstrlen_w(cmnt.str);

	trueYomi = new unsigned short[len + 1];
	if (trueYomi)
		mstrcpy_w(trueYomi, cmnt.str);
}

CKanaCmntData::~CKanaCmntData()
{
	delete trueYomi;
}

CKouseiCmntDataList::CKouseiCmntDataList()
{
	head = cur = prev = 0;
}

CKouseiCmntDataList::~CKouseiCmntDataList()
{
	init();
}

void CKouseiCmntDataList::init()
{
	CKouseiCmntData *data;

	data = first();
	while (data)
		data = remove();
	head = prev = cur = 0;
}

CKouseiCmntData *CKouseiCmntDataList::first()
{
	prev = 0;
	cur = head;
	return cur;
}

CKouseiCmntData *CKouseiCmntDataList::next()
{
	prev = cur;
	cur = cur->getNextKouseiCmntData();
	return cur;
}

/* After the current item, which the new one becomes. */
void CKouseiCmntDataList::append(CKouseiCmntData *data)
{
	if (!cur) {
		head = data;
		data->next = 0;
	} else {
		data->next = cur->getNextKouseiCmntData();
		cur->next = data;
	}
	prev = cur;
	cur = data;
}

void CKouseiCmntDataList::appendFirst(CKouseiCmntData *data)
{
	if (!head)
		data->next = 0;
	else
		data->next = head;
	head = cur = data;
	prev = 0;
}

CKouseiCmntData *CKouseiCmntDataList::remove()
{
	if (cur == head) {
		head = cur->getNextKouseiCmntData();
		delete cur;
		cur = head;
	} else {
		prev->next = cur->getNextKouseiCmntData();
		delete cur;
		cur = prev->getNextKouseiCmntData();
	}
	return cur;
}

void CKouseiCmntDataList::appendAt(int pos, const tagCMNTGET &cmnt)
{
	CKouseiCmntData *data;
	CKouseiCmntData *p;

	switch (cmnt.id) {
	case CMNT_WRONG_KANA:
	case CMNT_KYOYOU_KANA:
	case CMNT_REKISI_KANA:
		data = new CKanaCmntData(pos, cmnt);
		break;
	case CMNT_GOYOU:
		data = new CGoyouCmntData(pos, cmnt);
		break;
	default:
		data = 0;
		break;
	}
	if (data) {
		p = first();
		if (!p || p->getBunsetuPos() > pos) {
			appendFirst(data);
		} else {
			while (p) {
				if (!p->getNextKouseiCmntData() || p->getNextKouseiCmntData()->getBunsetuPos() > pos)
					break;
				p = next();
			}
			append(data);
		}
	} else {
		/* Not a comment for the proofreading, or no memory */
	}
}

void CKouseiCmntDataList::moveLeft(int n)
{
	CKouseiCmntData *data;

	if (!n)
		return;
	data = first();
	while (data) {
		if (data->getBunsetuPos() < n) {
			data = remove();
			continue;
		}
		data->bunsetuPos -= n;
		data = next();
	}
}

void CKouseiCmntDataList::clearAt(int pos)
{
	CKouseiCmntData *data;

	data = first();
	while (data) {
		if (data->getBunsetuPos() == pos) {
			data = remove();
			continue;
		} else if (data->getBunsetuPos() > pos) {
			break;
		}
		data = next();
	}
}

CKouseiCmntData *CKouseiCmntDataList::getFirst(int pos)
{
	CKouseiCmntData *data;

	data = first();
	while (data) {
		if (pos == data->getBunsetuPos())
			return data;
		else if (data->getBunsetuPos() > pos)
			return 0;
		data = next();
	}
	return 0;
}

CKouseiCmntData *CKouseiCmntDataList::getNext(int pos)
{
	CKouseiCmntData *data;

	data = next();
	if (data && data->getBunsetuPos() == pos)
		return data;
	return 0;
}
