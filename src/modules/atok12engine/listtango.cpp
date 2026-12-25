/*
 * The list of the words that a search gives for one reading. Two words with the same written form and the same part of
 * speech are one word of the list, which has the marks of both.
 */

#include "constatok.h"
#include "constdic.h"
#include "atokerror.h"
#include "catinfo.h"
#include "kgrinf.h"
#include "listtango.h"
#include "memutil.h"
#include "tango.h"

/* A word of the list. */
struct tagLISTTANGO {
	unsigned long unk_0; /* unused, but part of the layout */
	unsigned short hyoki[DIC_HYOKI_SIZE];
	unsigned long hinsi;
	unsigned long kind;
	unsigned long flags; /* FINDFLAG_* */
	tagKGRINF kugiri;
	tagCATGET cat;
	tagLISTTANGO *next;
};

/* The bits of the flags that tell of a word (FINDFLAG_*); the others are those of the search. */
#define LIST_FLAG_MASK 0xFFFF0000

CListTango::CListTango()
{
	key[0] = 0;
	first = 0;
}

CListTango::~CListTango()
{
	tagLISTTANGO *p;

	if (first) {
		for (p = first; p;) {
			tagLISTTANGO *next = p->next;

			if (p->cat.buf)
				delete p->cat.buf;
			delete p;
			p = next;
		}
		first = 0;
	}
}

int CListTango::Init()
{
	tagLISTTANGO *p;

	key[0] = 0;
	if (first) {
		for (p = first; p;) {
			tagLISTTANGO *next = p->next;

			if (p->cat.buf)
				delete p->cat.buf;
			delete p;
			p = next;
		}
		first = 0;
	}
	return 1;
}

void CListTango::SetKey(const unsigned char *yomi)
{
	dStrCopy(key, yomi);
}

/* The marks of the word are added to flags. */
int CListTango::GetAt(unsigned long n, tagTANGO *tango, tagKGRINF *kugiri, unsigned long &flags)
{
	tagLISTTANGO *p;
	unsigned long i;

	if (!first)
		return 0;
	p = first;
	for (i = 0; i < n; i++) {
		p = p->next;
		if (!p)
			return 0;
	}
	dStrCopy(tango->yomi, key);
	dWStrCopy(tango->hyoki, p->hyoki);
	tango->hinsi = p->hinsi;
	tango->kind = p->kind;
	flags |= p->flags & LIST_FLAG_MASK;
	if (kugiri && (flags & FINDFLAG_KUGIRI))
		dCopyMemory(kugiri, &p->kugiri, sizeof(tagKGRINF));
	return 1;
}

int CListTango::GetAt(unsigned long n, tagTANGO *tango, tagCATGET *info)
{
	tagLISTTANGO *p;
	unsigned long i;

	if (!first)
		return 0;
	p = first;
	for (i = 0; i < n; i++) {
		p = p->next;
		if (!p)
			return 0;
	}
	dStrCopy(tango->yomi, key);
	dWStrCopy(tango->hyoki, p->hyoki);
	tango->hinsi = p->hinsi;
	tango->kind = p->kind;
	if (info) {
		info->systemSize = p->cat.systemSize;
		info->userSize = p->cat.userSize;
		dCopyMemory(info->buf, p->cat.buf, info->systemSize + info->userSize);
	}
	return 1;
}

int CListTango::Add(const tagTANGO *tango, const tagKGRINF *kugiri, const tagCATGET *info, unsigned long flags,
    int setKind)
{
	tagLISTTANGO *prev = 0; /* unused, but part of the layout */
	tagLISTTANGO *p;
	tagLISTTANGO *last;

	if (IsExist(tango, kugiri, flags, setKind)) {
		return 1;
	} else {
		p = new tagLISTTANGO;
		if (!p) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		dWStrCopy(p->hyoki, tango->hyoki);
		p->hinsi = tango->hinsi;
		p->kind = tango->kind;
		p->flags = flags & LIST_FLAG_MASK;
		if (kugiri && (flags & FINDFLAG_KUGIRI))
			dCopyMemory(&p->kugiri, kugiri, sizeof(tagKGRINF));
		if (info) {
			if (!(p->cat.buf = new unsigned char[CAT_BUF_SIZE])) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
			p->cat.size = CAT_BUF_SIZE;
			p->cat.systemSize = info->systemSize;
			p->cat.userSize = info->userSize;
			dCopyMemory(p->cat.buf, info->buf, info->systemSize + info->userSize);
		} else {
			p->cat.buf = 0;
		}
		p->next = 0;
		if (first) {
			last = first;
			for (;;) {
				if (!last->next) {
					last->next = p;
					break;
				}
				last = last->next;
			}
		} else {
			first = p;
		}
	}
	return 1;
}

/* If the word is there it takes the marks of the new one too, and with setKind its kind. kugiri is not used. */
int CListTango::IsExist(const tagTANGO *tango, const tagKGRINF *kugiri, unsigned long flags, int setKind)
{
	tagLISTTANGO *p;

	for (p = first; p; p = p->next) {
		if (dWStrCompare(p->hyoki, tango->hyoki) == 0 && p->hinsi == tango->hinsi) {
			if (setKind && p->kind != tango->kind)
				p->kind = tango->kind;
			p->flags |= flags & (FINDFLAG_CMNT | FINDFLAG_KUGIRI);
			return 1;
		}
	}
	return 0;
}

/* Takes away the word with the written form and the part of speech of tango; returns 0 if it is not there. */
int CListTango::Delete(const tagTANGO *tango)
{
	tagLISTTANGO *p;
	tagLISTTANGO *prev;

	for (p = first, prev = 0; p;) {
		if (dWStrCompare(p->hyoki, tango->hyoki) == 0 && p->hinsi == tango->hinsi) {
			tagLISTTANGO *next = p->next;

			delete p; /* without cat.buf: the searches that need it take all the kinds and delete no word */
			if (prev)
				prev->next = next;
			else
				first = next;
			return 1;
		}
		prev = p;
		p = p->next;
	}
	return 0;
}

unsigned long CListTango::GetCount()
{
	unsigned long n = 0;
	tagLISTTANGO *p;

	for (p = first; p; n++)
		p = p->next;
	return n;
}
