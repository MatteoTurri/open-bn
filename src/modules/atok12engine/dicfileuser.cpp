/*
 * The dictionary of the user: it opens and writes back the tables that only this kind has, and registers and learns
 * words. The words that are registered and learnt take their numbers, the time, from a counter in the header.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicfileuser.h"
#include "convertasciistrtoucs2zen.h"
#include "atokerror.h"
#include "dicresource.h"
#include "memutil.h"
#include "system.h"

/* The buffer of WriteNewFile(). */
#define NEWFILE_USER_BUF_SIZE 0x2000

CDicFileUser::CDicFileUser()
{
	excChanged = 0;
}

CDicFileUser::~CDicFileUser()
{}

int CDicFileUser::DicOpen()
{
	if (file == FILE_CLOSED) {
		if (!CheckDic())
			return 0;
	} else if (opened) {
		return 1;
	} else {
		Close();
		if (!CheckDic())
			return 0;
	}
	if (!Open())
		return 0;
	if (opened)
		return 1;
	if (!cmnHeader.Read(*this, 0, CMNHEADER_SIZE)) {
		error = cmnHeader.GetLastError();
		return 0;
	}
	if (!cmnHeader.IsJsDic() || cmnHeader.GetJSDicID() != 0) {
		error = ATOKERR_NOT_DIC;
		return 0;
	}
	if (cmnHeader.GetVersion() != DIC_FILE_VERSION) {
		error = ATOKERR_BAD_VERSION;
		return 0;
	}
	if (!header.Read(*this, DIC_HEADER_ADDR, DIC_HEADER_SIZE)) {
		error = header.GetLastError();
		return 0;
	}
	if (header.GetDicKind() != DICKIND_USER) {
		error = ATOKERR_WRONG_KIND;
		return 0;
	}
	if (!header.GetDicTable(*this, ichion, DICTABLE_ICHION)) {
		error = header.GetLastError(); /* NOTE: bug: the error is in ichion; the same for the other tables */
		return 0;
	}
	if (!header.GetDicTable(*this, code, DICTABLE_CODE)) {
		error = header.GetLastError();
		return 0;
	}
	if (header.GetDicTableSize(DICTABLE_CATCANCEL)) {
		if (!header.GetDicTable(*this, catCancel, DICTABLE_CATCANCEL)) {
			error = header.GetLastError();
			return 0;
		}
	} else {
		catCancel.Init();
	}
	if (header.GetDicTableSize(DICTABLE_RECCANCEL)) {
		if (!header.GetDicTable(*this, recCancel, DICTABLE_RECCANCEL)) {
			error = header.GetLastError();
			return 0;
		}
	} else {
		recCancel.Init();
	}
	hinOrTbl.SetHinOrLen(header.GetHinOrLen());
	hinOrTbl.SetHinOrKosu(header.GetHinOrKosu());
	if (!header.GetDicTable(*this, hinOrTbl, DICTABLE_HINOR)) {
		error = header.GetLastError();
		return 0;
	}
	blockInfo.SetBlockKosu(header.GetBlockKosu());
	blockInfo.SetBlockNoTop(header.GetBlockNoTop());
	blockInfo.SetDicStartAddr(header.GetDicTableAddr(DICTABLE_BLOCKS));
	if (!header.GetDicTable(*this, blockInfo, DICTABLE_BLOCKINFO)) {
		error = header.GetLastError();
		return 0;
	}
	opened = 1;
	record.Init();
	block.InitBlock(BLOCK_NONE);
	return 1;
}

int CDicFileUser::DicClose()
{
	int newTable;

	/* A table of these has its size in the header only after it was written for the first time. */
	newTable = 0;
	if (catCancel.IsChanged()) {
		if (header.GetDicTableSize(DICTABLE_CATCANCEL) == 0) {
			header.SetDicTableSize(DICTABLE_CATCANCEL, DIC_CATCANCEL_SIZE);
			newTable = 1;
		}
		if (!header.SetDicTable(*this, catCancel, DICTABLE_CATCANCEL)) {
			error = header.GetLastError(); /* NOTE: bug: the error is in catCancel, below in recCancel */
			return 0;
		}
	}
	if (recCancel.IsChanged()) {
		if (header.GetDicTableSize(DICTABLE_RECCANCEL) == 0) {
			header.SetDicTableSize(DICTABLE_RECCANCEL, DIC_RECCANCEL_SIZE);
			newTable = 1;
		}
		if (!header.SetDicTable(*this, recCancel, DICTABLE_RECCANCEL)) {
			error = header.GetLastError();
			return 0;
		}
	}
	if (excChanged) {
		if (header.GetDicTableSize(DICTABLE_EXC) == 0) {
			header.SetDicTableSize(DICTABLE_EXC, DIC_EXC_SIZE);
			newTable = 1; /* redundant as written */
		}
		if (!Seek(header.GetDicTableAddr(DICTABLE_EXC)))
			return 0;
		if (!Write(exc, header.GetDicTableSize(DICTABLE_EXC)))
			return 0;
		excChanged = 0;
		newTable = 1;
	}
	if (newTable) {
		if (!header.SetDicTable(*this, header, DICTABLE_HEADER))
			return 0;
	}
	return Close();
}

/* If the file does not have the table, or is not a dictionary, it gives zeros: nothing was refused. */
unsigned char *CDicFileUser::GetExcCancel()
{
	if (file == FILE_CLOSED) {
		if (!CheckDic())
			return 0;
	} else {
		return 0;
	}
	if (!SetOpenMode(FILE_READ))
		return 0;
	if (!Open())
		return 0;
	if (!cmnHeader.Read(*this, 0, CMNHEADER_SIZE))
		goto none;
	if (!cmnHeader.IsJsDic() || cmnHeader.GetJSDicID() != 0)
		goto none;
	if (cmnHeader.GetVersion() != DIC_FILE_VERSION)
		goto none;
	if (!header.Read(*this, DIC_HEADER_ADDR, DIC_HEADER_SIZE))
		goto none;
	if (header.GetDicTableSize(DICTABLE_EXC) == 0) {
		goto none;
	} else {
		if (!Seek(header.GetDicTableAddr(DICTABLE_EXC)))
			goto none;
		if (!Read(exc, header.GetDicTableSize(DICTABLE_EXC)))
			goto none;
		Close();
		return exc;
	}

none:
	Close();
	dZeroMemory(exc, DICFILE_EXC_SIZE);
	return exc;
}

int CDicFileUser::GetCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind)
{
	return catCancel.SearchCatLrn(key, hyoki, kind, 0);
}

int CDicFileUser::ReviveCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind)
{
	return catCancel.ReviveCatLrn(key, hyoki, kind);
}

int CDicFileUser::SetCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind)
{
	return catCancel.SetCatLrn(key, hyoki, kind);
}

int CDicFileUser::SetCatCancelAll(const unsigned short *key, const unsigned short *hyoki)
{
	return catCancel.SetCatLrnAll(key, hyoki);
}

int CDicFileUser::GetRecCancel(tagRECOUT *rec)
{
	return recCancel.SearchRecOut(rec);
}

/* write: 0 if the dictionary does not learn: the table counts as not changed, so DicClose() does not write it. */
int CDicFileUser::SetRecCancel(const tagRECOUT *rec, unsigned long write)
{
	recCancel.SetRecOut(rec);
	if (!write)
		recCancel.ClearChgFlag();
	return 1;
}

int CDicFileUser::ReviveRecCancel(tagRECOUT *rec)
{
	return recCancel.SearchRecOutRevive(rec);
}

int CDicFileUser::GetKakari(tagDICGET *get, unsigned short no)
{
	if (!GetCont(get->yomi, get->found, 0))
		return 0;
	if (!get->found)
		return 1;
	if (!record.GetKakari(get, no)) {
		error = record.GetLastError();
		return 0;
	}
	return 1;
}

int CDicFileUser::AppendWord(const unsigned char *yomi, CTangoInfoEdit &tango, tagHYOKIMODE &mode, unsigned long flags)
{
	int found;
	unsigned long time;

	if (!CheckKey(yomi, error))
		return 0;
	found = SearchKey(yomi, 1);
	if (found == -1)
		return 0;
	if (!(flags & DICFILE_KEEP_TIME)) {
		time = header.GetTimeInfo();
		tango.SetTimeInfo(time + 1);
		header.SetTimeInfo(time + 1);
		record.SetTangokan(flags);
	} else {
		record.SetTangokan(flags);
	}
	/* An equal word is replaced, and comes back if it was deleted; a new one is the first to be offered. */
	if (found) {
		unsigned short no = 0;
		if (record.IsSameTangoExist(yomi, tango, mode, no, 1) != -1) {
			if (!record.SetTangoInfo(tango, no)) {
				error = record.GetLastError();
				return 0;
			}
			if (record.IsDeleted(no))
				record.SetUndelete(no);
		} else {
			no = record.GetTangoInfoCtr();
			if (no >= CONT_TANGO_MAX) {
				error = ATOKERR_RECORD_FULL;
				return 0;
			}
			if (!record.SetTangoInfo(tango)) {
				error = record.GetLastError();
				return 0;
			}
			if (!record.SetLineupInfo(no, 0)) {
				error = record.GetLastError();
				return 0;
			}
		}
	} else if (!found) { /* redundant as written */
		if (!record.SetTangoInfo(tango)) {
			error = record.GetLastError();
			return 0;
		}
		if (!record.SetLineupInfo(0, 0)) {
			error = record.GetLastError();
			return 0;
		}
	}
	if (!WriteRecord(yomi))
		return 0;
	return 1;
}

/* A word that is there already is an error, unless it is hidden, learnt or deleted. limit is not used. */
int CDicFileUser::AppendWord(const tagTANGO *tango, tagHYOKIMODE &mode, const tagKGRINF *kugiri, int limit)
{
	int found;

	if (!CheckKey(tango->yomi, error))
		return 0;
	if (!CheckWord(tango->hyoki, error))
		return 0;
	found = SearchKey(tango->yomi, 1);
	if (found == -1)
		return 0;

	CTangoInfoEdit info;
	unsigned short no;
	unsigned long time;

	if (!info.SetTangoInfo(tango)) {
		error = info.GetLastError();
		return 0;
	}
	if (kugiri && kugiri->yomiLen2)
		info.SetKugiriInfo(kugiri);
	if (found) {
		no = 0;
		if (record.IsSameTangoExist(tango, mode, no, 0)) {
			if (record.IsInvisible(no)) {
				record.SetVisible(no);
				record.ChgTangoKind(no, tango->kind);
				time = header.GetTimeInfo();
				record.SetTimeInfo(no, time + 1);
				header.SetTimeInfo(time + 1);
			} else if (record.IsLrnTango(no)) {
				if (record.GetHinsiCtr(no, 0) > 1) {
					/* Only this part of speech becomes a word of the user. */
					record.SetDelHinsi(no, tango->hinsi);
					no = record.GetTangoInfoCtr();
					if (no >= CONT_TANGO_MAX) {
						error = ATOKERR_RECORD_FULL;
						return 0;
					}
					time = header.GetTimeInfo();
					info.SetTimeInfo(time + 1);
					header.SetTimeInfo(time + 1);
					if (!record.SetTangoInfo(info)) {
						error = record.GetLastError();
						return 0;
					}
					if (!record.SetLineupInfo(no, 0)) {
						error = record.GetLastError();
						return 0;
					}
				} else {
					record.SetLrnToAppend(no, TANGOKIND_USER);
					time = header.GetTimeInfo();
					record.SetTimeInfo(no, time + 1);
					header.SetTimeInfo(time + 1);
				}
			} else if (record.IsDeleted(no)) {
				record.SetUndelete(no);
			} else {
				error = ATOKERR_WORD_EXISTS;
				return 0;
			}
		} else {
			no = record.GetTangoInfoCtr();
			if (no >= CONT_TANGO_MAX) {
				error = ATOKERR_RECORD_FULL;
				return 0;
			}
			time = header.GetTimeInfo();
			info.SetTimeInfo(time + 1);
			header.SetTimeInfo(time + 1);
			if (!record.SetTangoInfo(info)) {
				error = record.GetLastError();
				return 0;
			}
			if (!record.SetLineupInfo(no, 0)) {
				error = record.GetLastError();
				return 0;
			}
		}
	} else if (!found) { /* redundant as written */
		time = header.GetTimeInfo();
		info.SetTimeInfo(time + 1);
		header.SetTimeInfo(time + 1);
		if (!record.SetTangoInfo(info)) {
			error = record.GetLastError();
			return 0;
		}
		if (!record.SetLineupInfo(0, 0)) {
			error = record.GetLastError();
			return 0;
		}
	}
	if (!WriteRecord(tango->yomi))
		return 0;
	return 1;
}

int CDicFileUser::DeleteWord(const tagTANGO *tango, tagHYOKIMODE &mode)
{
	int found;

	found = SearchKey(tango->yomi, 1);
	if (found != 1) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	if (!record.DeleteTango(tango, mode)) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	if (!WriteRecord(tango->yomi))
		return 0;
	return 1;
}

void CDicFileUser::ChgTimeInfo(unsigned short no)
{
	unsigned long time;

	time = header.GetTimeInfo();
	record.SetTimeInfo(no, time + 1);
	header.SetTimeInfo(time + 1);
}

/* time: gets the new time of the dictionary. */
void CDicFileUser::IncTimeInfo(unsigned long &time)
{
	time = header.GetTimeInfo() + 1;
	header.SetTimeInfo(time);
}

/* Both forms return 1 also if the dictionary does not have the reading. */
int CDicFileUser::LrnKakari(const tagDICGET *get, unsigned short no)
{
	int found;

	if (!GetCont(get->yomi, found, 1))
		return 0;
	if (!found)
		return 1;
	if (!record.LrnKakari(get, no)) {
		error = record.GetLastError();
		return 0;
	}
	if (!WriteRecord(get->yomi))
		return 0;
	return 1;
}

int CDicFileUser::LrnKakari(const tagTANGO *tango)
{
	int found;

	if (!GetCont(tango->yomi, found, 1))
		return 0;
	if (!found)
		return 1;
	if (!record.LrnKakari(tango)) {
		error = record.GetLastError();
		return 0;
	}
	if (!WriteRecord(tango->yomi))
		return 0;
	return 1;
}

/* The blocks are empty, and their indexes are those of the resource. It always returns 1, as in the base class. */
int CDicFileUser::WriteNewFile(const unsigned char *title)
{
	unsigned char buf[NEWFILE_USER_BUF_SIZE];

	dZeroMemory(buf, sizeof(buf));

	CDicResource resource;
	_SYSTEMTIME time;
	unsigned char comment[CMNHEADER_COMMENT_SIZE];
	unsigned long tableSize;
	unsigned long i;
	unsigned long addr;
	unsigned long kosu;

	/* The common header, and zeros up to the header of the dictionary. */
	cmnHeader.SetData(resource.GetCmnHeader());
	cmnHeader.SetJSDicID(0);
	cmnHeader.SetVersion(DIC_FILE_VERSION);
	cmnHeader.SetLotNo(1);
	dGetSystemTime(&time);
	cmnHeader.SetDate(time.year, time.month, time.day);
	dZeroMemory(comment, CMNHEADER_COMMENT_SIZE);
	dStrCopyN(comment, title, CMNHEADER_COMMENT_SIZE);
	cmnHeader.SetComment(comment);
	cmnHeader.Write(*this, 0, CMNHEADER_SIZE);
	dZeroMemory(buf, DIC_HEADER_ADDR - CMNHEADER_SIZE);
	Write(buf, DIC_HEADER_ADDR - CMNHEADER_SIZE);

	/* The header: the size and the place of each table; the three of the user have no size yet. */
	blockInfo.SetBlockInfo(resource.GetIndexData());
	tableSize = (blockInfo.GetBlockKosu() + 1) * DIC_BLOCKINFO_SIZE;
	if (tableSize % DICHEADER_TABLE_STEP)
		tableSize = (tableSize / DICHEADER_TABLE_STEP + 1) * DICHEADER_TABLE_STEP;
	header.Init();
	header.SetDicTableCtr(DICTABLE_BLOCKS + 1);
	header.SetHinOrKosu(0);
	header.SetBlockKosu(blockInfo.GetBlockKosu());
	header.SetBlockNoTop(blockInfo.GetBlockNoTop());
	header.SetBcSizeMax(blockInfo.GetBcSizeMax());
	header.SetBtLinkSizeMax(blockInfo.GetBtLinkSizeMax());
	header.SetTailSizeMax(blockInfo.GetTailSizeMax());
	header.SetDicKind(DICKIND_USER);
	header.SetDicTableAddr(DICTABLE_HEADER, DIC_HEADER_ADDR);
	header.SetDicTableSize(DICTABLE_HEADER, DIC_HEADER_SIZE);
	header.SetDicTableAddr(DICTABLE_ICHION, DIC_ICHION_ADDR);
	header.SetDicTableSize(DICTABLE_ICHION, DIC_ICHION_SIZE);
	header.SetDicTableAddr(DICTABLE_CODE, DIC_CODE_ADDR);
	header.SetDicTableSize(DICTABLE_CODE, DIC_CODE_AREA);
	header.SetDicTableAddr(DICTABLE_CATCANCEL, DIC_CATCANCEL_ADDR);
	header.SetDicTableSize(DICTABLE_CATCANCEL, 0);
	header.SetDicTableAddr(DICTABLE_RECCANCEL, DIC_RECCANCEL_ADDR);
	header.SetDicTableSize(DICTABLE_RECCANCEL, 0);
	header.SetDicTableAddr(DICTABLE_EXC, DIC_EXC_ADDR);
	header.SetDicTableSize(DICTABLE_EXC, 0);
	header.SetDicTableAddr(DICTABLE_HINOR, DIC_HINOR_ADDR);
	header.SetDicTableSize(DICTABLE_HINOR, DIC_HINOR_SIZE);
	header.SetDicTableAddr(DICTABLE_BLOCKINFO, DIC_HINOR_ADDR + DIC_HINOR_SIZE);
	header.SetDicTableSize(DICTABLE_BLOCKINFO, tableSize);
	header.SetDicTableAddr(DICTABLE_BLOCKS, DIC_HINOR_ADDR + DIC_HINOR_SIZE + tableSize);
	addr = header.GetDicTableAddr(DICTABLE_BLOCKS);
	for (i = 0; i < blockInfo.GetBlockKosu() + 1; i++) {
		blockInfo.SetBlockAddress(i, addr);
		addr += BLOCKINFO_UNIT;
	}
	header.WriteAll(*this, DIC_HEADER_ADDR, DIC_HEADER_SIZE);

	/* No reading of one character: no information and no part of speech. */
	dZeroMemory(buf, DICICHION_KOSU);
	dFillMemory(buf + DICICHION_KOSU, DIC_ICHION_SIZE - DICICHION_KOSU, 0xFF);
	Write(buf, DIC_ICHION_SIZE);
	Write(resource.GetCodeData(), DIC_CODE_AREA);
	dZeroMemory(buf, DIC_CATCANCEL_SIZE + DIC_RECCANCEL_SIZE + DIC_EXC_SIZE);
	Write(buf, DIC_CATCANCEL_SIZE + DIC_RECCANCEL_SIZE + DIC_EXC_SIZE);
	dZeroMemory(buf, DIC_HINOR_SIZE);
	Write(buf, DIC_HINOR_SIZE);
	blockInfo.Write(*this, header.GetDicTableAddr(DICTABLE_BLOCKINFO), header.GetDicTableSize(DICTABLE_BLOCKINFO));

	/* The blocks: each is an empty trie, as CDicBc::Init() makes it. */
	Seek(header.GetDicTableAddr(DICTABLE_BLOCKS));
	kosu = blockInfo.GetBlockKosu();
	dZeroMemory(buf, BLOCKINFO_UNIT);
	buf[1] = 2;
	buf[3] = 1;
	buf[5] = 1;
	for (i = 0; i < kosu; i++)
		Write(buf, BLOCKINFO_UNIT);
	return 1;
}
