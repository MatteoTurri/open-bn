/*
 * CDicRecord: a record of the dictionary, a reading with its words.
 */

#ifndef ATOK12ENGINE_DICRECORD_H
#define ATOK12ENGINE_DICRECORD_H

#include "diccontedit.h"

/* The two parts of tgkAndExApp: the short stem (tagDICGET::tangokan), and the bits that are only kept. */
const unsigned char RECORD_TANGOKAN = 0x1F;
const unsigned char RECORD_EXAPP = 0xE0;

class CDicRecord {
public:
	CDicRecord();
	~CDicRecord();
	int Init();
	int SetKey(const unsigned char *src);
	int SetCont(const CDicContEdit &src);
	/* The contents in the tail of the block, at the address of the record. */
	int SetRecordData(const unsigned char *tail);
	int SetContData(const unsigned char *src);
	int GetRecordData(unsigned char *tail);
	unsigned char *GetYomi(unsigned char *yomi);
	int IsSameKey(const unsigned char *yomi);
	int IsBtLinkExist();
	int SetTangoInfo(const CTangoInfoEdit &tango);
	int SetTangoInfo(const CTangoInfoEdit &tango, unsigned short no);
	int DeleteTango(const tagTANGO *tango, tagHYOKIMODE &mode);
	int ChangeTango(const tagTANGO *from, const tagTANGO *to, tagHYOKIMODE &mode, unsigned long time);
	void ChgTangoKind(unsigned short no, unsigned long kind);
	int SetLineupInfo(unsigned short no, unsigned long n);
	int GetKakari(tagDICGET *get, unsigned short no);
	int LrnKakari(const tagDICGET *get, unsigned short no);
	int LrnKakari(const tagTANGO *tango);
	int IsUserCmntExist(const tagTANGO *tango, unsigned short &no, tagHYOKIMODE &mode);
	int GetCmntInfo(unsigned short no, CCmntInfo &info);
	int SetCmntInfo(const tagTANGO *tango, tagHYOKIMODE &mode, const CCmntInfo &info);
	void SetLrnToAppend(unsigned short no, unsigned long kind);
	const unsigned char *GetKey() const { return key; }
	void SetBtLinkIndex(unsigned short n) { btLinkIndex = n; }
	void SetAppInfo(unsigned char info) { appInfo = info; }
	void SetHinOrNo(unsigned short no) { hinOrNo = no; }
	void SetContAddr(unsigned short addr) { contAddr = addr; }
	void SetContSize(unsigned short n) { cont.SetContSize(n); }
	unsigned char GetAppInfo() const { return appInfo; }
	unsigned short GetHinOrNo() const { return hinOrNo; }
	unsigned short GetContAddr() const { return contAddr; }
	unsigned short GetContSize() { return cont.GetContSize(); }
	unsigned char GetTgkAndExApp() const { return tgkAndExApp; }
	void SetTgkAndExApp(unsigned char n) { tgkAndExApp = n; }
	unsigned long GetLastError() const { return error; }
	unsigned char GetTangokan() const { return tgkAndExApp & RECORD_TANGOKAN; }
	void SetTangokan(unsigned char n) { tgkAndExApp = (n & RECORD_TANGOKAN) | (tgkAndExApp & RECORD_EXAPP); }
	int IsSameCmntExist(const tagCMNTPAC *pac, unsigned long hinsi, unsigned short no)
	{
		return cont.IsSameCmntExist(pac, hinsi, no);
	}
	int IsSameTango(const tagTANGO *tango, tagHYOKIMODE &mode, unsigned short no)
	{
		return cont.IsSameTango(tango, mode, no, 0);
	}
	int IsSameTangoExist(const tagTANGO *tango, tagHYOKIMODE &mode, unsigned short &no, int single)
	{
		return cont.IsSameTangoExist(tango, mode, no, single, 0);
	}
	int IsSameTangoExist(const unsigned char *yomi, const CTangoInfoEdit &tango, tagHYOKIMODE &mode,
	    unsigned short &no, int single)
	{
		return cont.IsSameTangoExist(yomi, tango, mode, no, single);
	}
	int IsSameUserTangoExist(const unsigned char *yomi, const CTangoInfoEdit &tango, tagHYOKIMODE &mode,
	    unsigned short &no, unsigned short last)
	{
		return cont.IsSameUserTangoExist(yomi, tango, mode, no, last);
	}
	unsigned short GetTangoInfoCtr() const { return cont.GetTangoInfoCtr(); }
	void SetTimeInfo(unsigned short no, unsigned long time) { cont.SetTimeInfo(no, time); }
	void IncOkuriIndex(unsigned short no) { cont.IncOkuriIndex(no); }
	void InitOkuriIndex(unsigned short no) { cont.InitOkuriIndex(no); }
	void SetOkuriNarabi(unsigned short no, unsigned char narabi) { cont.SetOkuriNarabi(no, narabi); }
	int GetHinSowa(unsigned char *sowa) { return cont.GetHinSowa(sowa); }
	const CTangoInfoEdit &GetTangoInfo(unsigned short no) { return cont.GetTangoInfo(no); }
	CTangoInfoEdit *GetTangoInfoPtr(unsigned short no) { return cont.GetTangoInfoPtr(no); }
	int IsLineupInfoExist() const { return cont.IsLineupInfoExist(); }
	unsigned short GetLineupInfo(unsigned long n) const { return cont.GetLineupInfo(n); }
	void SetDelete(unsigned short no) { cont.SetDelete(no); }
	void SetUndelete(unsigned short no) { cont.SetUndelete(no); }
	void SetDelHinsi(unsigned short no, unsigned long hinsi) { cont.SetDelHinsi(no, hinsi); }
	unsigned long GetHinsiCtr(unsigned short no, int single) { return cont.GetHinsiCtr(no, single); }
	int IsDeleted(unsigned short no) { return cont.IsDeleted(no); }
	int IsInvisible(unsigned short no) { return cont.IsInvisible(no); }
	void SetVisible(unsigned short no) { cont.SetVisible(no); }
	unsigned long GetTangoKind(unsigned short no) { return cont.GetTangoKind(no); }
	int CheckKohoMax(const unsigned char *yomi) { return cont.CheckKohoMax(yomi); }
	int IsLrnTango(unsigned short no) { return cont.IsLrnTango(no); }
	int SetCmntInfo(const tagCMNTPAC *pac, unsigned long hinsi, unsigned short no)
	{
		if (!cont.SetCmntInfo(pac, hinsi, no)) {
			error = cont.GetLastError();
			return 0;
		}
		appInfo = cont.GetAppInfo();
		return 1;
	}
	int DeleteCmntInfo(const tagCMNTPAC *pac, unsigned long hinsi, unsigned short no)
	{
		if (!cont.DeleteCmntInfo(pac, hinsi, no)) {
			error = cont.GetLastError();
			return 0;
		}
		appInfo = cont.GetAppInfo();
		return 1;
	}
	int AppendCat(unsigned short no, tagTANGO *key, tagTANGO *target, unsigned char *frontMask,
	    unsigned char *backMask, int copyMask)
	{
		if (!cont.AppendCat(no, key, target, frontMask, backMask, copyMask)) {
			error = cont.GetLastError();
			return 0;
		}
		appInfo = cont.GetAppInfo();
		return 1;
	}
	int DeleteCat(unsigned short no, tagTANGO *key, tagTANGO *target, unsigned char *frontMask,
	    unsigned char *backMask)
	{
		if (!cont.DeleteCat(no, key, target, frontMask, backMask)) {
			error = cont.GetLastError();
			return 0;
		}
		appInfo = cont.GetAppInfo();
		return 1;
	}
	int MergeCat(unsigned short no, const tagCATGET *info, unsigned long kind)
	{
		if (!cont.MergeCat(no, info, kind)) {
			error = cont.GetLastError();
			return 0;
		}
		appInfo = cont.GetAppInfo();
		return 1;
	}
	int SearchWord(tagTANGO *tango, unsigned char *hinsiTbl, unsigned long *kosu, tagHYOKIMODE &mode, int &result)
	{
		if (!cont.SearchWord(tango, hinsiTbl, kosu, mode, result)) {
			error = cont.GetLastError();
			return 0;
		}
		appInfo = cont.GetAppInfo();
		return 1;
	}

private:
	/* The reading, ended by DIC_YOMI_END and a zero. */
	unsigned char key[34];
	unsigned short btLinkIndex;
	unsigned char appInfo;
	unsigned char tgkAndExApp;
	unsigned short hinOrNo;
	unsigned short contAddr;
	CDicContEdit cont;
	unsigned long error;
};

#endif
