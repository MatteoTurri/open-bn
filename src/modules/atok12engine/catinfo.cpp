/*
 * The words that go together with a word (kyoki): the lists of the user are searched, joined and changed as they are in
 * the dictionary. The utilities take one pair of words at a time; the lists of the older dictionaries are converted.
 */

#include "constatok.h"
#include "constdic.h"
#include "catinfo.h"
#include "tangoinfoedit.h"
#include "atokerror.h"
#include "gaktgt.h"
#include "memutil.h"
#include "tango.h"

/* The bytes of the parts of speech of a learnt word. */
#define CATHIN_MEISHI (HINANL_POS_MEISHI - HINSI_ANL_MASK)
#define CATHIN_FUKUSHI (HINANL_POS_FUKUSHI - HINSI_ANL_MASK)
#define CATHIN_DOSHI (HINANL_POS_DOSHI - HINSI_ANL_MASK)
/* The common nouns, also those that make a verb with "suru". */
#define MEISHI_FUTSU (HINANL_MEISHI | HINANL_MEISHI_SAHEN)

/* The size of a mask in the older dictionaries. */
#define OLD_MASK_SIZE 2

/* Adds the masks of what was just learnt to those of a word of the list. */
#define ADD_LEARN_MASK(mask, inf) \
	(mask)[0] |= (unsigned char)(((inf)->frontMask & 0xFF000000) >> 24); \
	(mask)[1] |= (unsigned char)(((inf)->frontMask & 0xFF0000) >> 16); \
	(mask)[2] |= (unsigned char)(((inf)->frontMask & 0xFF00) >> 8); \
	(mask)[3] |= (unsigned char)(((inf)->backMask & 0xFF000000) >> 24); \
	(mask)[4] |= (unsigned char)(((inf)->backMask & 0xFF0000) >> 16); \
	(mask)[5] |= (unsigned char)(((inf)->backMask & 0xFF00) >> 8)

CCatInfo::CCatInfo()
{
	userSize = 0;
	systemSize = 0;
	allocSize = 0;
	data = 0;
}

CCatInfo::~CCatInfo()
{
	if (data) {
		delete[] data;
	}
}

/* Empties it and makes room for size bytes; 0 frees the memory. */
int CCatInfo::Init(unsigned long size)
{
	userSize = 0;
	systemSize = 0;
	if (size == 0) {
		allocSize = 0;
		if (data) {
			delete[] data;
			data = 0;
		}
	} else if (allocSize < size) {
		if (data) {
			delete[] data;
		}
		if ((data = new unsigned char[size]) == 0) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		allocSize = size;
	}
	return 1;
}

int CCatInfo::Expand(unsigned long size)
{
	unsigned char *p;

	if (allocSize == 0) {
		if (!Init(size)) {
			return 0;
		}
	} else if (allocSize < size) {
		p = new unsigned char[size];
		if (p == 0) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		dCopyMemory(p, data, systemSize + userSize);
		allocSize = size;
		delete[] data;
		data = p;
	}
	return 1;
}

int CCatInfo::Copy(const CCatInfo &info, int withSystem)
{
	Init(0);
	systemSize = withSystem ? info.systemSize : 0;
	userSize = info.userSize;
	allocSize = systemSize + userSize;
	if (info.data) {
		if ((data = new unsigned char[allocSize]) == 0) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		if (withSystem) {
			dCopyMemory(data, info.data, allocSize);
		} else {
			dCopyMemory(data, info.data + info.systemSize, allocSize);
		}
	}
	return 1;
}

/* kind: the list to take, or both; 0 is both and the part of the system. */
int CCatInfo::SetInfo(const tagCATGET *info, unsigned long kind)
{
	Init(0);
	if (kind == (CAT_APPEND | CAT_LEARN)) {
		systemSize = 0;
		allocSize = userSize = info->userSize;
		if (allocSize) {
			if ((data = new unsigned char[allocSize]) == 0) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
			dCopyMemory(data, info->buf + info->systemSize, allocSize);
		}
	} else if (kind == CAT_APPEND || kind == CAT_LEARN) {
		unsigned long pos = 0;
		unsigned long size = 0;

		if (!GetAddCatPos(info, kind, size, pos)) {
			return 0;
		}
		if (size) {
			systemSize = 0;
			allocSize = userSize = size + 1;
			if (allocSize) { /* redundant as written */
				if ((data = new unsigned char[allocSize]) == 0) {
					error = ATOKERR_NO_MEMORY;
					return 0;
				}
				data[0] = kind;
				dCopyMemory(data + 1, info->buf + pos, allocSize - 1);
			}
		}
	} else if (kind == 0) {
		systemSize = info->systemSize;
		userSize = info->userSize;
		allocSize = systemSize + userSize;
		if (allocSize) {
			if ((data = new unsigned char[allocSize]) == 0) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
			dCopyMemory(data, info->buf, allocSize);
		}
	} else {
		error = 0;
		return 0;
	}
	return 1;
}

void CCatInfo::GetInfo(tagCATGET *info) const
{
	unsigned long size;

	info->systemSize = systemSize;
	info->userSize = userSize;
	size = systemSize + userSize;
	if (size) {
		if (size <= info->size) {
			dCopyMemory(info->buf, data, size);
		} else {
			dCopyMemory(info->buf, data, info->size);
		}
	}
}

/*
 * Reads the parts that kind (TANGO2_*) says; pos: how many bytes they take. A size of 0x80 or more takes two bytes: the
 * low 7 bits with TANGO_SIZE_LONG, then the others.
 */
int CCatInfo::SetData(const unsigned char *p, unsigned short &pos, unsigned char kind)
{
	unsigned short high;
	const unsigned char *user;
	unsigned short used;

	pos = 0;
	Init(0);
	if (kind & TANGO2_SYSTEM_KYOKI) {
		if (*(p + pos) & TANGO_SIZE_LONG) {
			high = *(p + pos + 1);
			systemSize = high * 0x80 + (*(p + pos) & 0x7F);
			pos += 2;
		} else {
			systemSize = *(p + pos++) & 0x7F;
		}
	}
	user = p + pos + systemSize;
	used = 0;
	if (kind & TANGO2_USER_KYOKI) {
		if (user[0] & TANGO_SIZE_LONG) {
			high = user[1];
			userSize = high * 0x80 + (user[0] & 0x7F);
			used = 2;
			user += used;
		} else {
			userSize = user[0] & 0x7F;
			used = 1;
			user++;
		}
	}
	allocSize = systemSize + userSize;
	if (allocSize) {
		if ((data = new unsigned char[allocSize]) == 0) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
	}
	if (systemSize) {
		dCopyMemory(data, p + pos, systemSize);
		pos += systemSize;
	}
	if (userSize) {
		dCopyMemory(data + systemSize, user, userSize);
		pos += used + userSize;
	}
	return 1;
}

unsigned char *CCatInfo::GetData(unsigned char *p, unsigned short &pos, unsigned char kind)
{
	pos = 0;
	if (kind & TANGO2_SYSTEM_KYOKI) {
		if (systemSize < TANGO_SIZE_LONG) {
			p[pos] = systemSize;
			pos++;
		} else {
			p[pos] = (systemSize & 0x7F) | TANGO_SIZE_LONG;
			pos++;
			p[pos] = systemSize / 0x80;
			pos++;
		}
		dCopyMemory(p + pos, data, systemSize);
		pos += systemSize;
	}
	if (kind & TANGO2_USER_KYOKI) {
		if (userSize < TANGO_SIZE_LONG) {
			p[pos] = userSize;
			pos++;
		} else {
			p[pos] = (userSize & 0x7F) | TANGO_SIZE_LONG;
			pos++;
			p[pos] = userSize / 0x80;
			pos++;
		}
		dCopyMemory(p + pos, data + systemSize, userSize);
		pos += userSize;
	}
	return p;
}

/* withSystem: the part of the system is taken from info, if it has one. */
int CCatInfo::Merge(const CCatInfo &info, unsigned long kind, int withSystem)
{
	tagCATGET get;
	unsigned char buf[CAT_BUF_SIZE];
	unsigned long size;

	get.buf = buf;
	get.size = CAT_BUF_SIZE;
	info.GetInfo(&get); /* NOTE: bug: what is over CAT_BUF_SIZE is cut, but the sizes count it */
	size = systemSize + userSize + info.systemSize + info.userSize;
	if (allocSize < size) {
		if (!Expand(CAT_MAX_SIZE)) {
			return 0;
		}
	}
	if (withSystem && info.systemSize) {
		if (systemSize) {
			dMoveMemory(data + info.systemSize, data + systemSize, userSize);
		} else {
			dMoveMemory(data + info.systemSize, data, userSize);
		}
		dCopyMemory(data, info.data, info.systemSize);
		systemSize = info.systemSize;
	}
	return Merge(&get, kind, 0);
}

/*
 * Adds the words of a list that are new. Returns 1 also if there are none, or no bytes for them, but 0 if they are too
 * many for one list.
 */
int CCatInfo::Merge(const tagCATGET *info, unsigned long kind, int copyMask)
{
	unsigned long size;
	unsigned long pos;
	unsigned long newSize;
	unsigned long newNum;
	unsigned long total;
	unsigned long infoSize;
	const unsigned char *infoData;
	unsigned long tblPos;

	if (info == 0 || info->userSize == 0) {
		return 1;
	}
	if (data == 0 || info->buf == 0) {
		error = 0;
		return 0;
	}
	size = pos = 0;
	GetAddCatPos(info, kind, size, pos);
	infoSize = info->userSize; /* redundant as written */
	infoData = info->buf + info->systemSize; /* redundant as written */
	total = systemSize + userSize;
	if (size == 0 || total + size >= CAT_MAX_SIZE - 4 || allocSize - 4 <= total + size) {
		return 1;
	}
	tblPos = 0;
	GetCatTblPos(kind, tblPos);
	if (userSize && (data[systemSize] & kind)) {
		newSize = newNum = 0;
		CheckCatDup(newSize, newNum, 0, tblPos + 1, &info->buf[pos + 1], data[tblPos], info->buf[pos], kind,
		    copyMask);
		/* All of them are new, or only some. */
		if (newNum == info->buf[pos]) {
			if (info->buf[pos] == 0) {
				error = 0;
				return 0;
			} else if (data[tblPos] + newNum >= CAT_NUM_MAX - 1) {
				error = 0;
				return 0;
			}
			size--; /* the byte of the number */
			if (tblPos + 1 < total) {
				dMoveMemory(&data[tblPos + size + 1], &data[tblPos + 1], total - tblPos - 1);
			}
			data[tblPos] = data[tblPos] + info->buf[pos];
			userSize += size;
			if (size) {
				dCopyMemory(&data[tblPos + 1], &info->buf[pos + 1], size);
			}
		} else if (newNum && newNum < info->buf[pos]) {
			if (info->buf[pos] == 0) { /* redundant as written */
				return 0;
			}
			if (data[tblPos] + newNum >= CAT_NUM_MAX - 1) {
				return 0;
			}
			if (tblPos + 1 < total) {
				dMoveMemory(&data[tblPos + newSize + 1], &data[tblPos + 1], total - tblPos - 1);
			}
			if (newSize) {
				CheckCatDup(newSize, newNum, &data[tblPos + 1], tblPos + newSize + 1,
				    &info->buf[pos + 1], data[tblPos], info->buf[pos], kind, copyMask);
				data[tblPos] = data[tblPos] + newNum;
				userSize += newSize;
			}
		}
	} else {
		/* There is no such list yet. */
		if (userSize == 0) {
			data[systemSize] = 0;
			userSize = 1;
		}
		if (tblPos < total) {
			dMoveMemory(&data[tblPos + size], &data[tblPos], total - tblPos);
		}
		dCopyMemory(&data[tblPos], &info->buf[pos], size);
		userSize += size;
		data[systemSize] = data[systemSize] | kind;
	}
	return 1;
}

/* Returns the size in the word, with the bytes that say those of the two parts. */
unsigned long CCatInfo::GetSize() const
{
	unsigned long size = 0;

	if (systemSize) {
		size += systemSize >= TANGO_SIZE_LONG ? systemSize + 2 : systemSize + 1;
	}
	if (userSize) {
		size += userSize >= TANGO_SIZE_LONG ? userSize + 2 : userSize + 1;
	}
	return size;
}

/*
 * The place in the buffer of the list of a kind, and its size, 0 if it is not there. Returns 0 if the lists go over the
 * end. There must be a user part: without it cur and lists have no value.
 */
int CCatInfo::GetAddCatPos(const tagCATGET *info, unsigned long kind, unsigned long &size, unsigned long &pos)
{
	unsigned long cur;
	unsigned long learnPos;
	unsigned long appendPos;
	unsigned long end;
	unsigned char lists;

	if (info->userSize) {
		cur = info->systemSize;
		lists = info->buf[cur++];
		appendPos = cur;
		if (lists & CAT_APPEND) {
			cur += GetCatSize(&info->buf[cur], CAT_APPEND);
		}
		if (kind == CAT_APPEND && (lists & CAT_APPEND)) {
			if (info->systemSize + info->userSize < cur || cur >= CAT_MAX_SIZE) {
				size = 0;
				return 0;
			} else {
				pos = appendPos;
				size = cur - appendPos;
				return 1;
			}
		}
		learnPos = cur;
		if (lists & CAT_LEARN) {
			cur += GetCatSize(&info->buf[cur], CAT_LEARN);
		}
		end = cur;
	}
	if (info->systemSize + info->userSize < cur || cur >= CAT_MAX_SIZE) {
		size = 0;
		return 0;
	}
	if (kind == CAT_APPEND && (lists & CAT_APPEND)) { /* redundant as written */
		pos = appendPos;
		size = learnPos - appendPos;
		return 1;
	} else if (kind == CAT_LEARN && (lists & CAT_LEARN)) {
		pos = learnPos;
		size = end - learnPos;
		return 1;
	}
	size = 0;
	return 1;
}

/* The place of the list of a kind, or where it has to go. Lists that go over the end are dropped, and it returns 0. */
int CCatInfo::GetCatTblPos(unsigned long kind, unsigned long &pos)
{
	unsigned long cur;
	unsigned long learnPos;
	unsigned long appendPos;
	unsigned char lists;

	if (userSize) {
		cur = systemSize;
		lists = data[cur++];
		appendPos = cur;
		if (lists & CAT_APPEND) {
			cur += GetCatSize(&data[cur], CAT_APPEND);
		}
		learnPos = cur;
		if (lists & CAT_LEARN) {
			cur += GetCatSize(&data[cur], CAT_LEARN);
		}
		if (systemSize + userSize < cur || cur >= CAT_MAX_SIZE) {
			userSize = 0;
			pos = systemSize + 1;
			return 0;
		}
		if (kind == CAT_LEARN) {
			pos = learnPos;
		} else if (kind == CAT_APPEND) {
			pos = appendPos;
		}
	} else {
		pos = systemSize + 1;
	}
	return 1;
}

/*
 * Counts, and copies to out if it is given, the words of add that are not among those at pos; size: their bytes.
 * copyMask: a word registered by the user that is there takes the masks of the new one.
 */
void CCatInfo::CheckCatDup(unsigned long &size, unsigned long &count, unsigned char *out, unsigned long pos,
    const unsigned char *add, unsigned long num, unsigned long addNum, unsigned long kind, int copyMask)
{
	unsigned char *list = &data[pos];
	const unsigned char *addYomi;
	const unsigned char *yomi;
	unsigned long addYomiLen;
	unsigned long yomiLen;
	const unsigned char *addHyoki;
	const unsigned char *hyoki;
	unsigned long addHyokiLen;
	unsigned long hyokiLen;
	const unsigned char *addHinsiAnl;
	const unsigned char *hinsiAnl;
	unsigned char addKeyHinsi;
	unsigned char keyHinsi;
	unsigned char addHinsi;
	unsigned char hinsi;
	const unsigned char *addMask;
	unsigned char *mask;
	unsigned long addCur;
	unsigned long cur;
	unsigned long start;
	unsigned long i;
	unsigned long j;

	size = count = 0;
	addCur = 0;
	for (i = 0; i < addNum; i++) {
		start = addCur;
		if (kind & CAT_APPEND) {
			addKeyHinsi = add[addCur++];
		} else if (kind & CAT_LEARN) {
			addCur++; /* CAT_LEARN_MARK */
		}
		addYomiLen = add[addCur++];
		addYomi = &add[addCur];
		addCur += addYomiLen;
		addHyokiLen = add[addCur++];
		addHyoki = &add[addCur];
		addCur += addHyokiLen;
		if (kind & CAT_APPEND) {
			addHinsi = add[addCur++];
		} else {
			addHinsiAnl = &add[addCur];
			addCur = addHinsiAnl[CATHIN_DOSHI] & HINANL_GODAN ? addCur + CAT_HINSI_LONG_SIZE
			                                                  : addCur + CAT_HINSI_SIZE;
		}
		addMask = &add[addCur];
		addCur += CAT_MASK_SIZE * 2;
		cur = 0;
		for (j = 0; j < num; j++) {
			if (kind & CAT_APPEND) {
				keyHinsi = list[cur++];
			} else if (kind & CAT_LEARN) {
				cur++;
			}
			yomiLen = list[cur++];
			yomi = &list[cur];
			cur += yomiLen;
			hyokiLen = list[cur++];
			hyoki = &list[cur];
			cur += hyokiLen;
			if (kind & CAT_APPEND) {
				hinsi = list[cur++];
			} else {
				hinsiAnl = &list[cur];
				cur = hinsiAnl[CATHIN_DOSHI] & HINANL_GODAN ? cur + CAT_HINSI_LONG_SIZE
				                                            : cur + CAT_HINSI_SIZE;
			}
			mask = &list[cur];
			cur += CAT_MASK_SIZE * 2;
			if (addYomiLen == yomiLen && addHyokiLen == hyokiLen
			    && dStrCompareN(addYomi, yomi, addYomiLen) == 0
			    && dWStrCompareN((const unsigned short *)addHyoki, (const unsigned short *)hyoki,
			           addHyokiLen / 2)
			        == 0) {
				if (kind & CAT_APPEND) {
					if (addKeyHinsi == keyHinsi && addHinsi == hinsi) {
						if (copyMask) {
							dCopyMemory(mask, addMask, CAT_MASK_SIZE * 2);
						}
						break;
					}
				} else {
					if (CompareCatHinsi(addHinsiAnl, hinsiAnl)) {
						break;
					}
				}
			}
		}
		if (j >= num) {
			count++;
			size += addCur - start;
			if (out) {
				dCopyMemory(out, &add[start], addCur - start);
				out += addCur - start;
			}
		}
	}
}

/* Returns the size of the list at p, with the byte of its number. */
unsigned long CCatInfo::GetCatSize(const unsigned char *p, unsigned long kind)
{
	const unsigned char *cur = p;
	const unsigned long num = *cur++;
	unsigned long i;

	for (i = 0; i < num; i++) {
		cur++;
		cur += *cur + 1;
		cur += *cur + 1;
		if (kind == CAT_APPEND) {
			cur += 1 + CAT_MASK_SIZE * 2;
		} else if (kind == CAT_LEARN) {
			if (cur[CATHIN_DOSHI] & HINANL_GODAN) {
				cur += CAT_HINSI_LONG_SIZE;
			} else {
				cur += CAT_HINSI_SIZE;
			}
			cur += CAT_MASK_SIZE * 2;
		}
	}
	return cur - p;
}

/* Whether the two sets have a part of speech in common. For godan verbs both must have them, and a row in common. */
int CCatInfo::CompareCatHinsi(const unsigned char *a, const unsigned char *b)
{
	if ((a[0] & b[0]) || (a[1] & b[1]) || (a[2] & b[2]) || (a[3] & b[3])) {
		if ((a[CATHIN_DOSHI] & HINANL_GODAN) && (b[CATHIN_DOSHI] & HINANL_GODAN)) {
			if ((a[4] & b[4]) || (a[5] & b[5])) {
				return 1;
			}
		} else if (!(a[CATHIN_DOSHI] & HINANL_GODAN) && !(b[CATHIN_DOSHI] & HINANL_GODAN)) {
			return 1;
		}
	}
	return 0;
}

/* Learns the words before and after a word. Returns 0 if neither was, or at once if one of them is not good. */
int CCatInfo::Merge(const tagGAKTGT *tgt, const tagGAKINF *inf)
{
	unsigned long pos = 0;
	const tagGAKTGT *word;
	const tagGAKINF *info;
	int merged;
	unsigned long cur;
	unsigned long i;
	unsigned long total;
	unsigned long yomiLen;
	unsigned long hyokiLen;
	unsigned long hinsiLen;
	unsigned long size;

	GetCatTblPos(CAT_LEARN, pos);
	merged = 0;
	for (i = 0; i < 2; i++) {
		word = &tgt[i * 2];
		info = &inf[i];
		cur = pos;
		if (info->learn) {
			total = systemSize + userSize;
			yomiLen = word->yomiLen - word->fuzoLen;
			hyokiLen = dWStrLength(word->hyoki) * 2;
			hinsiLen = word->hinsi[CATHIN_DOSHI] & HINANL_GODAN ? CAT_HINSI_LONG_SIZE : CAT_HINSI_SIZE;
			/* 3 is for CAT_LEARN_MARK and the two sizes. */
			size = yomiLen + hyokiLen + hinsiLen + 3 + CAT_MASK_SIZE * 2;
			if (yomiLen == 0 || yomiLen > DIC_YOMI_MAX || hyokiLen == 0 || hyokiLen > DIC_HYOKI_MAX * 2) {
				return 0;
			}
			if (allocSize < total) {
				return 0;
			}
			if (userSize && (data[systemSize] & CAT_LEARN)) {
				if (CheckCatLrnDup(pos, word, info)) {
					merged = 1;
					continue;
				}
				if (total + size >= allocSize) {
					continue;
				}
				if (data[pos] == 0) {
					return 0;
				} else if (data[pos] >= CAT_NUM_MAX) {
					return 0;
				} else if (data[pos] >= CAT_NUM_MAX - 1) {
					continue;
				}
				/* It becomes the first word of the list. */
				if (pos + 1 < total) {
					dMoveMemory(&data[pos + size + 1], &data[pos + 1], total - pos - 1);
				}
				data[cur++]++;
				userSize += size;
			} else {
				if (allocSize - CAT_HEADER_SIZE <= total + size) {
					continue;
				}
				if (userSize == 0) {
					cur = systemSize;
					userSize = size + CAT_HEADER_SIZE;
					data[cur++] = CAT_LEARN;
					data[cur++] = 1;
				} else if (userSize) { /* redundant as written */
					dMoveMemory(&data[pos + size + 1], &data[pos], total - pos);
					userSize += size + 1;
					data[cur++] = 1;
					data[systemSize] |= CAT_LEARN;
				}
			}
			data[cur++] = CAT_LEARN_MARK;
			data[cur++] = yomiLen;
			dCopyMemory(&data[cur], word->yomi, yomiLen);
			cur += yomiLen;
			data[cur++] = hyokiLen;
			dCopyWtoBMemory(&data[cur], word->hyoki, hyokiLen);
			cur += hyokiLen;
			dCopyMemory(&data[cur], word->hinsi, hinsiLen);
			cur += hinsiLen;
			data[cur] = (info->frontMask & 0xFF000000) >> 24;
			data[cur + 1] = (info->frontMask & 0xFF0000) >> 16;
			data[cur + 2] = (info->frontMask & 0xFF00) >> 8;
			data[cur + 3] = (info->backMask & 0xFF000000) >> 24;
			data[cur + 4] = (info->backMask & 0xFF0000) >> 16;
			data[cur + 5] = (info->backMask & 0xFF00) >> 8;
			cur += CAT_MASK_SIZE * 2;
			merged = 1;
		}
	}
	return merged;
}

/* Whether the word is in the learnt list already, with its masks brought up to date. */
int CCatInfo::CheckCatLrnDup(unsigned long pos, const tagGAKTGT *tgt, const tagGAKINF *inf)
{
	unsigned long cur;
	unsigned long i;
	unsigned long yomiLen;
	unsigned long hyokiLen;
	const unsigned char *yomi;
	const unsigned char *hyokiData;
	const unsigned char *hinsi;
	unsigned char *mask;
	unsigned long num;
	unsigned char *list;
	unsigned short hyoki[DIC_HYOKI_MAX];
	unsigned char keyHinsi;
	unsigned long tgtYomiLen;
	unsigned long tgtHyokiLen;

	num = data[pos];
	list = &data[pos];
	tgtYomiLen = tgt->yomiLen - tgt->fuzoLen;
	tgtHyokiLen = dWStrLength(tgt->hyoki) * 2;
	cur = 1;
	for (i = 0; i < num; i++) {
		keyHinsi = list[cur++]; /* redundant as written */
		yomiLen = list[cur++];
		yomi = &list[cur];
		cur += yomiLen;
		hyokiLen = list[cur++];
		hyokiData = &list[cur];
		cur += hyokiLen;
		if (yomiLen == 0 || yomiLen > DIC_YOMI_MAX || (hyokiLen & 1) || hyokiLen == 0
		    || hyokiLen > DIC_HYOKI_MAX * 2) {
			return 0;
		}
		hinsi = &list[cur];
		cur = hinsi[CATHIN_DOSHI] & HINANL_GODAN ? cur + CAT_HINSI_LONG_SIZE : cur + CAT_HINSI_SIZE;
		if (yomiLen != tgtYomiLen || hyokiLen != tgtHyokiLen || dStrCompareN(yomi, tgt->yomi, yomiLen) != 0) {
			cur += CAT_MASK_SIZE * 2;
			continue;
		} else {
			dCopyBtoWMemory(hyoki, hyokiData, hyokiLen);
			if (dWStrCompareN(hyoki, tgt->hyoki, hyokiLen / 2) != 0) {
				cur += CAT_MASK_SIZE * 2;
				continue;
			}
		}
		mask = &list[cur];
		cur += CAT_MASK_SIZE * 2;
		if (CompareCatHinsi(tgt->hinsi, hinsi)) {
			ADD_LEARN_MASK(mask, inf);
			return 1;
		} else {
			/* A noun is the same word as the verb with "suru" or the adjective with "na" made from it. */
			if (((tgt->hinsi[CATHIN_MEISHI] & MEISHI_FUTSU) && (hinsi[CATHIN_DOSHI] & HINANL_SAHEN))
			    || ((tgt->hinsi[CATHIN_DOSHI] & HINANL_SAHEN) && (hinsi[CATHIN_MEISHI] & MEISHI_FUTSU))) {
				ADD_LEARN_MASK(mask, inf);
				return 1;
			}
			if (((tgt->hinsi[CATHIN_MEISHI] & MEISHI_FUTSU) && (hinsi[CATHIN_FUKUSHI] & HINANL_KEIDO))
			    || ((tgt->hinsi[CATHIN_FUKUSHI] & HINANL_KEIDO) && (hinsi[CATHIN_MEISHI] & MEISHI_FUTSU))) {
				ADD_LEARN_MASK(mask, inf);
				return 1;
			}
		}
	}
	return 0;
}

void CCatInfo::DeleteSysKyoki()
{
	if (systemSize) {
		dCopyMemory(data, data + systemSize, userSize);
		systemSize = 0;
	}
}

/* Deletes a word registered by the user, whatever its masks are; 0 if it is not there. */
int CCatInfo::Delete(const tagTANGO *key, const tagTANGO *target, const unsigned char *frontMask,
    const unsigned char *backMask)
{
	unsigned long total;
	tagCATGET get;
	unsigned char buf[CAT_APPEND_MAX_SIZE];
	unsigned long pos;
	unsigned long cur;
	unsigned long start;
	unsigned short hyokiBuf[DIC_HYOKI_MAX + 1];

	if (data == 0) {
		return 0;
	}
	if (userSize == 0 || !(data[systemSize] & CAT_APPEND)) {
		return 0;
	}
	total = systemSize + userSize; /* redundant as written */
	get.buf = buf;
	get.size = CAT_APPEND_MAX_SIZE;
	if (!CnvUtCatToCatGet(&get, key, target, frontMask, backMask)) {
		return 0;
	}
	pos = 0;
	if (!GetCatTblPos(CAT_APPEND, pos)) {
		return 0;
	}
	if (pos == 0 || data[pos] == 0) {
		return 0;
	}
	total = systemSize + userSize;
	cur = CAT_HEADER_SIZE;

	const unsigned char delKeyHinsi = get.buf[cur++];
	const unsigned long delYomiLen = get.buf[cur++];
	const unsigned char *delYomi = target->yomi;
	cur += delYomiLen;
	const unsigned long delHyokiLen = get.buf[cur++];
	const unsigned short *delHyoki = target->hyoki;
	cur += delHyokiLen;
	const unsigned char delHinsi = get.buf[cur];
	unsigned char keyHinsi;
	unsigned char hinsi;
	unsigned long yomiLen;
	unsigned long hyokiLen;
	unsigned long i;
	const unsigned char *yomi;
	const unsigned short *hyoki;

	cur = pos + 1;
	for (i = 0; i < data[pos]; i++) {
		start = cur;
		keyHinsi = data[cur++];
		yomiLen = data[cur++];
		yomi = &data[cur];
		cur += yomiLen;
		hyokiLen = data[cur++];
		dCopyBtoWMemory(hyokiBuf, &data[cur], hyokiLen);
		hyokiBuf[hyokiLen / 2] = 0;
		hyoki = hyokiBuf;
		cur += hyokiLen;
		hinsi = data[cur++];
		cur += CAT_MASK_SIZE * 2;
		if (yomiLen == 0 || hyokiLen == 0 || yomiLen > DIC_YOMI_MAX || hyokiLen > DIC_HYOKI_MAX * 2
		    || (hyokiLen & 1)) {
			return 0;
		}
		if (delKeyHinsi == keyHinsi && delHinsi == hinsi && delYomiLen == yomiLen && delHyokiLen == hyokiLen
		    && dStrCompareN(delYomi, yomi, delYomiLen) == 0 && dWStrCompare(delHyoki, hyoki) == 0) {
			break;
		}
	}
	if (i >= data[pos]) {
		return 0;
	}
	if (total < cur || userSize < cur - start + CAT_HEADER_SIZE) {
		return 0;
	}
	if (--data[pos] == 0) {
		start--; /* the byte of the number goes too */
		data[systemSize] &= ~CAT_APPEND;
		if (data[systemSize] == 0) {
			userSize = 0;
			return 1;
		}
	}
	if (cur < total) {
		dMoveMemory(&data[start], &data[cur], total - cur);
	}
	userSize -= cur - start;
	return 1;
}

/* Makes a list of one word registered by the user. */
int CCatInfo::CnvUtCatToCatGet(tagCATGET *info, const tagTANGO *key, const tagTANGO *target,
    const unsigned char *frontMask, const unsigned char *backMask)
{
	unsigned long yomiLen;
	unsigned long hyokiLen;
	unsigned char *p = info->buf;

	yomiLen = dStrLength(target->yomi);
	hyokiLen = dWStrLength(target->hyoki) * 2;
	if (yomiLen == 0 || hyokiLen == 0 || yomiLen > DIC_YOMI_MAX || hyokiLen > DIC_HYOKI_MAX * 2) {
		return 0;
	}
	info->systemSize = 0;
	info->userSize = yomiLen + CAT_APPEND_SIZE + hyokiLen;
	*p++ = CAT_APPEND;
	*p++ = 1;
	*p++ = key->hinsi;
	*p++ = yomiLen;
	dCopyMemory(p, target->yomi, yomiLen);
	p += yomiLen;
	*p++ = hyokiLen;
	dCopyWtoBMemory(p, target->hyoki, hyokiLen);
	p += hyokiLen;
	*p++ = target->hinsi;
	*p++ = frontMask[0];
	*p++ = frontMask[1];
	*p++ = frontMask[2];
	*p++ = backMask[0];
	*p++ = backMask[1];
	*p++ = backMask[2];
	return 1;
}

/*
 * The next word registered by the user with the part of speech of the key; no is where to start and is advanced.
 * shortMask: the list is of an older dictionary, with masks of OLD_MASK_SIZE.
 */
int CCatInfo::CnvCatGetToUtCat(const tagCATGET *info, int &no, tagTANGO *key, tagTANGO *target,
    unsigned char *frontMask, unsigned char *backMask, int shortMask)
{
	unsigned long pos;
	const unsigned char *p;
	int i;

	if (info->userSize == 0 || !(info->buf[info->systemSize] & CAT_APPEND)) {
		return 0;
	}
	pos = info->systemSize + 1;
	if (info->buf[pos] == 0) {
		return 0;
	}
	if (info->buf[pos] <= no || (unsigned long)no > CAT_NUM_MAX) {
		return 0;
	}
	p = &info->buf[pos + 1];
	for (i = 0; i < no; i++) {
		p++;
		p += *p + 1;
		p += *p + 1;
		if (shortMask) {
			p += 1 + OLD_MASK_SIZE * 2;
		} else {
			p += 1 + CAT_MASK_SIZE * 2;
		}
	}
	while (1) {
		if (info->userSize <= p - &info->buf[pos]) {
			return 0;
		}
		if (info->buf[pos] <= no || (unsigned long)no > CAT_NUM_MAX) {
			return 0;
		}
		if (key->hinsi != *p++) {
			no++;
			p += *p + 1;
			p += *p + 1;
			if (shortMask) {
				p += 1 + OLD_MASK_SIZE * 2;
			} else {
				p += 1 + CAT_MASK_SIZE * 2;
			}
			continue;
		}
		if (*p == 0 || *p > DIC_YOMI_MAX) {
			return 0;
		}
		dCopyMemory(target->yomi, p + 1, *p);
		target->yomi[*p] = 0;
		p += *p + 1;
		if (*p == 0 || *p > DIC_HYOKI_MAX * 2 || (*p & 1)) {
			return 0;
		}
		dCopyBtoWMemory(target->hyoki, p + 1, *p);
		target->hyoki[*p / 2] = 0;
		p += *p + 1;
		target->hinsi = *p++;
		if (shortMask) {
			frontMask[0] = *p++;
			frontMask[1] = *p++;
			frontMask[2] = 0;
			backMask[0] = *p++;
			backMask[1] = *p++;
			backMask[2] = 0;
		} else {
			frontMask[0] = *p++;
			frontMask[1] = *p++;
			frontMask[2] = *p++;
			backMask[0] = *p++;
			backMask[1] = *p++;
			backMask[2] = *p++;
		}
		no++;
		return 1;
	}
}

/*
 * Puts first the word of the pair that has the list, the same one in whatever order they are given: at the first
 * difference in the reading, the written form or the part of speech, the lower one if it is even, else the higher one.
 */
void CCatInfo::GetKeyTango(tagTANGO **a, tagTANGO **b, unsigned char *aMask, unsigned char *bMask)
{
	unsigned short aCode;
	unsigned short bCode;
	const unsigned char *aYomi;
	const unsigned char *bYomi;
	const unsigned short *aHyoki;
	const unsigned short *bHyoki;
	tagTANGO *tango;
	unsigned char mask[CAT_MASK_SIZE];

	aYomi = (*a)->yomi;
	bYomi = (*b)->yomi;
	while (*aYomi && *aYomi == *bYomi) {
		aYomi++;
		bYomi++;
	}
	if ((aCode = *aYomi) == (bCode = *bYomi)) {
		aHyoki = (*a)->hyoki;
		bHyoki = (*b)->hyoki;
		while (*aHyoki && *aHyoki == *bHyoki) {
			aHyoki++;
			bHyoki++;
		}
		if ((aCode = *aHyoki) == (bCode = *bHyoki)) {
			aCode = (*a)->hinsi;
			bCode = (*b)->hinsi;
		}
	}
	if ((aCode > bCode && (aCode - bCode) % 2 == 0) || (aCode < bCode && (bCode - aCode) % 2 == 1)) {
		tango = *a;
		*a = *b;
		*b = tango;
		mask[0] = aMask[0];
		mask[1] = aMask[1];
		mask[2] = aMask[2];
		aMask[0] = bMask[0];
		aMask[1] = bMask[1];
		aMask[2] = bMask[2];
		bMask[0] = mask[0];
		bMask[1] = mask[1];
		bMask[2] = mask[2];
	}
}

/*
 * The lists of the older dictionaries have masks of OLD_MASK_SIZE and no CAT_LEARN_MARK. The conversion stops at the
 * first word that is not good.
 */
int CCatInfo::CnvOldCatToNewCat(unsigned char *out, unsigned long &pos, const unsigned char *in, unsigned long size)
{
	unsigned char lists = *in++;
	unsigned long i;
	unsigned long num;
	unsigned long len;
	unsigned long numPos;
	unsigned long start;

	if (size == 0 || !(lists & (CAT_APPEND | CAT_LEARN))) {
		return 0;
	}
	pos = 0;
	out[pos++] = lists;
	if (lists & CAT_APPEND) {
		num = *in++;
		numPos = pos;
		out[pos++] = num;
		for (i = 0; i < num; i++) {
			start = pos;
			out[pos++] = *in++;
			len = *in++;
			if (len == 0 || len > DIC_YOMI_MAX) {
				out[numPos] = i;
				pos = start;
				out[0] &= CAT_APPEND;
				return 1;
			}
			out[pos++] = len;
			dCopyMemory(&out[pos], in, len);
			pos += len;
			in += len;
			len = *in++;
			if (len == 0 || len > DIC_HYOKI_MAX) { /* NOTE: bug: len is in bytes, the limit in characters */
				out[numPos] = i;
				pos = start;
				out[0] &= CAT_APPEND;
				return 1;
			}
			out[pos++] = len;
			dCopyMemory(&out[pos], in, len);
			pos += len;
			in += len;
			out[pos++] = *in++;
			out[pos++] = *in++;
			out[pos++] = *in++;
			out[pos++] = 0;
			out[pos++] = *in++;
			out[pos++] = *in++;
			out[pos++] = 0;
			if (pos >= CAT_MAX_SIZE) {
				out[numPos] = i;
				pos = start;
				out[0] &= CAT_APPEND;
				return 1;
			}
		}
	}
	if (lists & CAT_LEARN) {
		num = *in++;
		numPos = pos;
		out[pos++] = num;
		for (i = 0; i < num; i++) {
			start = pos;
			out[pos++] = CAT_LEARN_MARK;
			len = *in++;
			if (len == 0 || len > DIC_YOMI_MAX) {
				out[numPos] = i;
				pos = start;
				out[0] &= CAT_APPEND; /* NOTE: bug: the learnt words before this one are dropped too */
				return 1;
			}
			out[pos++] = len;
			dCopyMemory(&out[pos], in, len);
			pos += len;
			in += len;
			len = *in++;
			if (len == 0 || len > DIC_HYOKI_MAX) { /* NOTE: bug: len is in bytes, the limit in characters */
				out[numPos] = i;
				pos = start;
				out[0] &= CAT_APPEND;
				return 1;
			}
			out[pos++] = len;
			dCopyMemory(&out[pos], in, len);
			pos += len;
			in += len;
			dCopyMemory(&out[pos], in, CAT_HINSI_SIZE);
			pos += CAT_HINSI_SIZE;
			in += CAT_HINSI_SIZE;
			if (*(out + pos - 1) & HINANL_GODAN) {
				out[pos++] = *in++;
				out[pos++] = *in++;
			}
			out[pos++] = *in++;
			out[pos++] = *in++;
			out[pos++] = 0;
			out[pos++] = *in++;
			out[pos++] = *in++;
			out[pos++] = 0;
			if (pos >= CAT_MAX_SIZE) {
				out[numPos] = i;
				pos = start;
				if (i == 0) {
					out[0] &= ~CAT_LEARN;
					pos--;
				}
				return 1;
			}
		}
	}
	return 1;
}
