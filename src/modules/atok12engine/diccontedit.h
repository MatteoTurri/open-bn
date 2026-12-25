/*
 * CDicContEdit: the contents of a record, the words of a reading.
 *
 * In the file they are a byte with the parts that follow the words (CONT_*), the number of the words, the words
 * (CTangoInfoEdit), then those parts. The number takes one byte below 0x80; otherwise the first byte has its low seven
 * bits and the flag 0x80, and the second one has the rest, as for the sizes in a word.
 */

#ifndef ATOK12ENGINE_DICCONTEDIT_H
#define ATOK12ENGINE_DICCONTEDIT_H

#include "tangoinfoedit.h"
#include "dicget.h"
#include "lineupinfo.h"
#include "searchword.h"

/* The parts that follow the words; what CONT_20 stands for is not known, the engine does not read it. */
const unsigned char CONT_KAKARI = 0x80;
const unsigned char CONT_LINEUP = 0x40;
const unsigned char CONT_20 = 0x20;

/* The most words to offer, and the most bytes of their written forms together. */
const int CONT_KOHO_MAX = 0x12C;
const int CONT_HYOKI_SIZE_MAX = 0x4B0;

#define CONT_TANGO_MAX 512
#define CONT_KAKARI_SIZE 6
/* From this number of words on, the number takes two bytes; it is also the flag in the first of them. */
#define CONT_LONG_KOSU 0x80
/* The size of contents without words: the byte of the parts and the number. */
#define CONT_EMPTY_SIZE 2

/* The flag of GetAppInfo() for a record with the last relation (kakari). */
#define APPINFO_KAKARI 0x01

class CDicContEdit {
public:
	CDicContEdit();
	~CDicContEdit();
	int Init();
	int Copy(const CDicContEdit &src);
	/* The form of the dictionary file; pos: the length of the data. */
	int SetContData(const unsigned char *src, unsigned short &pos);
	int GetContData(unsigned char *dst, unsigned short &pos);
	/* Adds a word, or replaces the word `no`. */
	int SetTangoInfo(const CTangoInfoEdit &tango);
	int SetTangoInfo(const CTangoInfoEdit &tango, unsigned short no);
	int GetHinSowa(unsigned char *sowa);
	unsigned char GetAppInfo();
	/* Looks for a word from the word `no` on; -1 if there is none. */
	int IsSameTangoExist(const unsigned char *yomi, const CTangoInfoEdit &tango, tagHYOKIMODE &mode,
	    unsigned short &no, int single);
	/* The same, but 0 if there is none. */
	int IsSameTangoExist(const tagTANGO *tango, tagHYOKIMODE &mode, unsigned short &no, int single, int *sameKind);
	int IsSameUserTangoExist(const unsigned char *yomi, const CTangoInfoEdit &tango, tagHYOKIMODE &mode,
	    unsigned short &no, unsigned short last);
	int DeleteTango(const tagTANGO *tango, tagHYOKIMODE &mode);
	int ChangeTango(const tagTANGO *from, const tagTANGO *to, tagHYOKIMODE &mode, unsigned long time);
	int SetLineupInfo(unsigned short no, unsigned long n);
	void ChgTangoKind(unsigned short no, unsigned long kind);
	void SetTimeInfo(unsigned short no, unsigned long time);
	void SetDelHinsi(unsigned short no, unsigned long hinsi);
	int GetKakari(tagDICGET *get, unsigned short no);
	int LrnKakari(const tagDICGET *get, unsigned short no);
	int LrnKakari(const tagTANGO *tango);
	int IsSameCmntExist(const tagCMNTPAC *pac, unsigned long hinsi, unsigned short no);
	int SetCmntInfo(const tagCMNTPAC *pac, unsigned long hinsi, unsigned short no);
	int SetCmntInfo(unsigned short no, const CCmntInfo &info);
	int DeleteCmntInfo(const tagCMNTPAC *pac, unsigned long hinsi, unsigned short no);
	int AppendCat(unsigned short no, tagTANGO *key, tagTANGO *target, unsigned char *frontMask,
	    unsigned char *backMask, int copyMask);
	int DeleteCat(unsigned short no, tagTANGO *key, tagTANGO *target, unsigned char *frontMask,
	    unsigned char *backMask);
	int MergeCat(unsigned short no, const tagCATGET *info, unsigned long kind);
	/* Marks in hinsiTbl the parts of speech with which the word is there; kosu: how many. */
	int SearchWord(tagTANGO *tango, unsigned char *hinsiTbl, unsigned long *kosu, tagHYOKIMODE &mode, int &result);
	int IsDeleted(unsigned short no);
	void SetVisible(unsigned short no);
	/* Whether there is room for one more word. */
	int CheckKohoMax(const unsigned char *yomi);
	int GetCmntInfo(unsigned short no, CCmntInfo &info);
	void SetUndelete(unsigned short no);
	unsigned char GetRecordTbl() const { return recordTbl; }
	unsigned short GetTangoInfoCtr() const { return tangoInfoCtr; }
	const CTangoInfoEdit &GetTangoInfo(unsigned long no) const { return *tangoInfo[no]; }
	CTangoInfoEdit *GetTangoInfoPtr(unsigned long no) const { return tangoInfo[no]; }
	unsigned short GetContSize() const { return contSize; }
	void SetContSize(unsigned short n) { contSize = n; }
	unsigned long GetLastError() const { return error; }
	int IsLineupInfoExist() const { return recordTbl & CONT_LINEUP; }
	const CLineupInfo &GetLineupInfo() const { return *lineupInfo; }
	unsigned short GetLineupInfo(unsigned long n) const { return lineupInfo->Get(n); }
	int IsSameTango(const tagTANGO *tango, tagHYOKIMODE &mode, unsigned short no, int *sameKind)
	{
		return tangoInfo[no]->IsSameTango(tango, mode, 1, sameKind);
	}
	void IncOkuriIndex(unsigned short no) { tangoInfo[no]->IncOkuriIndex(); }
	void InitOkuriIndex(unsigned short no) { tangoInfo[no]->InitOkuriIndex(); }
	void SetOkuriNarabi(unsigned short no, unsigned char narabi) { tangoInfo[no]->SetOkuriNarabi(narabi); }
	void SetDelete(unsigned short no) { lineupInfo->Delete(no); }
	unsigned long GetHinsiCtr(unsigned short no, int single) { return tangoInfo[no]->GetHinsiCtr(single); }
	int IsInvisible(unsigned short no) { return tangoInfo[no]->IsInvisible(); }
	unsigned long GetTangoKind(unsigned short no) { return tangoInfo[no]->GetTangoKind(); }
	int IsUserCmntExist(unsigned short no, unsigned long hinsi)
	{
		return tangoInfo[no]->IsCmntInfoExist(tangoInfo[no]->GetHinsiCtr(0) > 1 ? hinsi : 0);
	}
	int IsLrnTango(unsigned short no) { return tangoInfo[no]->IsLrnTango(); }
	void SetLrnToAppend(unsigned short no, unsigned long kind) { tangoInfo[no]->SetLrnToAppend(kind); }

private:
	unsigned short contSize;
	/* Which parts there are (CONT_KAKARI ...). */
	unsigned char recordTbl;
	unsigned short tangoInfoCtr;
	unsigned char *unk_8; /* always 0 */
	CTangoInfoEdit *tangoInfo[CONT_TANGO_MAX];
	CLineupInfo *lineupInfo;
	/*
	 * The parts of speech of the word learnt last for the reading, after the word kakariNo, which is 0: the byte
	 * HINPOS_DIC_DOSHI of the form of the analysis, then those from HINPOS_MEISHI to HINPOS_GODAN2.
	 */
	unsigned char kakari[CONT_KAKARI_SIZE];
	unsigned char kakariNo;
	unsigned long error;
};

#endif
