/*
 * CTmpAuto: the words that are learnt for the time of the session, a ring of records in memory and an index of them,
 * sorted by reading.
 */

#ifndef ATOK12ENGINE_TMPAUTO_H
#define ATOK12ENGINE_TMPAUTO_H

#include "atokerror.h"
#include "dicget.h"
#include "imiget.h"
#include "memutil.h"

/*
 * A record is made by CTmpAutoData::Create(), with these parts in order. The sizes are the largest ones; no code uses
 * those of the head, of the parts of speech and of the division.
 */
const int TMPREC_HEAD_SIZE = 1; /* the size of the record */
const int TMPREC_YOMI_SIZE = 0x21; /* the length of the reading (yomi) and the reading */
const int TMPREC_HYOKI_SIZE = 0x81; /* the size of the written form (hyoki) and the written form */
const int TMPREC_HINSI_SIZE = 0xF; /* not a part: the parts of speech before PackHinsi() */
const int TMPREC_TIME_SIZE = 4; /* the time, the high byte first */
const int TMPREC_PACKED_HINSI_SIZE = 0x11; /* the parts of speech (hinsi): PackHinsi() */
const int TMPREC_KUGIRI_SIZE = 0x69; /* if there is one, the division in two parts (kugiri): tagKGRINF */
const int TMPREC_SIZE_MAX = 0x121;

/* The result of the comparison of two readings; TMPCMP_PART: the first one is the start of the second. */
const int TMPCMP_EQUAL = 0;
const int TMPCMP_LESS = -1;
const int TMPCMP_GREATER = 1;
const int TMPCMP_NOT_FOUND = -2;
const int TMPCMP_PART = -3;

/* The size of a record is even: bit 0 marks a deleted one. */
const unsigned char TMPREC_DELETED = 1;
const unsigned char TMPREC_SIZE_MASK = 0xFE;
/* The length of the reading and the flag of the last word used in a relation (kakari). */
const unsigned char TMPREC_YOMI_MASK = 0x7F;
const unsigned char TMPREC_KAKARI = 0x80;
/* The first byte of the packed parts of speech: a division follows them. */
#define TMPREC_HINSI_KUGIRI 0x80

/* An item of the index: the place of the record and its short stem (tagDICGET::tangokan). */
const unsigned short TMPINDEX_RECORD_MASK = 0xFFF;
const unsigned short TMPINDEX_TANGOKAN_MASK = 0xF000;
const int TMPINDEX_TANGOKAN_SHIFT = 0xC;
/* The argument of ReflectMark() that only takes words away. */
#define TMPINDEX_NO_INSERT 0xFFFF

/* tagDICGET::okuri: the word comes from here. */
const int TMPGET_AUTO = 0x10000;

/* The parts of speech of CTmpAutoIndex::DeleteTango(): any of them. */
const int TMPREC_HINSI_ANY = 0xFF;
/* The byte of the parts of speech that a record keeps as it is (HINANL_POS_AUTO). */
const int TMPREC_HINSI_AUTO = 7;

struct tagKGRINF;
struct tagTANGO;

/* What the processes share. */
struct tagTMPAUTOINFO {
	int users; /* the processes that use it */
	unsigned short top;
	unsigned short bottom;
	unsigned char data[TMPAUTO_DATA_SIZE];
	unsigned short index[TMPAUTO_WORD_MAX];
	unsigned short num;
	unsigned short marks[TMPAUTO_MARK_MAX];
	unsigned short markNum;
	unsigned short current;
	int found;
};

/* The records: a ring from top to bottom. */
class CTmpAutoData {
public:
	CTmpAutoData();
	virtual ~CTmpAutoData();
	void Recovery() { top = bottom = 0; }
	int Init()
	{
		if (data)
			delete[] data;
		data = new unsigned char[TMPAUTO_DATA_SIZE];
		if (!data) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		return 1;
	}
	unsigned long GetLastError() { return error; }
	/*
	 * The packed form of the parts of speech: a bit for each byte from HINSI_ANL_MASK on that is not 0, those bytes
	 * and the byte TMPREC_HINSI_AUTO, that PackKgrHinsi() leaves out. The result is its size.
	 */
	unsigned short PackHinsi(unsigned char *dst, const unsigned char *hinsi);
	unsigned short PackHinsi(unsigned char *dst, const unsigned char *hinsi, int kugiri);
	unsigned short PackKgrHinsi(unsigned char *dst, const unsigned char *hinsi);
	unsigned short UnpackHinsi(unsigned char *hinsi, const unsigned char *src);
	unsigned short UnpackHinsi(unsigned char *hinsi, const unsigned char *src, int &kugiri);
	unsigned short UnpackKgrHinsi(unsigned char *hinsi, const unsigned char *src);
	/* Makes the record of a word, the result is its size. */
	unsigned short Create(unsigned char *record, const tagDICGET *get, const tagKGRINF *kugiri);
	unsigned short SetKugiriInfo(unsigned char *dst, const tagKGRINF *kugiri);
	/* The result is the place of the record. */
	virtual unsigned short SetRecord(unsigned short size, unsigned char *record);
	virtual int Kill(unsigned short no);
	virtual int KillOldest(unsigned short &no);
	/* Whether there is room for a record of this size. */
	virtual int CheckRest(unsigned short size);
	int CompareYomi(unsigned char *yomi, unsigned short no);
	int CompareYomi2(unsigned char *yomi, unsigned short no);
	int GetYomi(unsigned short no, unsigned char *yomi);
	int GetHyoki(unsigned short no, unsigned short *hyoki);
	int GetHyokiLen(unsigned short no, unsigned short &len);
	int GetTimeInfo(unsigned short no, unsigned long &time);
	int GetHinsi(unsigned short no, unsigned char *hinsi, tagKGRINF *kugiri);
	void GetKugiriInfo(unsigned char *src, tagKGRINF *kugiri);
	unsigned short GetPackedHinsiLen(unsigned char *src);
	int IsKakari(unsigned short no);
	int GetKakari(unsigned short no, unsigned char *kakari);
	int IsKakariTgt(unsigned short no, unsigned char *kakari);
	void SetKakari(unsigned short no, int on);

protected:
	unsigned short top;
	unsigned short bottom;
	unsigned char *data;
	unsigned long error;
};

/* The records in the memory that the processes share. */
class CTmpAutoDataShared : public CTmpAutoData {
public:
	CTmpAutoDataShared();
	virtual ~CTmpAutoDataShared();
	int Init(tagTMPAUTOINFO *shared)
	{
		info = shared;
		data = info->data;
		return 1;
	}
	void Recovery();
	virtual unsigned short SetRecord(unsigned short size, unsigned char *record);
	virtual int Kill(unsigned short no);
	virtual int KillOldest(unsigned short &no);
	virtual int CheckRest(unsigned short size);

private:
	tagTMPAUTOINFO *info;
};

/* The index of the records, in the order of the readings. */
class CTmpAutoIndex {
public:
	CTmpAutoIndex()
	{
		data = 0;
		index = 0;
		marks = 0;
		Recovery();
	}
	virtual ~CTmpAutoIndex();
	virtual int Init(unsigned long no, const unsigned char *name);
	virtual int DisableSharedMemory();
	virtual void Recovery()
	{
		num = 0;
		if (data)
			data->Recovery();
		if (index)
			dZeroMemory(index, TMPAUTO_INDEX_SIZE);
	}
	unsigned long GetLastError() { return error; }
	/* All the parts of speech of the words with a reading; found is 2 if there are only longer readings. */
	virtual int GetHinsiSum(tagDICGET *get);
	virtual int GetTangoFirst(tagDICGET *get);
	virtual int GetTangoNext(tagDICGET *get);
	int GetTango(unsigned short i, tagDICGET *get);
	virtual int GetTangoByHyokiNo(tagDICGET *get, tagKGRINF *kugiri);
	/*
	 * The first and the last word with a reading; if there is none TMPCMP_NOT_FOUND, and i is where it would go
	 * for the first function, the word before that place for the second.
	 */
	virtual int SearchYomiTop(unsigned char *yomi, unsigned short &i);
	virtual int SearchYomiBotom(unsigned char *yomi, unsigned short &i);
	int LrnTangoAuto(const tagDICGET *get, const tagKGRINF *kugiri);
	int LrnTangokan(const tagDICGET *get);
	int SearchRecord(unsigned short no, unsigned short &i);
	int Modify(const tagDICGET *get, const tagKGRINF *kugiri, unsigned short i, int found);
	int DeleteTango(const tagTANGO *tango);
	int DeleteDicGet(const tagDICGET *get) { return DeleteWordCore(get->yomi, get->hyoki, get->kakari); }
	virtual int DeleteWordCore(unsigned char *yomi, unsigned short *hyoki, unsigned char *hinsi);
	int CompareYomi(unsigned char *yomi, unsigned short i) { return data->CompareYomi(yomi, Index2RecordNo(i)); }
	int CompareYomi2(unsigned char *yomi, unsigned short i) { return data->CompareYomi2(yomi, Index2RecordNo(i)); }
	unsigned short Index2RecordNo(unsigned short i) { return index[i] & TMPINDEX_RECORD_MASK; }
	unsigned short GetTangokan(unsigned short i)
	{
		return (index[i] & TMPINDEX_TANGOKAN_MASK) >> TMPINDEX_TANGOKAN_SHIFT;
	}
	void SetTangokan(unsigned short i, unsigned long tangokan)
	{
		index[i] = (index[i] & TMPINDEX_RECORD_MASK) | (unsigned short)(tangokan << TMPINDEX_TANGOKAN_SHIFT);
	}
	int GetHinsi(unsigned short i, unsigned char *hinsi, tagKGRINF *kugiri)
	{
		return data->GetHinsi(Index2RecordNo(i), hinsi, kugiri);
	}
	int GetHyoki(unsigned short i, unsigned short *hyoki) { return data->GetHyoki(Index2RecordNo(i), hyoki); }
	int GetTimeInfo(unsigned short i, unsigned long &time) { return data->GetTimeInfo(Index2RecordNo(i), time); }
	int GetHyokiLen(unsigned short i, unsigned short &len) { return data->GetHyokiLen(Index2RecordNo(i), len); }
	int IsKakari(unsigned short i) { return data->IsKakari(Index2RecordNo(i)); }
	int GetKakariHinsi(unsigned short i, unsigned char *kakari)
	{
		return data->GetKakari(Index2RecordNo(i), kakari);
	}
	int IsKakariTgt(unsigned short i, unsigned char *kakari)
	{
		return data->IsKakariTgt(Index2RecordNo(i), kakari);
	}
	void SetKakari(unsigned short i, int on) { data->SetKakari(Index2RecordNo(i), on); }
	/* The parts of speech of the word of the reading that was last used in a relation (kakari). */
	virtual int GetKakari(tagDICGET *get);
	virtual int LrnKakari(const tagDICGET *get);
	virtual int LrnKakari(const tagTANGO *tango);
	/* The marks: the words to take away from the index, that ReflectMark() does in one go. */
	virtual void InitMark();
	virtual void Mark(unsigned short i);
	/* Makes room for a new word at insert too, unless it is TMPINDEX_NO_INSERT; the result is its place. */
	virtual unsigned short ReflectMark(unsigned short insert);
	void Lshift(unsigned short dst, unsigned short src, unsigned short n);
	void Rshift(unsigned short dst, unsigned short src, unsigned short n);

protected:
	CTmpAutoData *data;
	unsigned short *index;
	unsigned short num;
	unsigned short *marks;
	unsigned short markNum;
	/* The state of GetTangoNext(). */
	unsigned short current;
	int found;
	unsigned long error;
};

class CTmpAutoIndexShared : public CTmpAutoIndex {
public:
	CTmpAutoIndexShared();
	virtual ~CTmpAutoIndexShared();
	virtual int Init(unsigned long no, const unsigned char *name);
	/* Goes on with a copy of the memory that belongs to this process only. */
	virtual int DisableSharedMemory();
	virtual void Recovery()
	{
		if (info)
			info->num = 0;
		CTmpAutoIndex::Recovery();
	}
	virtual int GetHinsiSum(tagDICGET *get);
	virtual int GetTangoFirst(tagDICGET *get);
	virtual int GetTangoNext(tagDICGET *get);
	virtual int GetTangoByHyokiNo(tagDICGET *get, tagKGRINF *kugiri);
	virtual int SearchYomiTop(unsigned char *yomi, unsigned short &i);
	virtual int SearchYomiBotom(unsigned char *yomi, unsigned short &i);
	virtual int DeleteWordCore(unsigned char *yomi, unsigned short *hyoki, unsigned char *hinsi);
	virtual int GetKakari(tagDICGET *get);
	virtual int LrnKakari(const tagDICGET *get);
	virtual int LrnKakari(const tagTANGO *tango);
	virtual void InitMark();
	virtual void Mark(unsigned short i);
	virtual unsigned short ReflectMark(unsigned short insert);

private:
	void *handle;
	tagTMPAUTOINFO *info;
	/* info is shared memory, not a copy of it. */
	int mapped;
};

class CTmpAuto {
public:
	CTmpAuto() { index = 0; }
	virtual ~CTmpAuto();
	int Init(int share, unsigned long no, const unsigned char *name)
	{
		if (index)
			delete index;
		if (share)
			index = new CTmpAutoIndexShared;
		else
			index = new CTmpAutoIndex;
		if (!index) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		if (!index->Init(no, name)) {
			error = index->GetLastError();
			delete index;
			index = 0;
			return 0;
		}
		return 1;
	}
	unsigned long GetLastError() { return error; }
	int DisableSharedMemory()
	{
		if (index)
			return index->DisableSharedMemory();
		return 1;
	}
	void Recovery()
	{
		if (index)
			index->Recovery();
	}
	int GetKakari(tagDICGET *get) { return index->GetKakari(get); }
	int LrnKakari(const tagDICGET *get) { return index->LrnKakari(get); }
	int LrnKakari(const tagTANGO *tango) { return index->LrnKakari(tango); }
	int GetHinsi(tagDICGET *get) { return index->GetHinsiSum(get); }
	int GetFirst(tagDICGET *get, tagIMIGET *imi)
	{
		int found;

		found = index->GetTangoFirst(get);
		if (found)
			imi->imiSize = imi->bunyaSize = 0;
		return found;
	}
	int GetNext(tagDICGET *get, tagIMIGET *imi)
	{
		int found;

		found = index->GetTangoNext(get);
		if (found)
			imi->imiSize = imi->bunyaSize = 0;
		return found;
	}
	int GetByHyokiNo(tagDICGET *get, tagKGRINF *kugiri) { return index->GetTangoByHyokiNo(get, kugiri); }
	int LrnTangoAuto(const tagDICGET *get, const tagKGRINF *kugiri) { return index->LrnTangoAuto(get, kugiri); }
	int DeleteTangoAuto(const tagDICGET *get) { return index->DeleteDicGet(get); }
	int LrnTangokan(const tagDICGET *get) { return index->LrnTangokan(get); }
	int DeleteWord(const tagTANGO *tango) { return index->DeleteTango(tango); }

private:
	CTmpAutoIndex *index;
	unsigned long error;
};

#endif
