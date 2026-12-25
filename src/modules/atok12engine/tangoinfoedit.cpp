/*
 * One word of a dictionary: how it is read from its record and written back, compared with others, and changed by the
 * utilities and by what the engine learns. Its written form is made here too, with the okurigana and the width of the
 * characters that the user wants.
 */

#include "constatok.h"
#include "constdic.h"
#include "tangoinfoedit.h"
#include "convertasciistrtoucs2zen.h"
#include "atokerror.h"
#include "dicget.h"
#include "hyokimode.h"
#include "issonant.h"
#include "bunconv.h"
#include "memutil.h"

/* The size of a part of the word with its own size before it. */
#define PART_SIZE(n) ((n) >= TANGO_SIZE_LONG ? (n) + 2 : (n) + 1)

/* GetUCSStringAttrForRegister(): the KIND_* of the characters that have two widths, and the others to note. */
#define CHAR_ATTR_HNZN (KIND_KATAKANA | KIND_ALPHA | KIND_DIGIT | KIND_SYMBOL)
#define CHAR_ATTR_NOT_JIS (KIND_NOT_JIS | KIND_NOT_SJIS)
#define CHAR_ATTR_ALL (CHAR_ATTR_NOT_JIS | CHAR_ATTR_HNZN)

/*
 * okuri[TANGO_OKURI_PLACE]: which kana the forms leave out, and their places in the written form. Form 2 has them all.
 */
#define OKURI_FORM0_FIRST 0x80
#define OKURI_FORM1_SECOND 0x40
#define OKURI_FORM1_FIRST 0x20
#define OKURI_SECOND_MASK 0x18
#define OKURI_SECOND_SHIFT 3
#define OKURI_FIRST_MASK 0x07

CTangoInfoEdit::CTangoInfoEdit()
{
	unsigned long i;

	hyokiSize = 0;
	size = 0;
	hyoki = 0;
	infoTbl2 = 0;
	infoTbl = 0;
	bunya = 0;
	imi = 0;
	kugiriInfo = 0;
	userCmnt = 0;
	systemCmnt = 0;
	error = 0;
	okuriIndex = 0;
	for (i = 0; i < TANGO_EXT_KOSU; i++)
		ext[i].data = 0;
}

CTangoInfoEdit::~CTangoInfoEdit()
{
	unsigned long i;

	if (hyoki)
		delete[] hyoki;
	if (imi)
		delete[] imi;
	if (bunya)
		delete[] bunya;
	if (kugiriInfo)
		delete kugiriInfo;
	for (i = 0; i < TANGO_EXT_KOSU; i++) {
		if (ext[i].data)
			delete[] ext[i].data;
	}
	if (systemCmnt)
		delete systemCmnt;
	if (userCmnt)
		delete userCmnt;
}

int CTangoInfoEdit::Init()
{
	unsigned long i;

	hyokiSize = 0;
	size = 0;
	charInfo = 0;
	infoTbl2 = 0;
	infoTbl = 0;
	timeInfo = 0;
	okuriIndex = 0;
	hinsi.Init();
	if (hyoki) {
		delete[] hyoki;
		hyoki = 0;
	}
	if (imi) {
		delete[] imi;
		imi = 0;
	}
	if (bunya) {
		delete[] bunya;
		bunya = 0;
	}
	if (kugiriInfo) {
		delete kugiriInfo;
		kugiriInfo = 0;
	}
	catInfo.Init(0);
	for (i = 0; i < TANGO_EXT_KOSU; i++) {
		if (ext[i].data) {
			delete[] ext[i].data;
			ext[i].data = 0;
		}
	}
	if (systemCmnt) {
		delete systemCmnt;
		systemCmnt = 0;
	}
	if (userCmnt) {
		delete userCmnt;
		userCmnt = 0;
	}
	return 1;
}

/* Returns 0 if there is no memory; the word is not complete then. */
int CTangoInfoEdit::Copy(const CTangoInfoEdit &src)
{
	unsigned char mask;
	unsigned long i;

	Init();
	size = src.size;
	hyokiSize = src.hyokiSize;
	if (hyokiSize > 1) {
		hyoki = new unsigned short[hyokiSize + 1];
		if (!hyoki) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		dWStrCopy(hyoki, src.hyoki);
	}
	hinsi = src.hinsi;
	infoTbl = src.infoTbl;
	infoTbl2 = src.infoTbl2;
	if (infoTbl & TANGO_CHAR)
		charInfo = src.charInfo;
	if (infoTbl & TANGO_OKURI) {
		dCopyMemory(okuri, src.okuri, TANGO_OKURI_SIZE);
		okuriIndex = src.okuriIndex;
	}
	if (infoTbl & TANGO_TIME)
		timeInfo = src.timeInfo;
	if (infoTbl & TANGO_BUNYA) {
		bunyaSize = src.bunyaSize;
		bunya = new unsigned char[bunyaSize];
		if (!bunya) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		dCopyMemory(bunya, src.bunya, bunyaSize);
	}
	if (infoTbl & TANGO_IMI) {
		imiSize = src.imiSize;
		imi = new unsigned char[imiSize];
		if (!imi) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		dCopyMemory(imi, src.imi, imiSize);
	}
	if (infoTbl2 & (TANGO2_SYSTEM_KYOKI | TANGO2_USER_KYOKI)) {
		if (!catInfo.Copy(src.catInfo, 1)) {
			error = catInfo.GetLastError();
			return 0;
		}
	}
	if (infoTbl2 & TANGO2_SYSTEM_CMNT) {
		systemCmnt = new CCmntInfo;
		if (!systemCmnt) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		if (!systemCmnt->Copy(*src.systemCmnt)) {
			error = systemCmnt->GetLastError();
			return 0;
		}
	}
	if (infoTbl2 & TANGO2_USER_CMNT) {
		userCmnt = new CCmntInfo;
		if (!userCmnt) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		if (!userCmnt->Copy(*src.userCmnt)) {
			error = userCmnt->GetLastError();
			return 0;
		}
	}
	if (infoTbl2 & TANGO2_KUGIRI) {
		kugiriInfo = new CKugiriInfo;
		if (!kugiriInfo) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		if (!kugiriInfo->Copy(*src.kugiriInfo)) {
			error = kugiriInfo->GetLastError();
			return 0;
		}
	}
	for (mask = TANGO2_EXT1, i = 0; i < TANGO_EXT_KOSU; i++, mask >>= 1) {
		if (infoTbl2 & mask) {
			ext[i].size = src.ext[i].size;
			ext[i].data = new unsigned char[ext[i].size];
			if (!ext[i].data) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
			dCopyMemory(ext[i].data, src.ext[i].data, ext[i].size);
		}
	}
	return 1;
}

int CTangoInfoEdit::Compare(const unsigned char *yomi, const CTangoInfoEdit &other, tagHYOKIMODE &mode, int single)
{
	unsigned short thisSize;
	unsigned short otherSize;
	unsigned short thisHyoki[DIC_HYOKI_SIZE];
	unsigned short otherHyoki[DIC_HYOKI_SIZE];
	unsigned long okuri;
	CTangoInfoEdit *tango;

	thisSize = hyokiSize;
	otherSize = other.GetHyokiSize();
	if (single && (infoTbl & TANGO_OKURI)) {
		okuri = 0;
		tango = (CTangoInfoEdit *)&other;
		GetHyoki(yomi, thisHyoki, mode, okuri);
		tango->GetHyoki(yomi, otherHyoki, mode, okuri);
		if (dWStrCompare(thisHyoki, otherHyoki) != 0)
			return -1;
	} else if (!single && (infoTbl & TANGO_OKURI) != (other.infoTbl & TANGO_OKURI)) {
		return -1;
	} else if (mode.hnZn
	    && (((infoTbl & TANGO_CHAR) && (charInfo & TANGO_CHAR_HNZN))
	        || ((other.infoTbl & TANGO_CHAR) && (other.charInfo & TANGO_CHAR_HNZN)))) {
		if (!CompareHyoki(yomi, other, mode))
			return -1;
	} else {
		if (thisSize != otherSize)
			return -1;
		if (thisSize != 0 && thisSize != 1 && dWStrCompare(hyoki, other.hyoki) != 0)
			return -1;
	}
	if (other.hinsi.Compare(hinsi, single)) {
		return 0;
	} else if (single) {
		tango = (CTangoInfoEdit *)&other;
		if (tango->hinsi.GetHinsiCtr(single) > 1 && tango->hinsi.IsIncluded(hinsi, single))
			return 1;
		else if (hinsi.GetHinsiCtr(single) > 1 && hinsi.IsIncluded(tango->hinsi, single))
			return 1;
		else
			return -1;
	} else {
		return -1;
	}
}

int CTangoInfoEdit::Merge(const CTangoInfoEdit &src, int withSystem, int userOnly)
{
	if (!hinsi.len) {
		if (!Copy(src))
			return 0;
	} else {
		if ((hinsi.info & HININFO_ATTR3) && (hinsi.attr3[1] & HINSI_INVISIBLE)
		    && !((src.hinsi.info & HININFO_ATTR3) && (src.hinsi.attr3[1] & HINSI_INVISIBLE)))
			SetVisible();
		if (!userOnly && (infoTbl & TANGO_LEARNT) && !(src.infoTbl & TANGO_LEARNT))
			infoTbl &= ~TANGO_LEARNT;
		if (!(infoTbl & TANGO_OKURI) && (src.infoTbl & TANGO_OKURI)) {
			okuri[TANGO_OKURI_PLACE] = src.okuri[TANGO_OKURI_PLACE];
			okuri[TANGO_OKURI_NARABI] = src.okuri[TANGO_OKURI_NARABI];
			infoTbl |= TANGO_OKURI;
		}
		if (!userOnly && !(infoTbl & TANGO_BUNYA) && (src.infoTbl & TANGO_BUNYA)
		    && (bunyaSize = src.GetBunyaSize())) {
			if (!(bunya = new unsigned char[bunyaSize])) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
			dCopyMemory(bunya, src.bunya, bunyaSize);
			infoTbl |= TANGO_BUNYA;
		}
		if (!userOnly && !(infoTbl & TANGO_IMI) && (src.infoTbl & TANGO_IMI) && (imiSize = src.imiSize)) {
			if (!(imi = new unsigned char[imiSize])) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
			dCopyMemory(imi, src.imi, imiSize);
			infoTbl |= TANGO_IMI;
		}
		if (src.infoTbl2 & (TANGO2_SYSTEM_KYOKI | TANGO2_USER_KYOKI)) {
			if (infoTbl2 & (TANGO2_SYSTEM_KYOKI | TANGO2_USER_KYOKI)) {
				if (!catInfo.Merge(src.catInfo, CAT_APPEND, withSystem)) {
					error = catInfo.GetLastError();
					return 0;
				}
				if (!catInfo.Merge(src.catInfo, CAT_LEARN, 0)) {
					error = catInfo.GetLastError();
					return 0;
				}
			} else {
				if (!catInfo.Copy(src.catInfo, withSystem)) {
					error = catInfo.GetLastError();
					return 0;
				}
			}
			if (catInfo.systemSize)
				infoTbl2 |= TANGO2_SYSTEM_KYOKI;
			if (catInfo.userSize)
				infoTbl2 |= TANGO2_USER_KYOKI;
		}
		if (!userOnly && (src.infoTbl2 & TANGO2_SYSTEM_CMNT)) {
			if (infoTbl2 & TANGO2_SYSTEM_CMNT) {
				if (!systemCmnt->MergeCmnt(*src.systemCmnt, 0)) {
					error = systemCmnt->GetLastError();
					return 0;
				}
			} else {
				if (!(systemCmnt = new CCmntInfo)) {
					error = ATOKERR_NO_MEMORY;
					return 0;
				}
				if (!systemCmnt->Copy(*src.systemCmnt)) {
					error = systemCmnt->GetLastError();
					return 0;
				}
				infoTbl2 |= TANGO2_SYSTEM_CMNT;
			}
		}
		if (src.infoTbl2 & TANGO2_USER_CMNT) {
			if (infoTbl2 & TANGO2_USER_CMNT) {
				/* The comments of a word with one part of speech stay with that one; 0: as they are. */
				unsigned long hinsiNo = hinsi.GetHinsiCtr(0) > 1 && src.hinsi.GetHinsiCtr(0) == 1
				    ? src.hinsi.GetHinsiNo(0, 0)
				    : 0;

				if (!userCmnt->MergeCmnt(*src.userCmnt, hinsiNo)) {
					error = userCmnt->GetLastError();
					return 0;
				}
			} else {
				if (!(userCmnt = new CCmntInfo)) {
					error = ATOKERR_NO_MEMORY;
					return 0;
				}
				if (!userCmnt->Copy(*src.userCmnt)) {
					error = userCmnt->GetLastError();
					return 0;
				}
				infoTbl2 |= TANGO2_USER_CMNT;
			}
		}
		if (!userOnly && !(infoTbl2 & TANGO2_KUGIRI) && (src.infoTbl2 & TANGO2_KUGIRI)) {
			if (!(kugiriInfo = new CKugiriInfo)) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
			if (!kugiriInfo->Copy(*src.GetKugiriInfo())) {
				error = kugiriInfo->GetLastError();
				return 0;
			}
			infoTbl2 |= TANGO2_KUGIRI;
		}
		/* Otherwise size does not count what was added. */
		if (userOnly)
			size = GetDataSize();
	}
	return 1;
}

/* `len`: in bytes, or 0 and 1 for a form that is the reading. */
int CTangoInfoEdit::SetHyoki(const unsigned short *src, unsigned short len)
{
	if (hyoki)
		delete[] hyoki;
	if (len == 0 || len == 1) {
		hyoki = 0;
	} else {
		if (!(hyoki = new unsigned short[len / 2 + 1])) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		dWStrCopy(hyoki, src);
	}
	hyokiSize = len;
	return 1;
}

/* Reads the size and the written form; pos: how many bytes they take. */
int CTangoInfoEdit::SetHyokiData(const unsigned char *src, unsigned short &pos)
{
	const unsigned char *p;

	hyokiSize = *src;
	if (hyokiSize == 0 || hyokiSize == 1) {
		if (hyoki) {
			delete[] hyoki;
			hyoki = 0;
		}
		size = pos = hyokiSize + 1;
		return 1;
	}
	if (hyoki)
		delete[] hyoki;
	if (!(hyoki = new unsigned short[hyokiSize / 2 + 1])) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	p = src + 1;
	dCopyBtoWMemory(hyoki, p, hyokiSize);
	hyoki[hyokiSize / 2] = 0;
	size = pos = hyokiSize + 1;
	return 1;
}

/* Reads the parts after the written form; nothing calls it. */
int CTangoInfoEdit::SetHinsiData(const unsigned char *src, unsigned short contSize, unsigned short &pos)
{
	unsigned short high;
	unsigned short len;
	unsigned char mask;
	unsigned long i;

	hinsi.Init();
	if (!hinsi.SetHinsiDic(src, TANGO_HINSI_SIZE)) {
		error = hinsi.GetLastError();
		return 0;
	}
	pos = hinsi.GetLen();
	infoTbl = src[pos++];
	infoTbl2 = src[pos++];
	if (infoTbl & TANGO_CHAR)
		charInfo = src[pos++];
	if (infoTbl & TANGO_OKURI) {
		okuri[TANGO_OKURI_PLACE] = src[pos++];
		okuri[TANGO_OKURI_NARABI] = src[pos++];
	}
	if (infoTbl & TANGO_TIME) {
		timeInfo = src[pos++];
		timeInfo = timeInfo * 0x100 + src[pos++];
		timeInfo = timeInfo * 0x100 + src[pos++];
		timeInfo = timeInfo * 0x100 + src[pos++];
	}
	if (infoTbl & TANGO_BUNYA) {
		if (src[pos] & TANGO_SIZE_LONG) {
			high = src[pos + 1];
			bunyaSize = high * 0x80 + (src[pos] & 0x7F);
			pos += 2;
		} else {
			bunyaSize = src[pos++] & 0x7F;
		}
		bunya = new unsigned char[bunyaSize];
		if (!bunya) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		dCopyMemory(bunya, &src[pos], bunyaSize);
		pos += bunyaSize;
	}
	if (infoTbl & TANGO_IMI) {
		if (src[pos] & TANGO_SIZE_LONG) {
			high = src[pos + 1];
			imiSize = high * 0x80 + (src[pos] & 0x7F);
			pos += 2;
		} else {
			imiSize = src[pos++] & 0x7F;
		}
		imi = new unsigned char[imiSize];
		if (!imi) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		dCopyMemory(imi, &src[pos], imiSize);
		pos += imiSize;
	}
	if (infoTbl2 & (TANGO2_SYSTEM_KYOKI | TANGO2_USER_KYOKI)) {
		len = 0;
		catInfo.Init(0);
		if (!catInfo.SetData(&src[pos], len, infoTbl2)) {
			error = catInfo.GetLastError();
			return 0;
		}
		pos += len;
	}
	if (infoTbl2 & TANGO2_SYSTEM_CMNT) {
		systemCmnt = new CCmntInfo;
		if (!systemCmnt) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		len = 0;
		if (!systemCmnt->SetCmntData(&src[pos], len)) {
			error = systemCmnt->GetLastError();
			return 0;
		}
		pos += len;
	}
	if (infoTbl2 & TANGO2_USER_CMNT) {
		userCmnt = new CCmntInfo;
		if (!userCmnt) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		len = 0;
		if (!userCmnt->SetCmntData(&src[pos], len)) {
			/* The error is in userCmnt, and there may be no systemCmnt. */
			error = systemCmnt->GetLastError();
			return 0;
		}
		pos += len;
	}
	if (infoTbl2 & TANGO2_KUGIRI) {
		kugiriInfo = new CKugiriInfo;
		if (!kugiriInfo) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		len = 0;
		if (!kugiriInfo->SetKugiriData(&src[pos], len)) {
			error = kugiriInfo->GetLastError();
			return 0;
		}
		pos += len;
	}
	for (mask = TANGO2_EXT1, i = 0; i < TANGO_EXT_KOSU; i++, mask >>= 1) {
		if (infoTbl2 & mask) {
			if (src[pos] & TANGO_SIZE_LONG) {
				len = src[pos + 1];
				ext[i].size = len * 0x80 + (src[pos] & 0x7F);
				pos += 2;
			} else {
				ext[i].size = src[pos++];
			}
			ext[i].data = new unsigned char[ext[i].size];
			if (!ext[i].data) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
			dCopyMemory(ext[i].data, &src[pos], ext[i].size);
			pos += ext[i].size;
		}
	}
	size += pos;
	return 1;
}

int CTangoInfoEdit::SetTangoData(const unsigned char *src, unsigned short contSize, unsigned short &pos)
{
	unsigned short high;
	unsigned short len;
	unsigned char mask;
	unsigned long i;

	if (!SetHyokiData(src, pos))
		return 0;
	hinsi.Init();
	if (!hinsi.SetHinsiDic(&src[pos], contSize))
		return 0;
	pos += hinsi.GetLen();
	infoTbl = src[pos++];
	infoTbl2 = src[pos++];
	if (infoTbl & TANGO_CHAR)
		charInfo = src[pos++];
	if (infoTbl & TANGO_OKURI) {
		okuri[TANGO_OKURI_PLACE] = src[pos++];
		okuri[TANGO_OKURI_NARABI] = src[pos++];
	}
	if (infoTbl & TANGO_TIME) {
		timeInfo = src[pos++];
		timeInfo = timeInfo * 0x100 + src[pos++];
		timeInfo = timeInfo * 0x100 + src[pos++];
		timeInfo = timeInfo * 0x100 + src[pos++];
	}
	if (infoTbl & TANGO_BUNYA) {
		if (src[pos] & TANGO_SIZE_LONG) {
			high = src[pos + 1];
			bunyaSize = high * 0x80 + (src[pos] & 0x7F);
			pos += 2;
		} else {
			bunyaSize = src[pos++] & 0x7F;
		}
		bunya = new unsigned char[bunyaSize];
		if (!bunya) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		dCopyMemory(bunya, &src[pos], bunyaSize);
		pos += bunyaSize;
	}
	if (infoTbl & TANGO_IMI) {
		if (src[pos] & TANGO_SIZE_LONG) {
			high = src[pos + 1];
			imiSize = high * 0x80 + (src[pos] & 0x7F);
			pos += 2;
		} else {
			imiSize = src[pos++] & 0x7F;
		}
		imi = new unsigned char[imiSize];
		if (!imi) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		dCopyMemory(imi, &src[pos], imiSize);
		pos += imiSize;
	}
	if (infoTbl2 & (TANGO2_SYSTEM_KYOKI | TANGO2_USER_KYOKI)) {
		len = 0;
		catInfo.Init(0);
		if (!catInfo.SetData(&src[pos], len, infoTbl2)) {
			error = catInfo.GetLastError();
			return 0;
		}
		pos += len;
	}
	if (infoTbl2 & TANGO2_SYSTEM_CMNT) {
		systemCmnt = new CCmntInfo;
		if (!systemCmnt) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		len = 0;
		if (!systemCmnt->SetCmntData(&src[pos], len)) {
			error = systemCmnt->GetLastError();
			return 0;
		}
		pos += len;
	}
	if (infoTbl2 & TANGO2_USER_CMNT) {
		userCmnt = new CCmntInfo;
		if (!userCmnt) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		len = 0;
		if (!userCmnt->SetCmntData(&src[pos], len)) {
			error = userCmnt->GetLastError();
			return 0;
		}
		pos += len;
	}
	if (infoTbl2 & TANGO2_KUGIRI) {
		kugiriInfo = new CKugiriInfo;
		if (!kugiriInfo) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		len = 0;
		if (!kugiriInfo->SetKugiriData(&src[pos], len)) {
			error = kugiriInfo->GetLastError();
			return 0;
		}
		pos += len;
	}
	for (mask = TANGO2_EXT1, i = 0; i < TANGO_EXT_KOSU; i++, mask >>= 1) {
		if (infoTbl2 & mask) {
			if (src[pos] & TANGO_SIZE_LONG) {
				len = src[pos + 1];
				ext[i].size = len * 0x80 + (src[pos] & 0x7F);
				pos += 2;
			} else {
				ext[i].size = src[pos++];
			}
			ext[i].data = new unsigned char[ext[i].size];
			if (!ext[i].data) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
			dCopyMemory(ext[i].data, &src[pos], ext[i].size);
			pos += ext[i].size;
		}
	}
	size = pos;
	return 1;
}

int CTangoInfoEdit::GetTangoData(unsigned char *dst, unsigned short &pos)
{
	unsigned long hinsiLen;
	unsigned short len;
	unsigned char mask;
	unsigned long i;

	*dst = hyokiSize;
	pos = 1;
	if (hyokiSize > 1)
		dCopyWtoBMemory(&dst[pos], hyoki, hyokiSize);
	else if (hyokiSize == 1)
		dst[pos] = 0;
	pos += hyokiSize;
	hinsiLen = (unsigned short)hinsi.GetLen();
	if (!hinsi.GetHinsiDic(&dst[pos], hinsiLen))
		return 0;
	pos += hinsiLen;
	dst[pos] = infoTbl;
	pos++;
	dst[pos] = infoTbl2;
	pos++;
	if (infoTbl & TANGO_CHAR) {
		dst[pos] = charInfo;
		pos++;
	}
	if (infoTbl & TANGO_OKURI) {
		dst[pos] = okuri[TANGO_OKURI_PLACE];
		pos++;
		dst[pos] = okuri[TANGO_OKURI_NARABI];
		pos++;
	}
	if (infoTbl & TANGO_TIME) {
		dst[pos] = timeInfo >> 24;
		pos++;
		dst[pos] = timeInfo >> 16;
		pos++;
		dst[pos] = timeInfo >> 8;
		pos++;
		dst[pos] = timeInfo;
		pos++;
	}
	if (infoTbl & TANGO_BUNYA) {
		if (bunyaSize < TANGO_SIZE_LONG) {
			dst[pos] = bunyaSize;
			pos++;
		} else {
			dst[pos] = (bunyaSize & 0x7F) | TANGO_SIZE_LONG;
			pos++;
			dst[pos] = bunyaSize >> 7;
			pos++;
		}
		dCopyMemory(&dst[pos], bunya, bunyaSize);
		pos += bunyaSize;
	}
	if (infoTbl & TANGO_IMI) {
		if (imiSize < TANGO_SIZE_LONG) {
			dst[pos] = imiSize;
			pos++;
		} else {
			dst[pos] = (imiSize & 0x7F) | TANGO_SIZE_LONG;
			pos++;
			dst[pos] = imiSize >> 7;
			pos++;
		}
		dCopyMemory(&dst[pos], imi, imiSize);
		pos += imiSize;
	}
	if (infoTbl2 & (TANGO2_SYSTEM_KYOKI | TANGO2_USER_KYOKI)) {
		len = 0;
		catInfo.GetData(&dst[pos], len, infoTbl2);
		pos += len;
	}
	if ((infoTbl2 & TANGO2_SYSTEM_CMNT) && systemCmnt) {
		len = 0;
		if (!systemCmnt->GetCmntData(&dst[pos], len))
			return 0;
		pos += len;
	}
	if ((infoTbl2 & TANGO2_USER_CMNT) && userCmnt) {
		len = 0;
		if (!userCmnt->GetCmntData(&dst[pos], len))
			return 0;
		pos += len;
	}
	if ((infoTbl2 & TANGO2_KUGIRI) && kugiriInfo) {
		len = 0;
		if (!kugiriInfo->GetKugiriData(&dst[pos], len))
			return 0;
		pos += len;
	}
	for (mask = TANGO2_EXT1, i = 0; i < TANGO_EXT_KOSU; i++, mask >>= 1) {
		if (infoTbl2 & mask) {
			if (ext[i].size < TANGO_SIZE_LONG) {
				dst[pos] = ext[i].size;
				pos++;
			} else {
				dst[pos] = (ext[i].size & 0x7F) | TANGO_SIZE_LONG;
				pos++;
				dst[pos] = ext[i].size >> 7;
				pos++;
			}
			dCopyMemory(&dst[pos], ext[i].data, ext[i].size);
			pos += ext[i].size;
		}
	}
	return 1;
}

/* Returns the size of the data that GetTangoData() writes, from the parts that there are. */
unsigned short CTangoInfoEdit::GetDataSize()
{
	unsigned short len;
	unsigned char mask;
	unsigned long i;

	len = hyokiSize + 1;
	len += hinsi.GetLen();
	len += 2;
	if (infoTbl & TANGO_CHAR)
		len++;
	if (infoTbl & TANGO_OKURI)
		len += TANGO_OKURI_SIZE;
	if (infoTbl & TANGO_TIME)
		len += 4;
	if (infoTbl & TANGO_BUNYA) {
		if (bunyaSize < TANGO_SIZE_LONG)
			len++;
		else
			len += 2;
		len += bunyaSize;
	}
	if (infoTbl & TANGO_IMI) {
		if (imiSize < TANGO_SIZE_LONG)
			len++;
		else
			len += 2;
		len += imiSize;
	}
	if (infoTbl2 & (TANGO2_SYSTEM_KYOKI | TANGO2_USER_KYOKI))
		len += catInfo.GetSize();
	if ((infoTbl2 & TANGO2_SYSTEM_CMNT) && systemCmnt)
		len += systemCmnt->GetSize();
	if ((infoTbl2 & TANGO2_USER_CMNT) && userCmnt)
		len += userCmnt->GetSize();
	if ((infoTbl2 & TANGO2_KUGIRI) && kugiriInfo)
		len += kugiriInfo->GetSize();
	for (mask = TANGO2_EXT1, i = 0; i < TANGO_EXT_KOSU; i++, mask >>= 1) {
		if (infoTbl2 & mask) {
			if (ext[i].size < TANGO_SIZE_LONG)
				len++;
			else
				len += 2;
			len += ext[i].size;
		}
	}
	return len;
}

/* Nothing calls it: in a word without fields bunyaSize has no value. */
unsigned long CTangoInfoEdit::GetBunyaKind() const
{
	unsigned char kind = 0;
	unsigned long kosu;
	const unsigned char *p;
	unsigned long i;

	if (bunyaSize) {
		/* The third byte is the number of the fields that follow. */
		kosu = bunya[2];
		p = bunya + BUNREC_FIRST;
		for (i = 0; i < kosu; i++) {
			if (p[i * BUNREC_SIZE + BUNREC_USE] & BUNUSE_NORMAL)
				kind |= APPINFO_BUNYA_1;
			if (p[i * BUNREC_SIZE + BUNREC_USE] & BUNUSE_PARALLEL)
				kind |= APPINFO_BUNYA_2;
		}
	}
	return kind;
}

int CTangoInfoEdit::SetKugiriInfo(const tagKGRINF *info)
{
	unsigned short len;

	if (!kugiriInfo) {
		if (!(kugiriInfo = new CKugiriInfo)) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
	} else {
		len = kugiriInfo->GetKugiriInfoSize();
		size -= PART_SIZE(len);
	}
	if (!kugiriInfo->SetKugiriInfo(info)) {
		error = kugiriInfo->GetLastError();
		return 0;
	}
	infoTbl2 |= TANGO2_KUGIRI;
	len = kugiriInfo->GetKugiriInfoSize();
	size += PART_SIZE(len);
	return 1;
}

int CTangoInfoEdit::IsSameTango(const tagTANGO *tango, tagHYOKIMODE &mode, int single, int *sameKind)
{
	unsigned long okuri = 0;
	unsigned long i;

	if (mode.hnZn && (infoTbl & TANGO_CHAR) && (charInfo & TANGO_CHAR_HNZN)) {
		/* The width of the characters can be another one, so tango is written in the same way first. */
		tagTANGO work;

		dCopyMemory(&work, tango, sizeof(tagTANGO));
		if (tango->hinsi == TANGO_HINSI_ALL)
			work.hinsi = HINSI_MEISHI;
		if (tango->kind == TANGO_KIND_ALL)
			; /* redundant as written */
		CTangoInfoEdit edit;
		unsigned short tangoHyoki[DIC_HYOKI_SIZE];
		unsigned short userHyoki[DIC_HYOKI_SIZE];
		unsigned short thisHyoki[DIC_HYOKI_SIZE];
		unsigned long i;
		int found;

		edit.SetTangoInfo(&work);
		edit.GetHyoki(work.yomi, tangoHyoki, mode, okuri);
		/* The width depends on the kind of the word: here also as a word of the user. */
		if (tango->kind == TANGO_KIND_ALL) {
			work.kind = TANGOKIND_USER;
			edit.Init();
			edit.SetTangoInfo(&work);
			edit.GetHyoki(work.yomi, userHyoki, mode, okuri);
		}
		if (!((infoTbl & TANGO_OKURI) && mode.okuri == OKURI_ANY)) {
			GetHyoki(tango->yomi, thisHyoki, mode, okuri);
			if (dWStrCompare(tangoHyoki, thisHyoki) != 0) {
				if (tango->kind == TANGO_KIND_ALL) {
					if (dWStrCompare(userHyoki, thisHyoki) != 0)
						return 0;
				} else {
					return 0;
				}
			}
		} else {
			found = 0;
			for (i = 0; i < TANGO_OKURI_KOSU; i++) {
				okuri = (i + 1) << TANGO_OKURI_FORM_SHIFT & TANGO_OKURI_MASK;
				GetHyoki(tango->yomi, thisHyoki, mode, okuri);
				if (dWStrCompare(tangoHyoki, thisHyoki) == 0) {
					found = 1;
					break;
				} else if (tango->kind == TANGO_KIND_ALL && dWStrCompare(userHyoki, thisHyoki) == 0) {
					found = 1;
					break;
				}
			}
			if (!found)
				return 0;
		}
	} else {
		unsigned short thisHyoki[DIC_HYOKI_SIZE];
		int found;

		if (!((infoTbl & TANGO_OKURI) && mode.okuri == OKURI_ANY)) {
			GetHyoki(tango->yomi, thisHyoki, mode, okuri);
			if (dWStrCompare(tango->hyoki, thisHyoki) != 0)
				return 0;
		} else {
			found = 0;
			for (i = 0; i < TANGO_OKURI_KOSU; i++) {
				okuri = (i + 1) << TANGO_OKURI_FORM_SHIFT & TANGO_OKURI_MASK;
				GetHyoki(tango->yomi, thisHyoki, mode, okuri);
				if (dWStrCompare(tango->hyoki, thisHyoki) == 0) {
					found = 1;
					break;
				}
			}
			if (!found)
				return 0;
		}
	}
	if (tango->hinsi == TANGO_HINSI_ALL) {
		if (sameKind)
			*sameKind = tango->kind == GetTangoKind();
		return 1;
	}
	unsigned long kosu = hinsi.GetHinsiCtr(single);
	for (i = 0; i < kosu; i++) {
		if (tango->hinsi == hinsi.GetHinsiNo(i, single)) {
			if (sameKind)
				*sameKind = tango->kind == GetTangoKind();
			return 1;
		}
	}
	return 0;
}

/* A new word with only the written form, the part of speech and the kind; returns 0 if hinsi does not exist. */
int CTangoInfoEdit::SetTangoInfo(const tagTANGO *tango)
{
	unsigned char len;
	unsigned short yomiHyoki[DIC_HYOKI_SIZE];
	unsigned short charAttr[DIC_HYOKI_SIZE];
	short hyokiLen;
	int attr;

	Init();
	/* A written form equal to the reading, in katakana or in hiragana, is only its size, 0 or 1. */
	ConvertAsciiStrToUcs2Zen(yomiHyoki, tango->yomi, 0);
	if (dWStrCompare(yomiHyoki, tango->hyoki) == 0) {
		len = 0;
	} else {
		ConvertAsciiStrToUcs2Zen(yomiHyoki, tango->yomi, 1);
		if (dWStrCompare(yomiHyoki, tango->hyoki) == 0)
			len = 1;
		else
			len = dWStrLength(tango->hyoki) * 2;
	}
	if (!SetHyoki(tango->hyoki, len))
		return 0;
	hyokiLen = dWStrLength(tango->hyoki);
	attr = GetUCSStringAttrForRegister(UCSATTR_ALL, tango->hyoki, hyokiLen, charAttr);
	if (attr & CHAR_ATTR_ALL) {
		infoTbl |= TANGO_CHAR;
		if (attr & CHAR_ATTR_NOT_JIS)
			charInfo |= attr >> TANGO_CHAR_SHIFT;
		if (attr & CHAR_ATTR_HNZN)
			charInfo |= TANGO_CHAR_HNZN;
	}
	if (!hinsi.SetHinsiNo(tango->hinsi))
		return 0;
	SetTangoKind(tango->kind, AUTOKIND_NONE);
	size = len + 1 + (int)hinsi.GetLen() + 2;
	if (infoTbl & TANGO_CHAR)
		size++;
	return 1;
}

void CTangoInfoEdit::SetTangoKind(unsigned long kind, unsigned long autoKind)
{
	if (kind != TANGOKIND_SYSTEM) {
		infoTbl |= TANGO_APPENDED;
		if (kind == TANGOKIND_USER) {
			infoTbl &= ~TANGO_AUTO;
			hinsi.ChgAutoKind(AUTOKIND_NONE);
		} else {
			infoTbl |= TANGO_AUTO;
			hinsi.ChgAutoKind(autoKind);
		}
	} else {
		infoTbl &= ~(TANGO_APPENDED | TANGO_AUTO);
		hinsi.ChgAutoKind(AUTOKIND_NONE);
	}
}

int CTangoInfoEdit::GetCmntInfo(tagCMNTGET *get, unsigned char *anl, unsigned short &pos, tagHYOKIMODE &mode,
    int &found)
{
	if (!(infoTbl2 & (TANGO2_SYSTEM_CMNT | TANGO2_USER_CMNT))) {
		found = 0;
		return 1;
	}
	/* pos counts the comments of the system, then those of the user. */
	if ((infoTbl2 & TANGO2_SYSTEM_CMNT) && pos < systemCmnt->GetCmntCtr()) {
		if (!systemCmnt->GetCmntInfo(get, 0, pos, &found)) {
			error = systemCmnt->GetLastError();
			return 0;
		}
		return 1;
	}
	if (infoTbl2 & TANGO2_USER_CMNT) {
		unsigned long no;
		unsigned short index;
		unsigned short start;
		/* The comments of the parts of speech before this one. */
		unsigned short passed = 0;
		CDicHinsi words;
		unsigned long i;

		words.SetHinsiAnl(anl);
		for (i = 0; i < words.GetHinsiCtr(1); i++) {
			no = words.GetHinsiNo(i, 1);
			if (words.GetHinsiCtr(0) == 1)
				no = 0;
			index = pos;
			if (infoTbl2 & TANGO2_SYSTEM_CMNT)
				index -= systemCmnt->GetCmntCtr();
			if (passed)
				index -= passed;
			start = index;
			if (!userCmnt->GetCmntInfo(get, no, index, &found)) {
				error = userCmnt->GetLastError();
				return 0;
			}
			if (found != 1) {
				passed += userCmnt->GetCmntCtr(no);
			} else {
				pos += index - start;
				return 1;
			}
		}
	}
	found = 0;
	return 1;
}

int CTangoInfoEdit::GetCmntInfo(tagCMNTPAC *pac, unsigned long hinsi, unsigned short &pos, int &end)
{
	if (!(infoTbl2 & TANGO2_USER_CMNT) && !userCmnt) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	if (!userCmnt->GetCmntInfo(pac, hinsi, pos, &end)) {
		error = userCmnt->GetLastError();
		return 0;
	}
	return 1;
}

/* Adds a comment of the user to a part of speech; it is an error if the word has the same one. */
int CTangoInfoEdit::SetCmntInfo(const tagCMNTPAC *pac, unsigned long hinsi)
{
	unsigned short len;

	if ((infoTbl2 & TANGO2_USER_CMNT) && userCmnt) {
		if (userCmnt->IsSameCmntExist(pac, hinsi)) {
			error = ATOKERR_WORD_EXISTS;
			return 0;
		}
		len = userCmnt->GetCmntSize();
		size -= PART_SIZE(len);
	} else {
		userCmnt = new CCmntInfo;
		if (!userCmnt) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
	}
	if (!userCmnt->SetCmntInfo(pac, hinsi)) {
		error = userCmnt->GetLastError();
		return 0;
	}
	len = userCmnt->GetCmntSize();
	size += PART_SIZE(len);
	infoTbl2 |= TANGO2_USER_CMNT;
	return 1;
}

int CTangoInfoEdit::DeleteCmntInfo(const tagCMNTPAC *pac, unsigned long hinsi)
{
	unsigned short len;

	if ((infoTbl2 & TANGO2_USER_CMNT) && userCmnt) {
		if (!userCmnt->IsSameCmntExist(pac, hinsi)) {
			error = ATOKERR_WORD_NOT_FOUND;
			return 0;
		}
		len = userCmnt->GetCmntSize();
		size -= PART_SIZE(len);
	} else {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	if (!userCmnt->DeleteCmntInfo(pac, hinsi)) {
		error = userCmnt->GetLastError();
		return 0;
	}
	if (userCmnt->GetCmntCtr() == 0) {
		infoTbl2 &= ~TANGO2_USER_CMNT;
		delete userCmnt;
		userCmnt = 0;
	} else {
		len = userCmnt->GetCmntSize();
		size += PART_SIZE(len);
	}
	return 1;
}

/* Whether the user has given the word a comment; `hinsi`: for this part of speech, 0 for any. */
int CTangoInfoEdit::IsCmntInfoExist(unsigned long hinsi) const
{
	if ((infoTbl2 & TANGO2_USER_CMNT) && userCmnt) {
		if (hinsi) {
			if (userCmnt->IsCmntDataExist(hinsi))
				return 1;
		} else {
			return 1;
		}
	}
	return 0;
}

int CTangoInfoEdit::IsSameCmntExist(const tagCMNTPAC *pac, unsigned long hinsi) const
{
	if ((infoTbl2 & TANGO2_USER_CMNT) && userCmnt)
		return userCmnt->IsSameCmntExist(pac, hinsi);
	return 0;
}

unsigned long CTangoInfoEdit::GetTangoKind() const
{
	if (infoTbl & TANGO_APPENDED) {
		return infoTbl & TANGO_AUTO ? TANGOKIND_AUTO : TANGOKIND_USER;
	} else {
		return TANGOKIND_SYSTEM;
	}
}

int CTangoInfoEdit::GetHyoki(const unsigned char *yomi, unsigned short *hyoki, tagHYOKIMODE &mode, unsigned long &okuri)
{
	unsigned long form;
	unsigned char narabi;
	short len;
	short newLen;

	if (hyokiSize > 1)
		dWStrCopy(hyoki, this->hyoki);
	else
		ConvertAsciiStrToUcs2Zen(hyoki, yomi, hyokiSize);
	if (infoTbl & TANGO_OKURI) {
		if (mode.okuri == OKURI_ANY) {
			if (okuri & TANGO_OKURI_MASK) {
				form = (unsigned char)(okuri >> TANGO_OKURI_FORM_SHIFT) - 1;
			} else {
				if (okuriIndex >= TANGO_OKURI_KOSU)
					return 0;
				narabi = this->okuri[TANGO_OKURI_NARABI];
				form = narabi >> (TANGO_OKURI_SHIFT - okuriIndex * 2) & 3;
				if (form == 0) /* there are no more forms */
					return 0;
				okuri |= form << TANGO_OKURI_FORM_SHIFT & TANGO_OKURI_MASK;
				form--;
			}
		} else {
			form = mode.okuri;
		}
		ChgOkuri(form, this->okuri[TANGO_OKURI_PLACE], hyoki);
	}
	if (mode.hnZn && (infoTbl & TANGO_CHAR) && (charInfo & TANGO_CHAR_HNZN)
	    && (GetTangoKind() & mode.hnZnTangoKind)) {
		len = dWStrLength(hyoki);
		UCSZorHUnityString(hyoki, len, hyoki, &newLen, DIC_HYOKI_MAX, mode.zenCodeRule, mode.hnZnKind,
		    mode.hanKigo, mode.zenKigo);
		hyoki[newLen] = 0;
	}
	return 1;
}

/* Takes away from hyoki the kana that the form `okuri` (0, 1 or 2) leaves out. */
void CTangoInfoEdit::ChgOkuri(unsigned long okuri, unsigned char place, unsigned short *hyoki)
{
	short first = -1;
	short second = -1;
	unsigned long dst;
	unsigned long src;

	if ((okuri == 0 && (place & OKURI_FORM0_FIRST)) || okuri == 1) {
		if (okuri == 0 || (okuri == 1 && (place & OKURI_FORM1_FIRST))) /* okuri == 1: redundant as written */
			first = place & OKURI_FIRST_MASK;
		if (okuri == 1 && (place & OKURI_FORM1_SECOND))
			second = (place & OKURI_SECOND_MASK) >> OKURI_SECOND_SHIFT;
	}
	for (src = 0, dst = 0; hyoki[src];) {
		if (src == first || src == second) {
			src++;
		} else {
			hyoki[dst] = hyoki[src];
			dst++;
			src++;
		}
	}
	hyoki[dst] = 0;
}

/* Returns 0 if there are no more forms with okurigana. */
int CTangoInfoEdit::GetInfo(tagDICGET *get, tagHYOKIMODE &mode)
{
	if (!GetHyoki(get->yomi, get->hyoki, mode, get->okuri))
		return 0;
	get->hyokiLen = dWStrLength(get->hyoki);
	hinsi.GetHinsiAnl(get->hinsi, 1);
	if (infoTbl & TANGO_TIME)
		get->timeInfo = timeInfo;
	else
		get->timeInfo = 0;
	if (infoTbl & TANGO_CHAR)
		*(get->hinsi + 4) |= charInfo >> 6; /* HINSI4_CODE */
	return 1;
}

/* Copies the meanings and the fields in the space that `imi` has, and the words that go with it (kyoki) in `cat`. */
void CTangoInfoEdit::GetInfo(tagIMIGET *imi, tagCATGET *cat)
{
	unsigned long imiLen;
	unsigned long bunyaLen;

	if (imi) {
		imiLen = imiSize;
		bunyaLen = bunyaSize;
		/* An imi is two bytes and a bunya three; those that do not fit are left out. */
		if ((infoTbl & TANGO_IMI) && imiLen) {
			if (imiLen < imi->imiSize) {
				imi->imiSize = imiLen;
				dCopyMemory(imi->imi, this->imi, imiLen);
			} else {
				imi->imiSize = imi->imiSize / 2 * 2;
				dCopyMemory(imi->imi, this->imi, imi->imiSize);
			}
		} else {
			imi->imiSize = 0;
		}
		if ((infoTbl & TANGO_BUNYA) && bunyaLen) {
			if (bunyaLen < imi->bunyaSize) {
				imi->bunyaSize = bunyaLen;
				dCopyMemory(imi->bunya, bunya, bunyaLen);
			} else {
				imi->bunyaSize = imi->bunyaSize / 3 * 3;
				dCopyMemory(imi->bunya, bunya, imi->bunyaSize);
			}
		} else {
			imi->bunyaSize = 0;
		}
	}
	if (cat)
		catInfo.GetInfo(cat);
}

int CTangoInfoEdit::IsNeeded(const unsigned char *anl)
{
	unsigned char thisAnl[HINSI_ANL_SIZE];
	unsigned long i;

	if (!hinsi.GetHinsiAnl(thisAnl, 1))
		return 0;
	/* The bytes from HINANL_POS_KOYU to HINANL_POS_DOSHI. */
	for (i = 0; i < 4; i++) {
		if (!anl[i + HINSI_ANL_MASK])
			continue;
		else if (thisAnl[i + HINSI_ANL_MASK] & anl[i + HINSI_ANL_MASK])
			return 1;
	}
	return 0;
}

void CTangoInfoEdit::SetOkuriNarabi(unsigned char narabi)
{
	unsigned char old;

	if (infoTbl & TANGO_OKURI) {
		old = okuri[TANGO_OKURI_NARABI];
		/* The first form is old >> 6; if it is this one the last return is taken. */
		if (old >> 3 == narabi)
			return;
		else if ((old >> 4 & 3) == narabi)
			/* NOTE: bug: must be (old & 0xC) at the end: the third form is lost. */
			old = narabi << 6 | (old & 0xC0) >> 2 | (narabi & 0xC);
		else if ((old >> 2 & 3) == narabi)
			old = narabi << 6 | (old >> 2 & 0x3C);
		else
			return;
		okuri[TANGO_OKURI_NARABI] = old;
	}
}

int CTangoInfoEdit::MakeAppendTango(const CTangoInfoEdit &src)
{
	hyokiSize = src.hyokiSize;
	size = 1;
	if (hyokiSize > 1) {
		hyoki = new unsigned short[hyokiSize + 1];
		if (!hyoki) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		dWStrCopy(hyoki, src.hyoki);
	}
	size += hyokiSize;
	hinsi = src.hinsi;
	size += hinsi.GetLen();
	size += 2;
	infoTbl |= src.infoTbl & (TANGO_APPENDED | TANGO_AUTO);
	infoTbl |= TANGO_LEARNT;
	if (src.infoTbl & TANGO_CHAR) {
		charInfo = src.charInfo;
		size++;
		infoTbl |= TANGO_CHAR;
	}
	if (src.infoTbl & TANGO_OKURI) {
		okuri[TANGO_OKURI_PLACE] = src.okuri[TANGO_OKURI_PLACE];
		okuri[TANGO_OKURI_NARABI] = src.okuri[TANGO_OKURI_NARABI];
		size += TANGO_OKURI_SIZE;
		infoTbl |= TANGO_OKURI;
	}
	return 1;
}

void CTangoInfoEdit::SetTimeInfo(unsigned long time)
{
	if (!(infoTbl & TANGO_TIME)) {
		infoTbl |= TANGO_TIME;
		size += 4;
	}
	timeInfo = time;
}

void CTangoInfoEdit::SetDelHinsi(unsigned long hinsi)
{
	size -= this->hinsi.GetLen();
	this->hinsi.DeleteHinsiNo(hinsi);
	size += this->hinsi.GetLen();
}

void CTangoInfoEdit::DeleteKugiriInfo()
{
	unsigned short len;

	if ((infoTbl2 & TANGO2_KUGIRI) && kugiriInfo) {
		len = kugiriInfo->GetKugiriInfoSize();
		size -= PART_SIZE(len);
		delete kugiriInfo;
		kugiriInfo = 0;
		infoTbl2 &= ~TANGO2_KUGIRI;
	}
}

/* The comments of the other parts of speech and the division go away. */
int CTangoInfoEdit::ChgHinsiNo(unsigned long hinsi)
{
	unsigned long autoKind;
	unsigned short len;

	autoKind = this->hinsi.GetAutoKind();
	size -= this->hinsi.GetLen();
	if (!this->hinsi.SetHinsiNo(hinsi)) {
		error = 0;
		return 0;
	}
	if (!this->hinsi.ChgAutoKind(autoKind)) {
		error = 0;
		return 0;
	}
	size += this->hinsi.GetLen();
	if ((infoTbl2 & TANGO2_USER_CMNT) && userCmnt) {
		len = userCmnt->GetCmntSize();
		size -= PART_SIZE(len);
		userCmnt->CheckAndDeleteCmntInfo(hinsi);
		if (userCmnt->GetCmntCtr() == 0) {
			delete userCmnt;
			userCmnt = 0;
			infoTbl2 &= ~TANGO2_USER_CMNT;
		} else {
			len = userCmnt->GetCmntSize();
			size += PART_SIZE(len);
		}
	}
	DeleteKugiriInfo();
	return 1;
}

void CTangoInfoEdit::ChgTangoKind(unsigned long kind)
{
	unsigned long tangoKind;
	unsigned long autoKind;

	tangoKind = kind & 0xFFFF;
	if (tangoKind != TANGOKIND_SYSTEM) {
		infoTbl |= TANGO_APPENDED;
		if (tangoKind != TANGOKIND_USER)
			infoTbl |= TANGO_AUTO;
		else
			infoTbl &= ~TANGO_AUTO;
	} else {
		infoTbl &= ~TANGO_APPENDED;
	}
	size -= hinsi.GetLen();
	if (tangoKind == TANGOKIND_AUTO) {
		autoKind = kind >> 16 & 0xFFFF;
		hinsi.ChgAutoKind(autoKind);
	} else {
		hinsi.ChgAutoKind(AUTOKIND_NONE);
	}
	size += hinsi.GetLen();
}

unsigned char CTangoInfoEdit::GetAppInfo() const
{
	unsigned char info = 0;

	if (infoTbl & TANGO_APPENDED)
		info |= APPINFO_USER;
	if (infoTbl & TANGO_BUNYA)
		info |= APPINFO_BUNYA_1 | APPINFO_BUNYA_2;
	if ((infoTbl & TANGO_IMI) || (infoTbl2 & TANGO2_SYSTEM_KYOKI))
		info |= APPINFO_IMI;
	if (infoTbl2 & TANGO2_USER_KYOKI)
		info |= APPINFO_USER_KYOKI;
	if (infoTbl2 & TANGO2_SYSTEM_CMNT)
		info |= APPINFO_SYSTEM_CMNT;
	if (infoTbl2 & TANGO2_USER_CMNT)
		info |= APPINFO_USER_CMNT;
	if (infoTbl2 & TANGO2_KUGIRI)
		info |= APPINFO_KUGIRI;
	return info;
}

/* If it returns 0 the word has no part of speech any more. */
int CTangoInfoEdit::SetHinsiAnl(const unsigned char *anl)
{
	size -= hinsi.GetLen();
	if (!hinsi.SetHinsiAnl(anl))
		return 0;
	size += hinsi.GetLen();
	return 1;
}

/* Adds a word that goes with this one (kyoki), chosen by the user. */
int CTangoInfoEdit::AppendCat(tagTANGO *key, tagTANGO *target, unsigned char *frontMask, unsigned char *backMask,
    int copyMask)
{
	tagCATGET info;
	unsigned char buf[CAT_APPEND_MAX_SIZE];

	info.size = CAT_APPEND_MAX_SIZE;
	info.buf = buf;
	if (!CCatInfo::CnvUtCatToCatGet(&info, key, target, frontMask, backMask))
		return 0;
	if (infoTbl2 & (TANGO2_SYSTEM_KYOKI | TANGO2_USER_KYOKI)) {
		size -= catInfo.GetSize();
		if (!catInfo.Expand(CAT_BUF_SIZE)) {
			error = catInfo.GetLastError();
			return 0;
		}
		if (!catInfo.Merge(&info, CAT_APPEND, copyMask)) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
	} else {
		catInfo.Init(0);
		if (!catInfo.SetInfo(&info, 0)) {
			error = catInfo.GetLastError();
			return 0;
		}
	}
	size += catInfo.GetSize();
	infoTbl2 |= TANGO2_USER_KYOKI;
	return 1;
}

int CTangoInfoEdit::DeleteCat(tagTANGO *key, tagTANGO *target, unsigned char *frontMask, unsigned char *backMask)
{
	if (infoTbl2 & TANGO2_USER_KYOKI) {
		size -= catInfo.GetSize();
		if (!catInfo.Delete(key, target, frontMask, backMask)) {
			error = catInfo.GetLastError();
			return 0;
		}
		if (catInfo.GetUserSize() == 0) {
			infoTbl2 &= ~TANGO2_USER_KYOKI;
			if (catInfo.GetSystemSize() == 0) {
				infoTbl2 &= ~TANGO2_SYSTEM_KYOKI;
				return 1;
			}
		}
		size += catInfo.GetSize();
		return 1;
	}
	error = ATOKERR_WORD_NOT_FOUND;
	return 0;
}

/* Learns the words that were beside this one; those of the system are not kept. */
int CTangoInfoEdit::LrnCat(const tagGAKTGT *tgt, const tagGAKINF *inf)
{
	if (infoTbl2 & (TANGO2_SYSTEM_KYOKI | TANGO2_USER_KYOKI)) {
		size -= catInfo.GetSize();
		if (infoTbl2 & TANGO2_SYSTEM_KYOKI) {
			catInfo.DeleteSysKyoki();
			infoTbl2 &= ~TANGO2_SYSTEM_KYOKI;
		}
		/* One word before and one after. */
		if (!catInfo.Expand(CAT_LEARN_MAX_SIZE * 2)) {
			error = catInfo.GetLastError();
			return 0;
		}
	} else {
		if (!catInfo.Init(CAT_LEARN_MAX_SIZE * 2)) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
	}
	if (!catInfo.Merge(tgt, inf)) {
		error = catInfo.GetLastError();
		return 0;
	}
	if (catInfo.GetUserSize())
		infoTbl2 |= TANGO2_USER_KYOKI;
	size += catInfo.GetSize();
	return 1;
}

int CTangoInfoEdit::MergeCat(const tagCATGET *info, unsigned long kind, int copyMask)
{
	if (infoTbl2 & (TANGO2_SYSTEM_KYOKI | TANGO2_USER_KYOKI)) {
		size -= catInfo.GetSize();
		if (!catInfo.Expand(CAT_MAX_SIZE)) {
			error = catInfo.GetLastError();
			return 0;
		}
		if (!catInfo.Merge(info, kind, copyMask)) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
	} else {
		catInfo.Init(0);
		if (!catInfo.SetInfo(info, kind)) {
			error = catInfo.GetLastError();
			return 0;
		}
	}
	size += catInfo.GetSize();
	if (catInfo.GetUserSize())
		infoTbl2 |= TANGO2_USER_KYOKI;
	if (catInfo.GetSystemSize())
		infoTbl2 |= TANGO2_SYSTEM_KYOKI;
	return 1;
}

void CTangoInfoEdit::SetVisible()
{
	size -= hinsi.GetLen();
	hinsi.SetVisible();
	size += hinsi.GetLen();
}

/* In bytes, also for a form that is the reading. */
unsigned long CTangoInfoEdit::GetHyokiSize(const unsigned char *yomi)
{
	if (hyokiSize < 2)
		return dStrLength(yomi) * 2;
	return hyokiSize;
}

int CTangoInfoEdit::GetCmntInfo(CCmntInfo &info)
{
	if ((infoTbl2 & TANGO2_USER_CMNT) && userCmnt) {
		if (!info.Copy(*userCmnt)) {
			error = info.GetLastError();
			return 0;
		}
		return 1;
	}
	return 0;
}

int CTangoInfoEdit::SetCmntInfo(const CCmntInfo &info)
{
	if ((infoTbl2 & TANGO2_USER_CMNT) && userCmnt)
		size -= userCmnt->GetSize();
	if (!userCmnt) {
		if (!(userCmnt = new CCmntInfo)) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
	} else {
		userCmnt->Init();
	}
	if (!userCmnt->Copy(info)) {
		error = userCmnt->GetLastError();
		return 0;
	}
	infoTbl2 |= TANGO2_USER_CMNT;
	size += userCmnt->GetSize();
	return 1;
}

/* A word that was only learnt becomes one that the user or the engine has registered. */
void CTangoInfoEdit::SetLrnToAppend(unsigned long kind)
{
	if (infoTbl & TANGO_LEARNT)
		infoTbl &= ~TANGO_LEARNT;
	infoTbl |= TANGO_APPENDED;
	if (kind == TANGOKIND_USER)
		infoTbl &= ~TANGO_AUTO;
	else if (kind == TANGOKIND_AUTO)
		infoTbl |= TANGO_AUTO;
}

/* Whether the written forms are equal once the characters have the width that the user wants. */
int CTangoInfoEdit::CompareHyoki(const unsigned char *yomi, const CTangoInfoEdit &other, tagHYOKIMODE &mode)
{
	unsigned short thisHyoki[DIC_HYOKI_SIZE];
	unsigned short otherHyoki[DIC_HYOKI_SIZE];
	short len;
	short newLen;

	if (hyokiSize == 1 && other.hyokiSize == 1) {
		return 1;
	} else if ((hyokiSize == 1 && other.hyokiSize != 1) || (hyokiSize != 1 && other.hyokiSize == 1)) {
		return 0;
	} else {
		if (hyokiSize < 2)
			ConvertAsciiStrToUcs2Zen(thisHyoki, yomi, hyokiSize);
		else
			dWStrCopy(thisHyoki, hyoki);
		if (other.hyokiSize < 2)
			ConvertAsciiStrToUcs2Zen(otherHyoki, yomi, other.hyokiSize);
		else
			dWStrCopy(otherHyoki, other.hyoki);
		if (GetTangoKind() & mode.hnZnTangoKind) {
			len = dWStrLength(thisHyoki);
			UCSZorHUnityString(thisHyoki, len, thisHyoki, &newLen, DIC_HYOKI_MAX, mode.zenCodeRule,
			    mode.hnZnKind, mode.hanKigo, mode.zenKigo);
			thisHyoki[newLen] = 0;
		}
		if (other.GetTangoKind() & mode.hnZnTangoKind) {
			len = dWStrLength(otherHyoki);
			UCSZorHUnityString(otherHyoki, len, otherHyoki, &newLen, DIC_HYOKI_MAX, mode.zenCodeRule,
			    mode.hnZnKind, mode.hanKigo, mode.zenKigo);
			otherHyoki[newLen] = 0;
		}
		return dWStrCompare(thisHyoki, otherHyoki) == 0;
	}
}

/* TANGO_CHAR is only added: it stays if the new form does not need it. */
int CTangoInfoEdit::ChgHyoki(const unsigned char *yomi, const unsigned short *hyoki)
{
	unsigned char len;
	unsigned short yomiHyoki[DIC_HYOKI_SIZE];
	unsigned short charAttr[DIC_HYOKI_SIZE];
	short hyokiLen;
	int attr;

	size -= hyokiSize;
	ConvertAsciiStrToUcs2Zen(yomiHyoki, yomi, 0);
	if (dWStrCompare(yomiHyoki, hyoki) == 0) {
		len = 0;
	} else {
		ConvertAsciiStrToUcs2Zen(yomiHyoki, yomi, 1);
		if (dWStrCompare(yomiHyoki, hyoki) == 0)
			len = 1;
		else
			len = dWStrLength(hyoki) * 2;
	}
	if (!SetHyoki(hyoki, len))
		return 0;
	hyokiLen = dWStrLength(hyoki);
	attr = GetUCSStringAttrForRegister(UCSATTR_ALL, hyoki, hyokiLen, charAttr);
	if (attr & CHAR_ATTR_ALL) {
		if (!(infoTbl & TANGO_CHAR))
			size++;
		infoTbl |= TANGO_CHAR; /* NOTE: bug: charInfo keeps the bits of the old form, or has no value */
		if (attr & CHAR_ATTR_NOT_JIS)
			charInfo |= attr >> TANGO_CHAR_SHIFT;
		if (attr & CHAR_ATTR_HNZN)
			charInfo |= TANGO_CHAR_HNZN;
	}
	size += hyokiSize;
	return 1;
}

void CTangoInfoEdit::DeleteUserCmnt()
{
	if (infoTbl2 & TANGO2_USER_CMNT) {
		if (userCmnt) {
			size -= userCmnt->GetSize();
			delete userCmnt;
			userCmnt = 0;
		}
		infoTbl2 &= ~TANGO2_USER_CMNT;
	}
}
