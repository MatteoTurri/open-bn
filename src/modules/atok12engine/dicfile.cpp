/*
 * A dictionary file: how it is recognized and opened, how its words are looked for, changed and listed, and how it
 * grows: a full block is divided, and the first blocks make room for the tables.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicfile.h"
#include "convertasciistrtoucs2zen.h"
#include "tmpauto.h"
#include "atokdicexcept.h"
#include "atokerror.h"
#include "dicresource.h"
#include "hyokimode.h"
#include "listtango.h"
#include "memutil.h"
#include "pronoun.h"
#include "srchpac.h"
#include "system.h"

/* The part of a file that shows its version. */
const int DICFILE_HEAD_SIZE = 0x40;
/* What the files have in their headers. */
const char DICFILE_ID_DIC[] = "DIC";
const char DICFILE_ID_DICPLUS[] = "DICPLS1";
const char DICFILE_ID_ATOK7R[] = "ATOK7R";
const char DICFILE_ID_ATOK10S[] = "ATOK10S";
const char DICFILE_ID_ATOK10U[] = "ATOK10U";
/* The place of the version and of the second name. */
const int DICFILE_VERSION_POS = 0x12;
const int DICFILE_DETAIL_POS = 8;
/* The two oldest versions have fewer blocks than this. */
const int DICFILE_ATOK5_MAX = 640;
const int DICFILE_ATOK3_MAX = 1920;

/* The formats before DIC_FILE_VERSION. */
#define FORMAT_ATOK3 0
#define FORMAT_ATOK5 4
#define FORMAT_ATOK7 1
#define FORMAT_ATOK8 4
#define FORMAT_ATOK10 6

/* The sizes over which ExtendBlock() divides a block. */
#define EXTEND_TAIL_SIZE 0x2800
#define EXTEND_BTLINK_SIZE 0x1400

/* The first character of the readings, for the index of the only block of a new file. */
#define FIRST_INDEX '!'

/* The buffer of WriteNewFile(). */
#define NEWFILE_BUF_SIZE 0x400

CDicFile::CDicFile()
{
	opened = 0;
	listTango = 0;
}

CDicFile::~CDicFile()
{
	if (listTango) {
		listTango->Init();
		delete listTango;
	}
}

/* Forgets the tables, the record and the list of the last search; the file is not closed. */
int CDicFile::Init()
{
	opened = 0;
	if (!cmnHeader.Init())
		return 0;
	if (!header.Init())
		return 0;
	if (!ichion.Init())
		return 0;
	if (!code.Init())
		return 0;
	if (!hinOrTbl.Init())
		return 0;
	if (!blockInfo.Init())
		return 0;
	if (!record.Init())
		return 0;
	if (!block.InitBlock(BLOCK_NONE))
		return 0;
	if (listTango) {
		listTango->Init();
		delete listTango;
		listTango = 0;
	}
	return 1;
}

int CDicFile::DicOpen()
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
	if (header.GetDicKind() != DICKIND_SYSTEM) {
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

int CDicFile::DicClose()
{
	return Close();
}

int CDicFile::DicCloseLite()
{
	return Close();
}

int CDicFile::GetCatProNoun(tagPRONOUN *pronoun)
{
	if (!SetOpenMode(FILE_READ))
		return 0;
	if (!DicOpen())
		return 0;
	pronoun->nameSei = header.GetMANameSei();
	pronoun->nameMei = header.GetMANameMei();
	pronoun->nameEtc = header.GetMANameEtc();
	pronoun->place = header.GetMAPlace();
	pronoun->system = header.GetMASystem();
	pronoun->goods = header.GetMAGoods();
	pronoun->humanAll = header.GetMAHumanAll();
	return 1;
}

/* The file is left open. */
int CDicFile::GetDicTitle(unsigned char *title)
{
	if (file == FILE_CLOSED) {
		if (!SetOpenMode(FILE_READ))
			return 0;
		if (!Open())
			return 0;
		if (!cmnHeader.Read(*this, 0, CMNHEADER_SIZE))
			return 0;
	}
	dStrCopy(title, cmnHeader.GetComment());
	return 1;
}

int CDicFile::CheckDic()
{
	tagFILEINFO old;

	if (info.valid) {
		/* old: what the last call had read; info: what the file is now. */
		if (!GetFileInfo(&old))
			return 0;
		if (!old.valid /* redundant as written */ || old.attr != info.attr || old.time_high != info.time_high
		    || old.time_low != info.time_low || old.size_high != info.size_high
		    || old.size_low != info.size_low)
			opened = 0;
	} else {
		if (!GetFileInfo(0))
			return 0;
		opened = 0;
	}
	return 1;
}

/* Recognizes the files of the older versions too; for them kind is set only for ATOK 10. */
int CDicFile::CheckAtokDic(int *version, unsigned long *kind)
{
	unsigned long len;
	unsigned char buf[DICFILE_HEAD_SIZE];
	unsigned long format;
	unsigned long kosu;
	unsigned char headerBuf[DICHEADER_SIZE];

	if (!Open())
		return 0;
	len = GetLength();
	if (!len) {
		Close();
		return 0;
	}
	if (!SeekToBegin()) {
		Close();
		return 0;
	}
	if (len > DICFILE_HEAD_SIZE)
		len = DICFILE_HEAD_SIZE;
	if (!Read(buf, len)) {
		Close();
		return 0;
	}
	*version = 0;
	if (dStrCompare(buf, (const unsigned char *)DICFILE_ID_DIC) == 0) {
		format = buf[DICFILE_VERSION_POS] * 0x100 + buf[DICFILE_VERSION_POS + 1];
		if (format == FORMAT_ATOK7) {
			if (dStrCompare(buf + DICFILE_DETAIL_POS, (const unsigned char *)DICFILE_ID_ATOK7R) == 0)
				*version = ATOKVER_7R;
			else
				*version = ATOKVER_7;
		} else if (format == FORMAT_ATOK8) {
			*version = ATOKVER_8;
		} else if (format == FORMAT_ATOK10) {
			*version = ATOKVER_10;
			if (dStrCompare(buf + DICFILE_DETAIL_POS, (const unsigned char *)DICFILE_ID_ATOK10S) == 0) {
				*kind = DICKIND_SYSTEM;
			} else if (dStrCompare(buf + DICFILE_DETAIL_POS, (const unsigned char *)DICFILE_ID_ATOK10U)
			    == 0) {
				*kind = DICKIND_USER;
			} else {
				error = ATOKERR_NOT_DIC;
				return 0; /* the file stays open, as after the two errors below */
			}
		} else if (format == DIC_FILE_VERSION) {
			*version = ATOKVER_12;
			if (!Seek(DIC_HEADER_ADDR))
				return 0;
			if (!Read(headerBuf, DICHEADER_SIZE))
				return 0;
			header.SetData(headerBuf);
			*kind = header.GetDicKind();
		}
	} else if (dStrCompare(buf, (const unsigned char *)DICFILE_ID_DICPLUS) == 0) {
		format = buf[DICFILE_VERSION_POS] * 0x100 + buf[DICFILE_VERSION_POS];
		if (format == FORMAT_ATOK7) /* NOTE: bug: never, the same byte is taken twice: the file is refused */
			*version = ATOKVER_DICPLUS;
	} else {
		/* The oldest versions have no name, only the number of the blocks and the format, encoded. */
		MemoryRight(buf);
		format = buf[3] * 0x100 + buf[2];
		kosu = buf[1] * 0x100 + buf[0];
		if (format == FORMAT_ATOK5 && kosu < DICFILE_ATOK5_MAX && kosu)
			*version = ATOKVER_5;
		else if (format == FORMAT_ATOK3 && kosu < DICFILE_ATOK3_MAX && kosu)
			*version = ATOKVER_3;
	}
	if (!Close())
		return 0;
	if (!*version) {
		error = ATOKERR_NOT_DIC;
		return 0;
	}
	return 1;
}

int CDicFile::GetHinsi(const unsigned char *yomi, unsigned char *hinOr, unsigned long &tangokan, int &result)
{
	unsigned short no;

	if (record.IsSameKey(yomi) && record.IsBtLinkExist())
		goto found;
	record.Init();
	record.SetKey(yomi);
	/* The readings of one character have a table of their own: if this one is there, no block is read. */
	if (dStrLength(yomi) == 1) {
		no = ichion.GetHinOrIchion(yomi[0]);
		if (no != DICICHION_NO_HINOR) {
			record.SetHinOrNo(no);
			record.SetAppInfo(ichion.GetAppInfo(yomi[0]));
			goto found;
		}
	}
	if (!ReadBlock(yomi, 0)) {
		if (error == ATOKERR_KEY_BAD_START) {
			result = 0;
			return 1;
		}
		return 0;
	}
	if (!block.Search(*this, record, code, result, 0)) {
		error = block.GetLastError();
		return 0;
	}
	/* The readings that begin with this one may all be in the next block. */
	if (result == 0 && CompareNextIndex(yomi, block.GetBlockNo() + 1)) {
		result = 2;
		return 1;
	}
	if (result != 1)
		return 1;

found:
	no = record.GetHinOrNo();
	if (!hinOrTbl.GetHinOr(no, hinOr)) {
		error = hinOrTbl.GetLastError();
		return 0;
	}
	tangokan = record.GetTangokan();
	result = 1;
	return 1;
}

int CDicFile::GetCont(const unsigned char *yomi, int &result, int loadTail)
{
	if (record.IsSameKey(yomi) && !loadTail && record.IsBtLinkExist())
		goto found;
	record.Init();
	record.SetKey(yomi);
	if (!ReadBlock(yomi, loadTail)) {
		if (error == ATOKERR_KEY_BAD_START) {
			result = 0;
			return 1;
		}
		return 0;
	}
	if (!block.Search(*this, record, code, result, loadTail)) {
		error = block.GetLastError();
		return 0;
	}
	if (result != 1) {
		result = 0;
		return 1;
	}

found:
	if (!block.GetCont(*this, record)) {
		error = block.GetLastError();
		return 0;
	}
	result = 1;
	return 1;
}

int CDicFile::SearchKey(const unsigned char *yomi, int loadTail)
{
	int result;

	if (record.IsSameKey(yomi) && record.IsBtLinkExist()) {
		if (loadTail && !block.IsTailLoaded()) {
			/* Only the block: the words of the record are not read again. */
			if (!ReadBlock(yomi, 1))
				return -1;
		}
		return 1;
	}
	record.Init();
	record.SetKey(yomi);
	if (!ReadBlock(yomi, loadTail))
		return -1;
	result = 0;
	if (!block.Search(*this, record, code, result, loadTail)) {
		error = block.GetLastError();
		return -1;
	}
	if (result != 1)
		return 0;
	return 1;
}

int CDicFile::ReadBlock(const unsigned char *yomi, int loadTail)
{
	unsigned long no;
	tagBLOCKTBL tbl;

	if (!blockInfo.GetBlockInfo(yomi, &tbl, &no)) {
		error = blockInfo.GetLastError();
		return 0;
	}
	if (!block.Load(*this, tbl, no, loadTail)) {
		error = block.GetLastError();
		return 0;
	}
	return 1;
}

int CDicFile::ReadBlock(CDicBlock &dst, unsigned long no, int loadTail)
{
	tagBLOCKTBL tbl;

	if (!blockInfo.GetBlockInfo(no, &tbl)) {
		error = blockInfo.GetLastError();
		return 0;
	}
	if (!dst.Load(*this, tbl, no, loadTail)) {
		error = block.GetLastError(); /* NOTE: bug: the error is in dst, that can be another block */
		return 0;
	}
	return 1;
}

int CDicFile::CompareNextIndex(const unsigned char *yomi, unsigned long no)
{
	unsigned char index[DIC_BLOCKINDEX_SIZE + 1];

	blockInfo.GetBlockIndex(no, index);
	if (dStrCompareInc(yomi, index) < 0)
		return 0;
	return 1;
}

int CDicFile::SearchWord(tagTANGO *tango, unsigned char *hinsiTbl, unsigned long *kosu, tagHYOKIMODE &mode, int &result)
{
	record.Init();
	if (!record.SetKey(tango->yomi)) {
		error = record.GetLastError();
		return 0;
	}
	if (!ReadBlock(tango->yomi, 1))
		return 0;
	result = 0;
	if (!block.Search(*this, record, code, result, 1)) {
		error = block.GetLastError();
		return -1; /* NOTE: bug: not 0: the callers take it for a word that is there */
	}
	if (result != 1) {
		result = SEARCHWORD_NO_YOMI;
		return 1;
	}
	return record.SearchWord(tango, hinsiTbl, kosu, mode, result);
}

int CDicFile::AppendWord(const tagTANGO *tango, tagHYOKIMODE &mode, const tagKGRINF *kugiri, int limit)
{
	int found;

	if (!CheckKey(tango->yomi, error))
		return 0;
	if (!CheckWord(tango->hyoki, error))
		return 0;
	found = SearchKey(tango->yomi, 1);
	if (found == -1)
		return 0;

	CTangoInfoEdit tangoInfo;

	if (!tangoInfo.SetTangoInfo(tango)) {
		error = tangoInfo.GetLastError();
		return 0;
	}
	if (kugiri && kugiri->yomiLen2)
		tangoInfo.SetKugiriInfo(kugiri);
	if (found) {
		unsigned short no = 0;
		if (record.IsSameTangoExist(tango, mode, no, 0)) {
			if (record.IsInvisible(no)) {
				/* A word that is there but is not proposed: now it is, with the new kind. */
				record.SetVisible(no);
				record.ChgTangoKind(no, tango->kind);
			} else {
				error = ATOKERR_WORD_EXISTS;
				return 0;
			}
		} else {
			if (limit && !record.CheckKohoMax(tango->yomi)) {
				error = ATOKERR_RECORD_FULL;
				return 0;
			}
			if (record.GetTangoInfoCtr() >= CONT_TANGO_MAX) {
				error = ATOKERR_RECORD_FULL;
				return 0;
			}
			if (!record.SetTangoInfo(tangoInfo)) {
				error = record.GetLastError();
				return 0;
			}
		}
	} else if (!found) { /* redundant as written */
		if (!record.SetTangoInfo(tangoInfo)) {
			error = record.GetLastError();
			return 0;
		}
	}
	if (!WriteRecord(tango->yomi))
		return 0;
	return 1;
}

int CDicFile::AppendWordEnd(const unsigned char *yomi)
{
	unsigned long space;
	tagBLOCKTBL tbl;
	unsigned long no;

	/* The sets of parts of speech may need the place of the first blocks. */
	if (header.CheckTopBlockMove(hinOrTbl.GetHinOrKosu() * hinOrTbl.GetHinOrLen(), DICTABLE_HINOR)) {
		if (!MoveTopBlocks())
			return 0;
	}
	space = GetDiskSpace();
	if (!blockInfo.ManageMemory(block, space)) {
		error = ATOKERR_DISK_FULL;
		return 0;
	}
	no = block.GetBlockNo();
	blockInfo.GetBlockInfo(no, &tbl);
	if (!block.Save(*this, tbl, 1))
		return 0;
	header.SetUpdateFlag(1);
	header.SetBlockNoTop(blockInfo.GetBlockNoTop());
	if (!header.SetDicTable(*this, header, DICTABLE_HEADER))
		return 0;
	/* The table of the readings of one character. */
	if (dStrLength(yomi) == 1) {
		ichion.ChangeIchion(yomi[0], record.GetHinOrNo());
		ichion.ChangeAppInfo(yomi[0], record.GetAppInfo());
	}
	if (!header.SetDicTable(*this, ichion, DICTABLE_ICHION))
		return 0;
	if (!header.SetDicTable(*this, hinOrTbl, DICTABLE_HINOR))
		return 0;
	if (!header.SetDicTable(*this, blockInfo, DICTABLE_BLOCKINFO))
		return 0;
	return 1;
}

/* The error is ATOKERR_WORD_NOT_FOUND also if the file cannot be read; so it is for the comments. */
int CDicFile::DeleteWord(const tagTANGO *tango, tagHYOKIMODE &mode)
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

/* If the reading changes too, the new word is added, gets the comments of the old one, and that is deleted. */
int CDicFile::ChangeWord(const tagTANGO *from, const tagTANGO *to, tagHYOKIMODE &mode)
{
	int found;

	if (dStrCompare(from->yomi, to->yomi)) {
		if (!AppendWord(to, mode, 0, 0))
			return 0;
		found = 0;
		unsigned short no = 0;
		if (!GetCont(from->yomi, found, 1))
			return 0;
		if (record.IsUserCmntExist(from, no, mode)) {
			CCmntInfo cmnt;
			if (record.GetCmntInfo(no, cmnt)) {
				if (!GetCont(to->yomi, found, 1))
					return 0;
				cmnt.CheckAndDeleteCmntInfo(from->hinsi);
				if (!record.SetCmntInfo(to, mode, cmnt)) {
					error = record.GetLastError();
					return 0;
				}
				if (!WriteRecord(from->yomi)) /* NOTE: bug: the record in memory is that of to->yomi */
					return 0;
			}
		}
		if (!DeleteWord(from, mode))
			return 0;
		return 1;
	} else {
		found = SearchKey(from->yomi, 1);
		if (found != 1) {
			error = ATOKERR_WORD_NOT_FOUND;
			return 0;
		}
		unsigned long time = 0;
		if (header.GetDicKind()) {
			/* Only the dictionary of the user counts the time; here it goes up by two. */
			time = header.GetTimeInfo() + 1;
			header.SetTimeInfo(time + 1);
		}
		if (!record.ChangeTango(from, to, mode, time)) {
			error = record.GetLastError();
			return 0;
		}
		if (!WriteRecord(to->yomi))
			return 0;
		return 1;
	}
}

int CDicFile::WriteRecord(const unsigned char *yomi)
{
	int full = 0; /* 1: the block has no room */
	unsigned char hinOr[HINSI_ANL_SIZE];
	unsigned long no;

	if (!record.GetHinSowa(hinOr)) {
		error = 0;
		return 0;
	}
	if (!hinOrTbl.AddHinOr(&no, hinOr))
		return 0; /* NOTE: bug: error is not set */
	record.SetHinOrNo(no);
	header.SetHinOrKosu(hinOrTbl.GetHinOrKosu());
	do {
		if (!block.AppendRecord(record, code, full)) {
			if (full == 1) {
				/* If the file can have no more blocks, an empty one is deleted first. */
				do {
					if (!DivideBlock(blockInfo.GetBlockNo(yomi))) {
						if (error == ATOKERR_BLOCK_FULL
						    && blockInfo.GetBlockKosu() == header.GetBlockKosuLimit()) {
							/* As the number of a block, 1 does not change. */
							if (!blockInfo.DeleteNoUseBlock((unsigned long *)&full)) {
								error = ATOKERR_BLOCK_FULL; /* redundant as written */
								return 0;
							}
							header.SetBlockKosu(blockInfo.GetBlockKosu());
							header.SetBlockNoTop(blockInfo.GetBlockNoTop());
						} else {
							return 0;
						}
					} else {
						break;
					}
				} while (1);
				if (!ReadBlock(yomi, 1))
					return 0;
				continue;
			}
			error = block.GetLastError();
			return 0;
		}
		break;
	} while (1);
	return AppendWordEnd(yomi);
}

/* The block keeps the first half of its records; the others go in a new block, that comes after it. */
int CDicFile::DivideBlock(unsigned long no)
{
	unsigned long size;
	unsigned char yomi[DIC_YOMI_MAX + 1]; /* first the index of the block, then each reading */
	unsigned char last[DIC_YOMI_MAX + 1];
	unsigned char first[DIC_YOMI_MAX + 1];

	if (header.GetBlockKosu() + 1 > header.GetBlockKosuLimit()) {
		error = ATOKERR_BLOCK_FULL;
		return 0;
	}
	if (!ReadBlock(block, no, 1))
		return 0;
	size = block.GetBcSize() + block.GetBtLinkSize() + block.GetTailSize();
	if (size >= GetDiskSpace()) {
		error = ATOKERR_DISK_FULL;
		return 0;
	}

	CDicBlock front;
	CDicBlock back;
	CDicRecord rec;
	unsigned long kosu;
	unsigned long tailSize;
	unsigned long i;
	unsigned long frontKosu; /* unused, but part of the layout */
	unsigned long contSize;
	tagBLOCKTBL tbl;

	front.InitBlock(no);
	back.InitBlock(no + 1);
	kosu = block.GetBtLinkSize() / header.GetBtLinkLen();
	tailSize = block.GetTailSize();
	dZeroMemory(yomi, sizeof(yomi));
	dZeroMemory(first, sizeof(first));
	dZeroMemory(last, sizeof(last));
	dCopyMemory(yomi, blockInfo.GetBlockIndex(no), DIC_BLOCKINDEX_SIZE);
	dCopyMemory(last, yomi, DIC_BLOCKINDEX_SIZE);
	frontKosu = 0; /* redundant as written */
	contSize = 0;
	for (i = 0; i < kosu; i++) {
		if (!SearchBlock(yomi, rec, i == 0)) {
			error = ATOKERR_BLOCK_FULL;
			return 0;
		}
		contSize += rec.GetContSize();
		/* After half of the contents or of the records, the first reading with another index goes in back. */
		if (contSize > tailSize / 2 && dStrCompareN(last, yomi, DIC_BLOCKINDEX_SIZE)) {
			dStrCopy(first, yomi);
			break;
		}
		if (i >= kosu / 2 && dStrCompareN(last, yomi, DIC_BLOCKINDEX_SIZE)) {
			dStrCopy(first, yomi);
			break;
		}
		if (!front.AppendRecord(rec, code)) {
			error = ATOKERR_BLOCK_FULL;
			return 0;
		}
		dStrCopy(last, yomi);
	}
	/* There is no such reading. */
	if (dStrLength(first) == 0) {
		error = ATOKERR_BLOCK_FULL;
		return 0;
	}
	/* rec has the first record of the second half. */
	i++;
	if (!back.AppendRecord(rec, code)) {
		error = ATOKERR_BLOCK_FULL;
		return 0;
	}
	for (; i < kosu; i++) {
		if (!SearchBlock(yomi, rec, 0))
			return 0;
		if (!back.AppendRecord(rec, code)) {
			error = ATOKERR_BLOCK_FULL;
			return 0;
		}
	}
	if (!RemakeBlockIndex(first, last, front, back, no)) {
		error = ATOKERR_BLOCK_FULL;
		return 0;
	}
	/* The table of the blocks may need the place of the first blocks. */
	if (header.CheckTopBlockMove((blockInfo.GetBlockKosu() + 1) * DIC_BLOCKINFO_SIZE, DICTABLE_BLOCKINFO)) {
		if (!MoveTopBlocks())
			return 0;
	}
	header.SetBlockKosu(blockInfo.GetBlockKosu());
	header.SetBlockNoTop(blockInfo.GetBlockNoTop());
	if (!header.SetDicTable(*this, header, DICTABLE_HEADER)) {
		error = header.GetLastError();
		return 0;
	}
	if (!header.SetDicTable(*this, blockInfo, DICTABLE_BLOCKINFO)) {
		error = blockInfo.GetLastError();
		return 0;
	}
	blockInfo.GetBlockInfo(no, &tbl);
	if (!front.Save(*this, tbl, 1)) {
		error = front.GetLastError();
		return 0;
	}
	blockInfo.GetBlockInfo(no + 1, &tbl);
	if (!back.Save(*this, tbl, 1)) {
		error = back.GetLastError();
		return 0;
	}
	return 1;
}

/* Takes away the gaps among the contents of the block, then moves it towards the one before it in the file. */
int CDicFile::GabCollect(unsigned long no, unsigned long *next, int &more)
{
	unsigned long link;
	unsigned long end;

	if (no == BLOCK_NONE)
		no = blockInfo.GetBlockNoTop();
	if (!ReadBlock(block, no, 1))
		return 0;
	block.GabCollect();
	if (!blockInfo.RemakeBlockInfo(block, no)) {
		error = blockInfo.GetLastError();
		return 0;
	}
	if (!header.SetDicTable(*this, blockInfo, DICTABLE_BLOCKINFO)) {
		error = header.GetLastError(); /* NOTE: bug: the error is in blockInfo; the same below */
		return 0;
	}
	if (!block.Save(*this, *blockInfo.GetBlockTbl(no), 1)) {
		error = block.GetLastError();
		return 0;
	}
	link = blockInfo.GetLinkNo(no);
	if (link == blockInfo.GetBlockKosu()) {
		blockInfo.CutLastGab();
		end = blockInfo.GetBlockAddress(link);
		if (!SetLength(end)) /* dSetEndOfFile() does nothing: the file keeps its size */
			return 0;
		if (!header.SetDicTable(*this, blockInfo, DICTABLE_BLOCKINFO)) {
			error = header.GetLastError();
			return 0;
		}
		more = 0;
	} else {
		if (next)
			*next = link;
		more = 1;
	}
	return 1;
}

int CDicFile::ExtendBlock(unsigned long start, unsigned long *next, unsigned long *percent, int &more)
{
	unsigned long no;
	unsigned long kosu;
	unsigned long i;

	no = BLOCK_NONE;
	kosu = blockInfo.GetBlockKosu();
	for (i = start; i < kosu; i++) {
		if (blockInfo.GetTailSize(i) > EXTEND_TAIL_SIZE) {
			no = i;
			break;
		}
		if (blockInfo.GetBtLinkSize(i) > EXTEND_BTLINK_SIZE) {
			no = i;
			break;
		}
	}
	if (no == BLOCK_NONE) {
		*percent = 100;
		more = 0;
		return 1;
	}
	if (!DivideBlock(no)) {
		if (error == ATOKERR_BLOCK_FULL) {
			/* The file may have no room for one more: an empty one is deleted for it. */
			if (blockInfo.DeleteNoUseBlock(&no)) {
				header.SetBlockKosu(blockInfo.GetBlockKosu());
				header.SetBlockNoTop(blockInfo.GetBlockNoTop());
				if (!DivideBlock(no)) {
					if (error == ATOKERR_BLOCK_FULL) {
						*percent = no * 100 / header.GetBlockKosu();
						*next = no + 1; /* this one cannot be divided */
						more = 1;
						return 1;
					}
					return 0;
				}
			} else {
				/* It ends here, also if other blocks could still be divided. */
				*percent = 100;
				more = 0;
				return 1;
			}
		} else {
			return 0;
		}
	}
	*percent = (no + 1) * 100 / header.GetBlockKosu();
	*next = no + 2; /* after the two halves */
	more = 1;
	return 1;
}

int CDicFile::SearchBlock(unsigned char *yomi, CDicRecord &rec, int first)
{
	unsigned char buf[DIC_YOMI_MAX + 1];

	if (first) {
		if (!block.GetBlockListWord(yomi, buf, rec, code)) {
			error = block.GetLastError();
			return 0;
		}
	} else {
		if (!block.GetBlockNextWord(yomi, buf, rec, code)) {
			error = block.GetLastError();
			return 0;
		}
	}
	dStrCopy(yomi, buf);
	return 1;
}

int CDicFile::RemakeBlockIndex(unsigned char *first, unsigned char *last, CDicBlock &front, CDicBlock &back,
    unsigned long no)
{
	unsigned long i;
	unsigned short gab;

	for (i = 0; first[i]; i++) {
		if (first[i] != last[i]) {
			*(first + i + 1) = 0;
			break;
		}
	}
	if (dStrLength(first) == 0)
		return 0;
	/* What the block had and front does not need is a gap. */
	gab = blockInfo.GetBcSize(no) + blockInfo.GetBtLinkSize(no) + blockInfo.GetTailSize(no)
	    + blockInfo.GetGabSize(no) - (front.GetBcSize() + front.GetBtLinkSize() + front.GetTailSize());
	blockInfo.SetBcSize(no, front.GetBcSize());
	blockInfo.SetBtLinkSize(no, front.GetBtLinkSize());
	blockInfo.SetTailSize(no, front.GetTailSize());
	blockInfo.SetGabSize(no, gab);
	if (!blockInfo.InsertBlockInfo(no, first, back)) {
		error = blockInfo.GetLastError();
		return 0;
	}
	return 1;
}

/* Returns the free bytes, 0xFFFFFFFF if they are more, 0 on a failure. */
unsigned long CDicFile::GetDiskSpace()
{
	unsigned long high;
	unsigned long low;

	if (!dGetDiskFreeSpace(name, &high, &low)) {
		error = dConvertErrorCode();
		return 0;
	}
	if (high)
		return 0xFFFFFFFF;
	else
		return low;
	return 0; /* redundant as written */
}

int CDicFile::MoveTopBlocks()
{
	unsigned long no;
	unsigned long space;
	CDicBlock moved;
	tagBLOCKTBL tbl;
	unsigned long start;

	start = header.GetDicTableAddr(DICTABLE_BLOCKS);
	blockInfo.SetDicStartAddr(start);
	/* The first block is read, gets another place in the table and is written there, until none is in the way. */
	for (;;) {
		no = blockInfo.GetBlockNoTop();
		if (blockInfo.GetBlockAddress(no) >= start)
			break;
		if (!ReadBlock(moved, no, 1))
			return 0;
		space = GetDiskSpace();
		if (!blockInfo.MoveTopBlock(space))
			return 0;
		blockInfo.GetBlockInfo(no, &tbl);
		if (!moved.Save(*this, tbl, 1))
			return 0;
	}
	return 1;
}

void CDicFile::MemoryRight(unsigned char *p)
{
	short n;
	short i;
	short w;
	short right;
	short left;
	short unused = 0; /* unused, but part of the layout */
	unsigned short rightMask;
	unsigned short leftMask;

	/* Each pair of bytes is rotated as a number with the high one first: from 8 bits for the first down to 1. */
	for (i = 0; i < 4; i++) {
		for (n = 8; n > 0; n--) {
			w = *p;
			w <<= 8;
			w += *(p + 1);
			right = w >> n;
			left = w << (16 - n);
			rightMask = 0xFFFF >> n;
			leftMask = 0xFFFF << (16 - n);
			w = (right & rightMask) + (left & leftMask);
			*p = w >> 8;
			*(p + 1) = w & 0xFF;
			p++;
			p++;
		}
	}
}

int CDicFile::AppendCmnt(const tagTANGO *tango, const tagCMNTPAC *pac, tagHYOKIMODE &mode)
{
	unsigned long err;
	unsigned short no;

	if (!CheckKey(tango->yomi, err)) {
		error = err;
		return 0;
	}
	if (!CheckWord(tango->hyoki, err)) {
		error = err;
		return 0;
	}
	if (SearchKey(tango->yomi, 1) != 1) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	no = 0;
	if (!record.IsSameTangoExist(tango, mode, no, 1)) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	if (!record.SetCmntInfo(pac, tango->hinsi, no)) {
		record.Init();
		error = record.GetLastError();
		return 0;
	}
	if (!WriteRecord(tango->yomi))
		return 0;
	return 1;
}

/* Deletes the comment from every word equal to tango that has it. */
int CDicFile::DeleteCmnt(const tagTANGO *tango, const tagCMNTPAC *pac, tagHYOKIMODE &mode)
{
	unsigned long err;
	int deleted;
	unsigned short no;

	if (!CheckKey(tango->yomi, err)) {
		error = err;
		return 0;
	}
	if (!CheckWord(tango->hyoki, err)) {
		error = err;
		return 0;
	}
	if (SearchKey(tango->yomi, 1) != 1) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	deleted = 0;
	for (no = 0; record.IsSameTangoExist(tango, mode, no, 1); no++) {
		if (record.IsSameCmntExist(pac, tango->hinsi, no)) {
			if (!record.DeleteCmntInfo(pac, tango->hinsi, no)) {
				error = record.GetLastError();
				return 0;
			}
			deleted = 1;
		}
	}
	if (!deleted) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	if (!WriteRecord(tango->yomi))
		return 0;
	return 1;
}

/* As AppendCmnt(), but a deleted word comes back, without the comments that the user had given it. */
int CDicFile::MergeCmnt(const tagTANGO *tango, const tagCMNTPAC *pac, tagHYOKIMODE &mode)
{
	unsigned long err;
	unsigned short no;

	if (!CheckKey(tango->yomi, err)) {
		error = err;
		return 0;
	}
	if (!CheckWord(tango->hyoki, err)) {
		error = err;
		return 0;
	}
	if (SearchKey(tango->yomi, 1) != 1) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	no = 0;
	if (!record.IsSameTangoExist(tango, mode, no, 1)) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}

	CTangoInfoEdit tangoInfo;
	unsigned long hinsi;

	if (!tangoInfo.Copy(record.GetTangoInfo(no)))
		return 0; /* NOTE: bug: error is not set */
	if (record.IsDeleted(no)) {
		tangoInfo.DeleteUserCmnt();
		record.SetUndelete(no);
	}
	/* A comment names the part of speech only if the word has more than one. */
	hinsi = 0;
	if (tangoInfo.GetHinsiCtr(1) > 1)
		hinsi = tango->hinsi;
	if (!tangoInfo.SetCmntInfo(pac, hinsi)) {
		error = tangoInfo.GetLastError();
		return 0;
	}
	if (!record.SetTangoInfo(tangoInfo, no & KOHO_TANGO_MASK)) {
		error = record.GetLastError();
		return 0;
	}
	if (!WriteRecord(tango->yomi))
		return 0;
	return 1;
}

int CDicFile::GetCmnt(const tagTANGO *tango, unsigned long next, tagCMNTPAC *pac, tagHYOKIMODE &mode, int &end)
{
	unsigned short no;

	if (SearchKey(tango->yomi, 1) != 1) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	no = 0;
	if (!record.IsSameTangoExist(tango, mode, no, 1)) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}

	CTangoInfoEdit tangoInfo;
	unsigned long hinsi;

	if (!tangoInfo.Copy(record.GetTangoInfo(no))) {
		error = tangoInfo.GetLastError();
		return 0;
	}
	hinsi = 0;
	if (tangoInfo.GetHinsiCtr(1) > 1)
		hinsi = tango->hinsi;
	if (!next)
		cmntPos = 0;
	if (!tangoInfo.GetCmntInfo(pac, hinsi, cmntPos, end))
		return 0; /* NOTE: bug: error is not set */
	return 1;
}

/* With SRCH_SAME_YOMI it goes on in the list of the last reading, otherwise it takes a reading and makes the list. */
int CDicFile::Search(tagSRCHPAC *search, tagTANGO *tango, tagKGRINF *kugiri, unsigned long &flags, unsigned long *count,
    unsigned long *percent, tagHYOKIMODE &mode, int &result)
{
	if (search->mode != SRCH_SAME_YOMI) {
		if (!GetListRecord(search, flags, percent, result))
			return 0;
		if (result != SRCHRES_FOUND)
			return 1;
		if (!MakeListImage(search->hinsi, flags, count, mode, result, 0))
			return 0;
		if (result != SRCHRES_FOUND) /* redundant as written */
			return 1;
	} else {
		if (listBlockKosu)
			*percent = (listBlockNo - listBlockStart) * 100 / listBlockKosu;
		else
			*percent = 0;
	}
	return GetListTango(tango, kugiri, flags, result);
}

/* The pair is kept only in the record of the word that GetKeyTango() puts first. */
int CDicFile::AppendUserKyoki(tagTANGO *key, tagTANGO *target, unsigned char *frontMask, unsigned char *backMask,
    int merge, tagHYOKIMODE &mode)
{
	int found;
	unsigned short no;

	CCatInfo::GetKeyTango(&key, &target, frontMask, backMask);
	if (!CheckKey(key->yomi, error))
		return 0;
	if (!CheckWord(key->hyoki, error))
		return 0;
	found = SearchKey(key->yomi, 1);
	if (found != 1) {
		if (found != -1) {
			error = ATOKERR_WORD_NOT_FOUND;
		} else {
			/* SearchKey() has set the error. */
		}
		return 0;
	}
	no = 0;
	if (!record.IsSameTangoExist(key, mode, no, 1)) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	if (!record.AppendCat(no, key, target, frontMask, backMask, merge)) {
		error = record.GetLastError();
		return 0;
	}
	if (!WriteRecord(key->yomi))
		return 0;
	return 1;
}

int CDicFile::DeleteUserKyoki(tagTANGO *key, tagTANGO *target, unsigned char *frontMask, unsigned char *backMask,
    tagHYOKIMODE &mode)
{
	int found;
	unsigned short no;
	unsigned long unused; /* unused, but part of the layout */

	CCatInfo::GetKeyTango(&key, &target, frontMask, backMask);
	if (!CheckKey(key->yomi, error))
		return 0;
	if (!CheckWord(key->hyoki, error))
		return 0;
	found = SearchKey(key->yomi, 1);
	if (found != 1) {
		if (found != -1)
			error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	no = 0;
	if (!record.IsSameTangoExist(key, mode, no, 1)) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	if (!record.DeleteCat(no, key, target, frontMask, backMask)) {
		error = record.GetLastError();
		return 0;
	}
	unused = 0; /* redundant as written */
	if (!WriteRecord(key->yomi))
		return 0;
	return 1;
}

/* Gives the pairs of a word one after the other, then those of the next word. */
int CDicFile::SearchUserKyoki(tagSRCHPAC *search, tagTANGO *key, tagTANGO *target, unsigned long *percent,
    unsigned char *frontMask, unsigned char *backMask, tagHYOKIMODE &mode, int &result)
{
	unsigned long count;
	unsigned long flags;
	tagCATGET cat;
	unsigned char catBuf[CAT_BUF_SIZE];

	flags = SRCHFLAG_KYOKI | TANGO_KIND_ALL;
	if (search->mode != SRCH_SAME_YOMI) {
		if (!GetListRecord(search, flags, percent, result))
			return 0;
		if (result != SRCHRES_FOUND)
			return 1;
		if (!MakeListImage(search->hinsi, flags, &count, mode, result, 0))
			return 0;
		if (result != SRCHRES_FOUND) /* redundant as written */
			return 1;
	}
	cat.buf = catBuf;
	cat.size = CAT_BUF_SIZE;
	if (search->mode == SRCH_SAME_YOMI) {
		if (!GetListKyoki(key, &cat, result))
			return 0;
		if (result == SRCHRES_NO_WORD)
			return 1;
		if (CCatInfo::CnvCatGetToUtCat(&cat, listCatNo, key, target, frontMask, backMask, 0)) {
			result = SRCHRES_FOUND;
			return 1;
		}
		listTangoNo++; /* the word has no more pairs */
	} else {
		listCatNo = 0;
	}
	while (1) {
		if (!GetListKyoki(key, &cat, result))
			return 0;
		if (result != SRCHRES_NO_WORD) {
			listCatNo = 0;
			if (CCatInfo::CnvCatGetToUtCat(&cat, listCatNo, key, target, frontMask, backMask, 0)) {
				result = SRCHRES_FOUND;
				break;
			} else {
				listTangoNo++;
				continue;
			}
		} else {
			break;
		}
	}
	return 1;
}

/* Gives the words one after the other, each with all its pairs. */
int CDicFile::SearchCatGet(tagSRCHPAC *search, tagTANGO *tango, tagCATGET *info, unsigned long *percent,
    tagHYOKIMODE &mode, int &result)
{
	unsigned long count;
	unsigned long flags;

	flags = SRCHFLAG_KYOKI | TANGO_KIND_ALL;
	if (search->mode != SRCH_SAME_YOMI) {
		if (!GetListRecord(search, flags, percent, result))
			return 0;
		if (result != SRCHRES_FOUND)
			return 1;
		if (!MakeListImage(search->hinsi, flags, &count, mode, result, 0))
			return 0;
		if (result != SRCHRES_FOUND) /* redundant as written */
			return 1;
	}
	if (!GetListKyoki(tango, info, result))
		return 0;
	listTangoNo++;
	return 1;
}

/* learn: the pairs are added also to those that the engine has learnt. */
int CDicFile::AppendCatGet(const tagTANGO *tango, const tagCATGET *info, int learn, tagHYOKIMODE &mode)
{
	int found;
	unsigned short no;

	if (!CheckKey(tango->yomi, error))
		return 0;
	if (!CheckWord(tango->hyoki, error))
		return 0;
	found = SearchKey(tango->yomi, 1);
	if (found != 1) {
		error = ATOKERR_WORD_NOT_FOUND;
		if (found == -1) {
			/* The error of SearchKey() is lost. */
		}
		return 0;
	}
	no = 0;
	if (!record.IsSameTangoExist(tango, mode, no, 1)) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	if (!record.MergeCat(no, info, CAT_APPEND)) {
		error = record.GetLastError();
		return 0;
	}
	if (learn) {
		if (!record.MergeCat(no, info, CAT_LEARN)) {
			error = record.GetLastError();
			return 0;
		}
	}
	if (!WriteRecord(tango->yomi))
		return 0;
	return 1;
}

/* Writes a system dictionary with one empty block. It always returns 1: a failure to write is not noticed. */
int CDicFile::WriteNewFile(const unsigned char *title)
{
	unsigned char buf[NEWFILE_BUF_SIZE];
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

	/* The header: the size and the place of each table. */
	buf[0] = FIRST_INDEX;
	blockInfo.SetBlockInfo(buf);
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
	header.SetDicKind(DICKIND_SYSTEM);
	header.SetDicTableAddr(DICTABLE_HEADER, DIC_HEADER_ADDR);
	header.SetDicTableSize(DICTABLE_HEADER, DIC_HEADER_SIZE);
	header.SetDicTableAddr(DICTABLE_ICHION, DIC_ICHION_ADDR);
	header.SetDicTableSize(DICTABLE_ICHION, DIC_ICHION_SIZE);
	header.SetDicTableAddr(DICTABLE_CODE, DIC_CODE_ADDR);
	header.SetDicTableSize(DICTABLE_CODE, DIC_CODE_AREA);
	header.SetDicTableAddr(DICTABLE_CATCANCEL, 0);
	header.SetDicTableSize(DICTABLE_CATCANCEL, 0);
	header.SetDicTableAddr(DICTABLE_RECCANCEL, 0);
	header.SetDicTableSize(DICTABLE_RECCANCEL, 0);
	header.SetDicTableAddr(DICTABLE_EXC, 0);
	header.SetDicTableSize(DICTABLE_EXC, 0);
	/* The sets of parts of speech follow the codes, where the dictionary of the user has its own tables. */
	header.SetDicTableAddr(DICTABLE_HINOR, DIC_CATCANCEL_ADDR);
	header.SetDicTableSize(DICTABLE_HINOR, DIC_HINOR_SIZE);
	header.SetDicTableAddr(DICTABLE_BLOCKINFO,
	    header.GetDicTableAddr(DICTABLE_HINOR) + header.GetDicTableSize(DICTABLE_HINOR));
	header.SetDicTableSize(DICTABLE_BLOCKINFO, tableSize);
	header.SetDicTableAddr(DICTABLE_BLOCKS,
	    header.GetDicTableAddr(DICTABLE_BLOCKINFO) + header.GetDicTableSize(DICTABLE_BLOCKINFO));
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
	dZeroMemory(buf, DIC_HINOR_SIZE);
	Write(buf, DIC_HINOR_SIZE);
	blockInfo.Write(*this, header.GetDicTableAddr(DICTABLE_BLOCKINFO), header.GetDicTableSize(DICTABLE_BLOCKINFO));

	/* The block: an empty trie, as CDicBc::Init() makes it. */
	Seek(header.GetDicTableAddr(DICTABLE_BLOCKS));
	kosu = blockInfo.GetBlockKosu(); /* redundant as written */
	dZeroMemory(buf, BLOCKINFO_UNIT);
	buf[1] = 2;
	buf[3] = 1;
	buf[5] = 1;
	Write(buf, BLOCKINFO_UNIT);
	return 1;
}

int CDicFile::GetListRecord(tagSRCHPAC *search, unsigned long &flags, unsigned long *percent, int &result)
{
	if (search->mode == SRCH_START) {
		unsigned long end;

		listBlockNo = blockInfo.GetBlockNo(search->range->current);
		listBlockStart = blockInfo.GetBlockNo(search->range->first);
		end = blockInfo.GetBlockNo(search->range->last);
		listBlockKosu = end >= listBlockStart ? end - listBlockStart : listBlockStart - end;
		dStrCopy(listYomi, search->range->current);
	}

	int back = (flags & SRCHFLAG_BACK) != 0;
	int first = search->mode != SRCH_RESUME;
	unsigned char *index;

	record.Init();
	if (search->mode != SRCH_RESUME) {
		if (!ReadBlock(block, listBlockNo, 1))
			return 0;
	} else if (listBlockNo != block.GetBlockNo() || !block.IsTailLoaded()) {
		if (!ReadBlock(block, listBlockNo, 1))
			return 0;
	}
	/* It goes down if the search goes backward. */
	if (listBlockKosu)
		*percent = (listBlockNo - listBlockStart) * 100 / listBlockKosu;
	else
		*percent = 0;
	if (!block.GetListWord(listYomi, record, code, first, back)) {
		/* The search goes on in the next block. */
		if (back) {
			if (!listBlockNo) {
				result = SRCHRES_END;
				*percent = 100;
			} else {
				dStrCopy(listYomi, blockInfo.GetBlockIndex(listBlockNo));
				MakeLastYomi(listYomi);
				listBlockNo--;
				result = SRCHRES_RESUME;
				if (dStrCompare(listYomi, search->range->first) < 0) {
					result = SRCHRES_END;
					*percent = 100;
				}
			}
		} else {
			if (listBlockNo + 1 == blockInfo.GetBlockKosu()) {
				result = SRCHRES_END;
				*percent = 100;
			} else {
				listBlockNo++;
				result = SRCHRES_RESUME;
				index = blockInfo.GetBlockIndex(listBlockNo);
				if (dStrCompare(index, search->range->last) > 0) {
					result = SRCHRES_END;
					*percent = 100;
				}
			}
		}
	} else {
		if ((!back && dStrCompare(listYomi, search->range->last) > 0)
		    || (back && dStrCompare(listYomi, search->range->first) < 0)) {
			result = SRCHRES_END;
			*percent = 100;
		} else {
			result = SRCHRES_FOUND;
		}
	}
	return 1;
}

/* The learnt, the hidden and the deleted words are left out. result and inSet are not used. */
int CDicFile::MakeListImage(const unsigned char *hinsi, unsigned long &flags, unsigned long *count, tagHYOKIMODE &mode,
    int &result, int inSet)
{
	CTangoInfoEdit *tangoInfo;
	unsigned short kosu;
	unsigned long i;
	unsigned long j;
	unsigned long autoKind;
	unsigned long wordFlags;
	unsigned long okuriMode;
	unsigned long okuri;
	tagTANGO tango;
	tagKGRINF kugiri;
	tagCATGET cat;
	unsigned char yomi[DIC_YOMI_SIZE];
	unsigned short hyoki[DIC_HYOKI_SIZE];
	unsigned char catBuf[CAT_BUF_SIZE];

	kosu = record.GetTangoInfoCtr();
	okuri = 0;
	tango.yomi = yomi;
	tango.hyoki = hyoki;
	cat.buf = catBuf;
	cat.size = CAT_BUF_SIZE;
	if (!listTango) {
		if (!(listTango = new CListTango)) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
	} else {
		listTango->Init();
	}
	listTangoNo = 0;
	listTango->SetKey(listYomi);
	for (i = 0; i < kosu; i++) {
		if (record.IsDeleted(i))
			continue;
		tangoInfo = record.GetTangoInfoPtr(i);
		if (tangoInfo->IsLrnTango())
			continue;
		if (tangoInfo->IsInvisible())
			continue;
		if (mode.hnZn) {
			/*
			 * With its characters made of one width the word may be equal to one that was deleted: then it
			 * is left out.
			 */
			unsigned short no = 0;
			if (!record.IsSameTangoExist(listYomi, *tangoInfo, mode, no, 0)) {
				if (i != no && record.IsDeleted(no))
					continue;
				no++;
				if (!record.IsSameTangoExist(listYomi, *tangoInfo, mode, no, 0)) {
					if (record.IsDeleted(no))
						continue;
				}
			}
		}
		if (flags & SRCHFLAG_KUGIRI) {
			autoKind = tangoInfo->GetAutoKind();
			if (autoKind == AUTOKIND_KUGIRI || autoKind == AUTOKIND_FUKUGO
			    || autoKind == AUTOKIND_FUKUGO_EI) {
				if (!(tangoInfo->GetTngInfoTbl2() & TANGO2_KUGIRI))
					continue;
			}
		}
		if ((flags & SRCHFLAG_KYOKI) && !(tangoInfo->GetTngInfoTbl2() & TANGO2_USER_KYOKI))
			continue;
		tango.kind = tangoInfo->GetTangoKind();
		for (j = 0; j < tangoInfo->GetHinsiCtr(1); j++) {
			tango.hinsi = tangoInfo->GetHinsiNo(j, 1);
			if (!hinsi[tango.hinsi - 1])
				continue;
			wordFlags = 0;
			if (tangoInfo->IsCmntInfoExist(tangoInfo->GetHinsiCtr(1) != 1 ? tango.hinsi : 0))
				wordFlags |= FINDFLAG_CMNT;
			else if (flags & SRCHFLAG_CMNT)
				continue;
			if (tangoInfo->GetTngInfoTbl2() & TANGO2_KUGIRI) {
				wordFlags |= FINDFLAG_KUGIRI;
				tangoInfo->GetKugiriInfo(&kugiri);
			}
			if (flags & SRCHFLAG_KYOKI)
				tangoInfo->GetInfo((tagIMIGET *)0, &cat);
			/* One form stands for those with any okurigana. */
			okuriMode = 0;
			if (mode.okuri == OKURI_ANY) {
				mode.okuri = 0;
				okuriMode = OKURI_ANY;
			}
			tangoInfo->GetHyoki(listYomi, hyoki, mode, okuri);
			if (okuriMode == OKURI_ANY)
				mode.okuri = okuriMode;
			if (!listTango->Add(&tango, &kugiri, flags & SRCHFLAG_KYOKI ? &cat : 0, wordFlags, 0))
				return 0; /* NOTE: bug: error is not set */
		}
	}
	/* Takes out the words of the kinds that are not searched. */
	for (i = 0; i < listTango->GetCount();) {
		wordFlags = 0;
		if (!listTango->GetAt(i, &tango, (tagKGRINF *)0, wordFlags))
			break;
		if (!(tango.kind & (flags & TANGO_KIND_ALL)))
			listTango->Delete(&tango);
		else if ((flags & SRCHFLAG_CMNT) && !(wordFlags & FINDFLAG_CMNT)) /* redundant as written */
			listTango->Delete(&tango);
		else
			i++;
	}
	*count = listTango->GetCount();
	return 1;
}

int CDicFile::GetListTango(tagTANGO *tango, tagKGRINF *kugiri, unsigned long &flags, int &result)
{
	if (!listTango->GetAt(listTangoNo, tango, kugiri, flags)) {
		result = SRCHRES_NO_WORD;
		return 1;
	}
	listTangoNo++;
	result = SRCHRES_FOUND;
	return 1;
}

/* The next call gives the same word again: the caller changes listTangoNo. */
int CDicFile::GetListKyoki(tagTANGO *tango, tagCATGET *info, int &result)
{
	if (!listTango->GetAt(listTangoNo, tango, info)) {
		result = SRCHRES_NO_WORD;
		return 1;
	}
	result = SRCHRES_FOUND;
	return 1;
}

/* The code before that of the last character, with the last sound mark that it takes, then "n" up to the end. */
void CDicFile::MakeLastYomi(unsigned char *yomi)
{
	unsigned long len;
	unsigned char c;
	unsigned long i;

	len = dStrLength(yomi);
	yomi[len - 1]--;
	c = yomi[len - 1];
	if (c == DIC_KANA_U || (c >= DIC_KANA_KA && c <= DIC_KANA_TO)) {
		yomi[len] = DIC_DAKUTEN;
		len++;
	} else if (c >= DIC_KANA_HA && c <= DIC_KANA_HO) {
		yomi[len] = DIC_HANDAKUTEN;
		len++;
	}
	for (i = len; i < DIC_YOMI_MAX; i++)
		yomi[i] = DIC_KANA_N;
	yomi[i] = 0;
}
