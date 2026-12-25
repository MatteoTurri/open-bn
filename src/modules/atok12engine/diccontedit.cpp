/*
 * The words of one reading: how they are read from the form of the file and written back, looked for, added, changed
 * and deleted. contSize, the size of that form, is kept up to date with every change.
 */

#include "constatok.h"
#include "constdic.h"
#include "diccontedit.h"
#include "atokerror.h"
#include "memutil.h"

CDicContEdit::CDicContEdit()
{
	recordTbl = 0;
	tangoInfoCtr = 0;
	contSize = CONT_EMPTY_SIZE;
	unk_8 = 0;
	lineupInfo = 0;
}

CDicContEdit::~CDicContEdit()
{
	unsigned long i;

	for (i = 0; i < tangoInfoCtr; i++)
		delete tangoInfo[i];
	if (unk_8)
		delete[] unk_8;
	if (lineupInfo)
		delete lineupInfo;
}

int CDicContEdit::Init()
{
	unsigned long i;

	recordTbl = 0;
	contSize = CONT_EMPTY_SIZE;
	for (i = 0; i < tangoInfoCtr; i++)
		delete tangoInfo[i];
	tangoInfoCtr = 0;
	if (unk_8) {
		delete[] unk_8;
		unk_8 = 0;
	}
	if (lineupInfo) {
		delete lineupInfo;
		lineupInfo = 0;
	}
	return 1;
}

int CDicContEdit::Copy(const CDicContEdit &src)
{
	unsigned long i;

	Init();
	tangoInfoCtr = src.GetTangoInfoCtr();
	contSize = src.GetContSize();
	for (i = 0; i < tangoInfoCtr; i++) {
		tangoInfo[i] = new CTangoInfoEdit;
		if (!tangoInfo[i]) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		if (!tangoInfo[i]->Copy(*src.tangoInfo[i])) /* NOTE: bug: error is not set */
			return 0;
	}
	recordTbl = src.GetRecordTbl();
	if (recordTbl & CONT_KAKARI) {
		dCopyMemory(kakari, src.kakari, sizeof(kakari));
		kakariNo = src.kakariNo;
	}
	if (recordTbl & CONT_LINEUP) {
		if (!lineupInfo) { /* redundant as written */
			lineupInfo = new CLineupInfo;
			if (!lineupInfo) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
		}
		if (!lineupInfo->Copy(src.GetLineupInfo())) {
			error = lineupInfo->GetLastError();
			return 0;
		}
	}
	if (recordTbl & CONT_20) {
		/* This part is not kept. */
	}
	return 1;
}

int CDicContEdit::SetContData(const unsigned char *src, unsigned short &pos)
{
	unsigned long i;

	recordTbl = src[0];
	pos = 1;
	for (i = 0; i < tangoInfoCtr; i++)
		delete tangoInfo[i];
	tangoInfoCtr = 0; /* redundant as written */
	if (src[pos] & CONT_LONG_KOSU) {
		unsigned short high;

		high = src[pos + 1];
		tangoInfoCtr = high * 0x80 + (src[pos] & 0x7F);
		pos += 2;
	} else {
		tangoInfoCtr = src[pos++];
	}
	for (i = 0; i < tangoInfoCtr; i++) {
		unsigned short len;

		tangoInfo[i] = new CTangoInfoEdit;
		if (!tangoInfo[i]) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		len = 0;
		if (!tangoInfo[i]->SetTangoData(&src[pos], contSize, len)) /* NOTE: bug: error is not set */
			return 0;
		pos += len;
	}
	if (recordTbl & CONT_KAKARI) {
		dCopyMemory(kakari, &src[pos], sizeof(kakari));
		pos += sizeof(kakari);
		kakariNo = src[pos++];
	}
	if (recordTbl & CONT_LINEUP) {
		if (!lineupInfo) {
			if (!(lineupInfo = new CLineupInfo)) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
		}
		if (!lineupInfo->SetData(&src[pos])) {
			error = lineupInfo->GetLastError();
			return 0;
		}
		pos += (lineupInfo->GetInfoCtr() + 1) * 2;
	}
	if (recordTbl & CONT_20) {
		/* This part is not kept. */
	}
	return 1;
}

int CDicContEdit::GetContData(unsigned char *dst, unsigned short &pos)
{
	unsigned short len;
	unsigned long i;

	dst[0] = recordTbl;
	pos = 1;
	if (tangoInfoCtr < CONT_LONG_KOSU) {
		dst[pos] = tangoInfoCtr;
		pos++;
	} else {
		dst[pos] = (tangoInfoCtr & 0x7F) | CONT_LONG_KOSU;
		pos++;
		dst[pos] = tangoInfoCtr / 0x80;
		pos++;
	}
	for (i = 0; i < tangoInfoCtr; i++) {
		len = 0;
		if (!tangoInfo[i]->GetTangoData(&dst[pos], len))
			return 0;
		pos += len;
	}
	if (recordTbl & CONT_KAKARI) {
		dCopyMemory(&dst[pos], kakari, sizeof(kakari));
		pos += sizeof(kakari);
		dst[pos] = kakariNo;
		pos++;
	}
	if (recordTbl & CONT_LINEUP && lineupInfo) {
		if (!lineupInfo->GetData(&dst[pos]))
			return 0;
		pos += (lineupInfo->GetInfoCtr() + 1) * 2;
	}
	if (recordTbl & CONT_20) {
		/* This part is not kept. */
	}
	return 1;
}

/* Does not check that there is room for the word (CONT_TANGO_MAX). */
int CDicContEdit::SetTangoInfo(const CTangoInfoEdit &tango)
{
	CTangoInfoEdit *copy;

	copy = new CTangoInfoEdit;
	if (!copy) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	if (!copy->Copy(tango)) /* NOTE: bug: error is not set */
		return 0;
	tangoInfo[tangoInfoCtr] = copy;
	contSize += copy->GetTangoInfoSize();
	tangoInfoCtr++;
	if (tangoInfoCtr == CONT_LONG_KOSU)
		contSize++;
	return 1;
}

int CDicContEdit::SetTangoInfo(const CTangoInfoEdit &tango, unsigned short no)
{
	if (no > tangoInfoCtr)
		return 0;
	else if (no == tangoInfoCtr)
		return SetTangoInfo(tango);
	contSize -= tangoInfo[no]->GetTangoInfoSize();
	if (!tangoInfo[no]->Copy(tango)) {
		error = tangoInfo[no]->GetLastError();
		return 0;
	}
	contSize += tangoInfo[no]->GetTangoInfoSize();
	return 1;
}

/* Collects in sowa the parts of speech of all the words: the four bytes from HINSI_ANL_MASK on. */
int CDicContEdit::GetHinSowa(unsigned char *sowa)
{
	unsigned char anl[HINSI_ANL_SIZE];
	unsigned long i;

	dZeroMemory(sowa, 4);
	for (i = 0; i < tangoInfoCtr; i++) {
		if (!tangoInfo[i]->GetHinsiAnl(anl, 1))
			return 0;
		sowa[0] |= anl[HINSI_ANL_MASK];
		sowa[1] |= anl[HINSI_ANL_MASK + 1];
		sowa[2] |= anl[HINSI_ANL_MASK + 2];
		sowa[3] |= anl[HINSI_ANL_MASK + 3];
	}
	return 1;
}

/* The flags of all the words together, and APPINFO_KAKARI. */
unsigned char CDicContEdit::GetAppInfo()
{
	unsigned char appInfo;
	unsigned long i;

	appInfo = 0;
	for (i = 0; i < tangoInfoCtr; i++)
		appInfo |= tangoInfo[i]->GetAppInfo();
	if (recordTbl & CONT_KAKARI)
		appInfo |= APPINFO_KAKARI;
	return appInfo;
}

int CDicContEdit::IsSameTangoExist(const unsigned char *yomi, const CTangoInfoEdit &tango, tagHYOKIMODE &mode,
    unsigned short &no, int single)
{
	int result;
	unsigned short i;

	for (i = no; i < tangoInfoCtr; i++) {
		result = tangoInfo[i]->Compare(yomi, tango, mode, single);
		if (result != -1) {
			no = i;
			return result;
		}
	}
	return -1;
}

int CDicContEdit::IsSameTangoExist(const tagTANGO *tango, tagHYOKIMODE &mode, unsigned short &no, int single,
    int *sameKind)
{
	unsigned short i;

	for (i = no; i < tangoInfoCtr; i++) {
		if (tangoInfo[i]->IsSameTango(tango, mode, single, sameKind)) {
			no = i;
			return 1;
		}
	}
	return 0;
}

/* Looks for an equal word among those that are offered before the word `last`; `no` is the one found. */
int CDicContEdit::IsSameUserTangoExist(const unsigned char *yomi, const CTangoInfoEdit &tango, tagHYOKIMODE &mode,
    unsigned short &no, unsigned short last)
{
	if (recordTbl & CONT_LINEUP && lineupInfo) {
		unsigned long index;
		unsigned long i;

		index = lineupInfo->GetIndex(last);
		for (i = 0; i < index; i++) {
			no = lineupInfo->Get(i);
			if (!tangoInfo[no & KOHO_TANGO_MASK]->Compare(yomi, tango, mode, 0)) {
				no &= KOHO_TANGO_MASK;
				return 1;
			}
		}
	} else {
		unsigned short i;

		for (i = 0; i < last; i++) {
			if (!tangoInfo[i]->Compare(yomi, tango, mode, 0)) {
				no = i;
				return 1;
			}
		}
	}
	return 0;
}

/*
 * Takes the word away from the record, or only one part of speech if it has more; a word that was only learnt stays.
 * SetDelete() instead leaves the word there with a mark.
 */
int CDicContEdit::DeleteTango(const tagTANGO *tango, tagHYOKIMODE &mode)
{
	int deleted;
	unsigned long i;

	deleted = 0;
	for (i = 0; i < tangoInfoCtr; i++) {
		if (tangoInfo[i]->IsSameTango(tango, mode, 1, 0)) {
			if (tangoInfo[i]->IsLrnTango())
				continue;
			contSize -= tangoInfo[i]->GetTangoInfoSize();
			if (tangoInfo[i]->GetHinsiCtr(1) > 1 && tango->hinsi != TANGO_HINSI_ALL) {
				tangoInfo[i]->SetDelHinsi(tango->hinsi);
				deleted = 1;
				contSize += tangoInfo[i]->GetTangoInfoSize();
			} else {
				delete tangoInfo[i];
				if (tangoInfoCtr != 1)
					dMoveMemory(&tangoInfo[i], &tangoInfo[i + 1],
					    (tangoInfoCtr - (i + 1)) * sizeof(tangoInfo[0]));
				if (recordTbl & CONT_LINEUP) {
					lineupInfo->Remove(i);
					contSize -= 2;
				}
				if (tangoInfoCtr == CONT_LONG_KOSU)
					contSize--;
				tangoInfoCtr--;
				i--;
				deleted = 1;
			}
		}
	}
	if (!deleted)
		error = ATOKERR_WORD_NOT_FOUND;
	return deleted;
}

/*
 * Changes `from` into `to`, with the same reading. If `to` is there already it must be invisible, only learnt or
 * deleted: it becomes a word of the user again, and `from` is deleted.
 */
int CDicContEdit::ChangeTango(const tagTANGO *from, const tagTANGO *to, tagHYOKIMODE &mode, unsigned long time)
{
	unsigned short no = 0;
	unsigned short toNo;
	CCmntInfo cmnt;

	if (!IsSameTangoExist(from, mode, no, 1, 0)) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	if (IsUserCmntExist(no, from->hinsi)) {
		if (!GetCmntInfo(no, cmnt))
			return 0;
		cmnt.CheckAndDeleteCmntInfo(from->hinsi);
	}
	if (dWStrCompare(from->hyoki, to->hyoki) || from->hinsi != to->hinsi) {
		toNo = 0;
		if (IsSameTangoExist(to, mode, toNo, 1, 0)) {
			if (IsInvisible(toNo)) {
				SetVisible(toNo);
				ChgTangoKind(toNo, to->kind);
				if (time)
					SetTimeInfo(toNo, time);
			} else if (IsLrnTango(toNo)) {
				if (GetHinsiCtr(toNo, 0) > 1) {
					/* Only this part of speech becomes a word of the user. */
					SetDelHinsi(toNo, to->hinsi);
					toNo = GetTangoInfoCtr();
					if (toNo >= CONT_TANGO_MAX) {
						error = ATOKERR_RECORD_FULL;
						return 0;
					}
					CTangoInfoEdit tango;

					tango.SetTangoInfo(to);
					if (time)
						tango.SetTimeInfo(time);
					if (!SetTangoInfo(tango))
						return 0;
					if (recordTbl & CONT_LINEUP) {
						if (!SetLineupInfo(toNo, 0))
							return 0;
					}
				} else {
					SetLrnToAppend(toNo, TANGOKIND_USER);
					if (time)
						SetTimeInfo(toNo, time);
				}
			} else if (IsDeleted(toNo)) {
				if (GetHinsiCtr(toNo, 0) > 1) {
					toNo = GetTangoInfoCtr();
					if (toNo >= CONT_TANGO_MAX) {
						error = ATOKERR_RECORD_FULL;
						return 0;
					}
					CTangoInfoEdit tango;

					tango.SetTangoInfo(to);
					if (time)
						tango.SetTimeInfo(time);
					if (!SetTangoInfo(tango))
						return 0;
					if (recordTbl & CONT_LINEUP) {
						if (!SetLineupInfo(toNo, 0))
							return 0;
					}
				} else {
					SetUndelete(toNo);
				}
			} else {
				error = ATOKERR_WORD_EXISTS;
				return 0;
			}
			if (cmnt.GetCmntCtr()) {
				if (!SetCmntInfo(toNo, cmnt))
					return 0;
			}
			if (!DeleteTango(from, mode))
				return 0;
			return 1;
		}

		unsigned long kind;
		unsigned long hinsiCtr;

		kind = tangoInfo[no]->GetTangoKind();
		hinsiCtr = tangoInfo[no]->GetHinsiCtr(0);
		if (hinsiCtr > 1) {
			/* The word keeps its other parts of speech, and the changed one becomes a new word. */
			contSize -= tangoInfo[no]->GetTangoInfoSize();
			tangoInfo[no]->SetDelHinsi(from->hinsi);
			contSize += tangoInfo[no]->GetTangoInfoSize();
			CTangoInfoEdit tango;

			tango.SetTangoInfo(to);
			tango.SetTimeInfo(time);
			if (cmnt.GetCmntCtr() > 1) /* NOTE: bug: a single comment is lost */
				tango.SetCmntInfo(cmnt);
			if (!SetTangoInfo(tango)) /* NOTE: bug: no check of CONT_TANGO_MAX */
				return 0;
			if (recordTbl & CONT_LINEUP)
				SetLineupInfo(tangoInfoCtr - 1, 0);
		} else {
			contSize -= tangoInfo[no]->GetTangoInfoSize();
			if (!tangoInfo[no]->ChgHyoki(to->yomi, to->hyoki)) {
				error = tangoInfo[no]->GetLastError();
				return 0;
			}
			tangoInfo[no]->ChgHinsiNo(to->hinsi);
			if (kind != to->kind)
				tangoInfo[no]->ChgTangoKind(to->kind);
			if (tangoInfo[no]->IsKugiriInfoExist())
				tangoInfo[no]->DeleteKugiriInfo();
			contSize += tangoInfo[no]->GetTangoInfoSize();
		}
	} else {
		unsigned long hinsiCtr;

		hinsiCtr = tangoInfo[no]->GetHinsiCtr(0);
		if (hinsiCtr > 1) {
			/* The word keeps its other parts of speech, and the changed one becomes a new word. */
			contSize -= tangoInfo[no]->GetTangoInfoSize();
			tangoInfo[no]->SetDelHinsi(from->hinsi);
			contSize += tangoInfo[no]->GetTangoInfoSize();
			CTangoInfoEdit tango;

			tango.SetTangoInfo(to);
			tango.SetTimeInfo(time);
			if (cmnt.GetCmntCtr() > 1) /* NOTE: bug: a single comment is lost */
				tango.SetCmntInfo(cmnt);
			if (!SetTangoInfo(tango)) /* NOTE: bug: no check of CONT_TANGO_MAX */
				return 0;
			if (recordTbl & CONT_LINEUP)
				SetLineupInfo(tangoInfoCtr - 1, 0);
		} else {
			contSize -= tangoInfo[no]->GetTangoInfoSize();
			tangoInfo[no]->ChgTangoKind(to->kind);
			contSize += tangoInfo[no]->GetTangoInfoSize();
		}
	}
	return 1;
}

/* Puts the word `no` at the place n of the order; the first word that gets one makes the order. */
int CDicContEdit::SetLineupInfo(unsigned short no, unsigned long n)
{
	if (!lineupInfo) {
		if (!(lineupInfo = new CLineupInfo)) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		recordTbl |= CONT_LINEUP;
		lineupInfo->Insert(0, no);
		contSize += (lineupInfo->GetInfoCtr() + 1) * 2;
		return 1;
	} else {
		if (lineupInfo->GetIndex(no) == -1) {
			lineupInfo->Insert(n, no);
			contSize += 2;
		} else {
			lineupInfo->Move(n, no);
		}
		return 1;
	}
}

void CDicContEdit::ChgTangoKind(unsigned short no, unsigned long kind)
{
	contSize -= tangoInfo[no]->GetTangoInfoSize();
	tangoInfo[no]->ChgTangoKind(kind);
	contSize += tangoInfo[no]->GetTangoInfoSize();
}

void CDicContEdit::SetTimeInfo(unsigned short no, unsigned long time)
{
	contSize -= tangoInfo[no]->GetTangoInfoSize();
	tangoInfo[no]->SetTimeInfo(time);
	contSize += tangoInfo[no]->GetTangoInfoSize();
}

void CDicContEdit::SetDelHinsi(unsigned short no, unsigned long hinsi)
{
	contSize -= tangoInfo[no]->GetTangoInfoSize();
	tangoInfo[no]->SetDelHinsi(hinsi);
	contSize += tangoInfo[no]->GetTangoInfoSize();
}

/* Never fails: without a relation get->found is 0. */
int CDicContEdit::GetKakari(tagDICGET *get, unsigned short no)
{
	if (recordTbl & CONT_KAKARI && kakariNo == (unsigned char)no) {
		dCopyMemory(get->hinsi, kakari, sizeof(kakari));
		get->found = 1;
		return 1;
	}
	get->found = 0;
	return 1;
}

int CDicContEdit::LrnKakari(const tagDICGET *get, unsigned short no)
{
	dCopyMemory(kakari, get->kakari, sizeof(kakari));
	kakariNo = no;
	if (!(recordTbl & CONT_KAKARI)) {
		recordTbl |= CONT_KAKARI;
		contSize += sizeof(kakari) + 1;
	}
	return 1;
}

/*
 * Learns the word as the last one of the reading, from its part of speech alone. What reads kakari takes the first byte
 * for that of HINPOS_DIC_DOSHI.
 */
int CDicContEdit::LrnKakari(const tagTANGO *tango)
{
	CDicHinsi hinsi;
	unsigned char anl[HINSI_ANL_SIZE];

	hinsi.SetHinsiNo(tango->hinsi);
	hinsi.GetHinsiAnl(anl, 0);
	dCopyMemory(kakari, anl + HINSI_ANL_MASK, sizeof(kakari)); /* NOTE: bug: the first byte is HINPOS_KOYU */
	kakariNo = 0;
	if (!(recordTbl & CONT_KAKARI)) {
		recordTbl |= CONT_KAKARI;
		contSize += sizeof(kakari) + 1;
	}
	return 1;
}

/* The comments of a word with one part of speech are kept with hinsi 0. */
int CDicContEdit::IsSameCmntExist(const tagCMNTPAC *pac, unsigned long hinsi, unsigned short no)
{
	if (tangoInfo[no]->GetHinsiCtr(1) == 1)
		hinsi = 0;
	return tangoInfo[no]->IsSameCmntExist(pac, hinsi);
}

int CDicContEdit::SetCmntInfo(const tagCMNTPAC *pac, unsigned long hinsi, unsigned short no)
{
	contSize -= tangoInfo[no]->GetTangoInfoSize();
	if (tangoInfo[no]->GetHinsiCtr(1) == 1)
		hinsi = 0;
	if (!tangoInfo[no]->SetCmntInfo(pac, hinsi)) {
		error = tangoInfo[no]->GetLastError();
		return 0;
	}
	contSize += tangoInfo[no]->GetTangoInfoSize();
	return 1;
}

int CDicContEdit::SetCmntInfo(unsigned short no, const CCmntInfo &info)
{
	contSize -= tangoInfo[no]->GetTangoInfoSize();
	if (!tangoInfo[no]->SetCmntInfo(info)) {
		error = tangoInfo[no]->GetLastError();
		return 0;
	}
	contSize += tangoInfo[no]->GetTangoInfoSize();
	return 1;
}

int CDicContEdit::DeleteCmntInfo(const tagCMNTPAC *pac, unsigned long hinsi, unsigned short no)
{
	contSize -= tangoInfo[no]->GetTangoInfoSize();
	if (tangoInfo[no]->GetHinsiCtr(1) == 1)
		hinsi = 0;
	if (!tangoInfo[no]->DeleteCmntInfo(pac, hinsi)) {
		error = tangoInfo[no]->GetLastError();
		return 0;
	}
	contSize += tangoInfo[no]->GetTangoInfoSize();
	return 1;
}

int CDicContEdit::AppendCat(unsigned short no, tagTANGO *key, tagTANGO *target, unsigned char *frontMask,
    unsigned char *backMask, int copyMask)
{
	contSize -= tangoInfo[no]->GetTangoInfoSize();
	if (!tangoInfo[no]->AppendCat(key, target, frontMask, backMask, copyMask)) {
		error = tangoInfo[no]->GetLastError();
		return 0;
	}
	contSize += tangoInfo[no]->GetTangoInfoSize();
	return 1;
}

int CDicContEdit::DeleteCat(unsigned short no, tagTANGO *key, tagTANGO *target, unsigned char *frontMask,
    unsigned char *backMask)
{
	contSize -= tangoInfo[no]->GetTangoInfoSize();
	if (!tangoInfo[no]->DeleteCat(key, target, frontMask, backMask)) {
		error = tangoInfo[no]->GetLastError();
		return 0;
	}
	contSize += tangoInfo[no]->GetTangoInfoSize();
	return 1;
}

int CDicContEdit::MergeCat(unsigned short no, const tagCATGET *info, unsigned long kind)
{
	contSize -= tangoInfo[no]->GetTangoInfoSize();
	if (!tangoInfo[no]->MergeCat(info, kind, 0)) {
		error = tangoInfo[no]->GetLastError();
		return 0;
	}
	contSize += tangoInfo[no]->GetTangoInfoSize();
	return 1;
}

int CDicContEdit::SearchWord(tagTANGO *tango, unsigned char *hinsiTbl, unsigned long *kosu, tagHYOKIMODE &mode,
    int &result)
{
	unsigned long hinsiNo;
	unsigned long hinsiCtr;
	unsigned long n;
	unsigned long okuri;
	unsigned long kind;
	unsigned short hyoki[DIC_HYOKI_SIZE];
	int sameHyoki;
	int otherKind;
	unsigned long i;

	*kosu = 0;
	okuri = 0;
	sameHyoki = 0;
	otherKind = 0;
	for (i = 0; i < tangoInfoCtr; i++) {
		/* NOTE: bug: with OKURI_ANY a word is compared in the form of the one before. */
		tangoInfo[i]->GetHyoki(tango->yomi, hyoki, mode, okuri);
		if (dWStrCompare(tango->hyoki, hyoki))
			continue;
		sameHyoki = 1;
		hinsiCtr = tangoInfo[i]->GetHinsiCtr(1);
		if (tango->hinsi == TANGO_HINSI_ALL) {
			for (n = 0; n < hinsiCtr; n++) {
				hinsiNo = tangoInfo[i]->GetHinsiNo(n, 1);
				if (hinsiNo) {
					kind = tangoInfo[i]->GetTangoKind();
					if (kind & tango->kind)
						*(hinsiTbl + hinsiNo - 1) = 1;
					else
						otherKind = 1;
				}
			}
		} else {
			for (n = 0; n < hinsiCtr; n++) {
				hinsiNo = tangoInfo[i]->GetHinsiNo(n, 1);
				if (hinsiNo == tango->hinsi) {
					kind = tangoInfo[i]->GetTangoKind();
					if (kind & tango->kind) {
						*(hinsiTbl + hinsiNo - 1) = 1;
						*kosu = 1;
						result = SEARCHWORD_OK;
						return 1;
					} else {
						result = SEARCHWORD_NO_KIND;
						return 1;
					}
				}
			}
		}
	}
	if (tango->hinsi == TANGO_HINSI_ALL) {
		for (n = 0, hinsiCtr = 0; n < HINSI_KOSU; n++) {
			if (hinsiTbl[n])
				hinsiCtr++;
		}
		if (hinsiCtr) {
			*kosu = hinsiCtr;
			result = SEARCHWORD_OK;
		} else if (otherKind) {
			result = SEARCHWORD_NO_KIND;
		} else if (sameHyoki) {
			result = SEARCHWORD_NO_HINSI;
		} else {
			result = SEARCHWORD_NO_HYOKI;
		}
	} else {
		if (sameHyoki)
			result = SEARCHWORD_NO_HINSI;
		else
			result = SEARCHWORD_NO_HYOKI;
	}
	return 1;
}

/* Whether the word has the mark of the deleted ones in the order. */
int CDicContEdit::IsDeleted(unsigned short no)
{
	unsigned long index;

	if (recordTbl & CONT_LINEUP && lineupInfo) {
		index = lineupInfo->GetIndex(no);
		return lineupInfo->IsDeleted(index);
	}
	return 0;
}

void CDicContEdit::SetVisible(unsigned short no)
{
	contSize -= tangoInfo[no]->GetTangoInfoSize();
	tangoInfo[no]->SetVisible();
	contSize += tangoInfo[no]->GetTangoInfoSize();
}

int CDicContEdit::CheckKohoMax(const unsigned char *yomi)
{
	unsigned long hyokiSize;
	unsigned long i;
	unsigned long yomiSize;

	if (tangoInfoCtr >= CONT_KOHO_MAX)
		return 0;
	hyokiSize = 0;
	for (i = 0; i < tangoInfoCtr; i++)
		hyokiSize += tangoInfo[i]->GetHyokiSize(yomi);
	yomiSize = dStrLength(yomi) * 4;
	if (hyokiSize >= CONT_HYOKI_SIZE_MAX - yomiSize)
		return 0;
	return 1;
}

int CDicContEdit::GetCmntInfo(unsigned short no, CCmntInfo &info)
{
	if (!tangoInfo[no]->GetCmntInfo(info)) {
		error = tangoInfo[no]->GetLastError();
		return 0;
	}
	return 1;
}

/* Also deletes the comments that the user had given to the word. */
void CDicContEdit::SetUndelete(unsigned short no)
{
	if (recordTbl & CONT_LINEUP && lineupInfo) {
		contSize -= tangoInfo[no]->GetTangoInfoSize();
		tangoInfo[no]->DeleteUserCmnt();
		contSize += tangoInfo[no]->GetTangoInfoSize();
		lineupInfo->Undelete(no);
	}
}
