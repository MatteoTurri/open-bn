/*
 * CTangoInfoEdit: a word (tango) of a record. In the dictionary it has these parts, in this order:
 *
 *   the size of the written form (hyoki) in bytes, and the written form in UCS-2 with the high byte first. Size 0: it
 *   is the reading in katakana; size 1: it is the reading in hiragana, and the byte after the size is 0
 *   the parts of speech (CDicHinsi), infoTbl, infoTbl2
 *   what the bits of infoTbl say (TANGO_*, from TANGO_CHAR on), then what those of infoTbl2 say (TANGO2_*), each in the
 *   order of its bits, from the highest
 */

#ifndef ATOK12ENGINE_TANGOINFOEDIT_H
#define ATOK12ENGINE_TANGOINFOEDIT_H

#include "dichinsi.h"
#include "cmntinfo.h"
#include "kugiriinfo.h"
#include "catinfo.h"
#include "imiget.h"
#include "tango.h"

/* infoTbl: how the word came in the dictionary, and what follows. A word of the system is neither APPENDED nor AUTO. */
const unsigned char TANGO_APPENDED = 0x80;
const unsigned char TANGO_LEARNT = 0x40;
const unsigned char TANGO_AUTO = 0x20;
const unsigned char TANGO_CHAR = 0x10;
const unsigned char TANGO_OKURI = 8;
const unsigned char TANGO_TIME = 4;
const unsigned char TANGO_BUNYA = 2;
const unsigned char TANGO_IMI = 1;
/* infoTbl2: the longer parts. */
const unsigned char TANGO2_SYSTEM_KYOKI = 0x80;
const unsigned char TANGO2_USER_KYOKI = 0x40;
const unsigned char TANGO2_SYSTEM_CMNT = 0x20;
const unsigned char TANGO2_USER_CMNT = 0x10;
const unsigned char TANGO2_KUGIRI = 8;
/* One bit for each of the parts that the engine only keeps (ext). */
const unsigned char TANGO2_EXT1 = 4;
const unsigned char TANGO2_EXT2 = 2;
const unsigned char TANGO2_EXT3 = 1;
/*
 * charInfo: TANGO_CHAR_HNZN if the written form has characters that exist in two widths; if some are not in JIS X 0208
 * or in Shift JIS, also the high byte of the KIND_* (issonant.h) of all. No code uses TANGO_CHAR_NOT_JIS.
 */
const unsigned char TANGO_CHAR_HNZN = 8;
const unsigned char TANGO_CHAR_NOT_JIS = 0x40;

/* The flag of the first byte of a size that takes two bytes. */
const unsigned short TANGO_SIZE_LONG = 0x80;
/* The bits of the argument okuri for the form with okurigana that was given, from 1 on. */
const unsigned short TANGO_OKURI_MASK = 0xC000;
#define TANGO_OKURI_FORM_SHIFT 14

const int TANGO_EXT_KOSU = 3;
/* The place of the first form in okuri[TANGO_OKURI_NARABI]. */
const int TANGO_OKURI_SHIFT = 6;
const int TANGO_HINSI_SIZE = 0xE;
const int TANGO_OKURI_KOSU = 3;
const int TANGO_CHAR_SHIFT = 8;

/* tagTANGO::kind: all the kinds of words. */
#define TANGO_KIND_ALL (TANGOKIND_SYSTEM | TANGOKIND_USER | TANGOKIND_AUTO)

/* okuri[]: the places of the kana that a form does not have, and the forms in the order in which they are offered. */
#define TANGO_OKURI_PLACE 0
#define TANGO_OKURI_NARABI 1
#define TANGO_OKURI_SIZE 2

/* What GetAppInfo() tells of a word; 0x01 is APPINFO_KAKARI. */
#define APPINFO_USER_CMNT 0x02
#define APPINFO_USER 0x04
#define APPINFO_USER_KYOKI 0x08
#define APPINFO_IMI 0x10 /* also a word with TANGO2_SYSTEM_KYOKI */
#define APPINFO_KUGIRI 0x18 /* the bits of APPINFO_USER_KYOKI and APPINFO_IMI together */
#define APPINFO_BUNYA_1 0x20
#define APPINFO_BUNYA_2 0x40
#define APPINFO_SYSTEM_CMNT 0x80

struct tagDICGET;
struct tagHYOKIMODE;

class CTangoInfoEdit {
public:
	CTangoInfoEdit();
	~CTangoInfoEdit();
	int Init();
	int Copy(const CTangoInfoEdit &src);
	/*
	 * 0 if the words are the same, -1 if they are different; with single also 1, if the parts of speech of one
	 * include those of the other.
	 */
	int Compare(const unsigned char *yomi, const CTangoInfoEdit &other, tagHYOKIMODE &mode, int single);
	/*
	 * Adds what the word does not have; an empty word becomes a copy of src, whatever the arguments. withSystem:
	 * with the words of the system that go with it (kyoki). userOnly: without the fields, the meanings, the
	 * comments of the system and the division.
	 */
	int Merge(const CTangoInfoEdit &src, int withSystem, int userOnly);
	int SetHyoki(const unsigned short *src, unsigned short len);
	int SetHyokiData(const unsigned char *src, unsigned short &pos);
	int SetHinsiData(const unsigned char *src, unsigned short contSize, unsigned short &pos);
	/* The form of the dictionary file; pos: the length of the data. */
	int SetTangoData(const unsigned char *src, unsigned short contSize, unsigned short &pos);
	int GetTangoData(unsigned char *dst, unsigned short &pos);
	unsigned short GetDataSize();
	/* APPINFO_BUNYA_*. */
	unsigned long GetBunyaKind() const;
	int SetKugiriInfo(const tagKGRINF *info);
	/* sameKind: set to 1 if the kind is the same too. */
	int IsSameTango(const tagTANGO *tango, tagHYOKIMODE &mode, int single, int *sameKind);
	int SetTangoInfo(const tagTANGO *tango);
	/* autoKind: AUTOKIND_*. */
	void SetTangoKind(unsigned long kind, unsigned long autoKind);
	int GetCmntInfo(tagCMNTGET *get, unsigned char *anl, unsigned short &pos, tagHYOKIMODE &mode, int &found);
	int GetCmntInfo(tagCMNTPAC *pac, unsigned long hinsi, unsigned short &pos, int &end);
	int SetCmntInfo(const tagCMNTPAC *pac, unsigned long hinsi);
	int DeleteCmntInfo(const tagCMNTPAC *pac, unsigned long hinsi);
	int IsCmntInfoExist(unsigned long hinsi) const;
	int IsSameCmntExist(const tagCMNTPAC *pac, unsigned long hinsi) const;
	/* TANGOKIND_SYSTEM, TANGOKIND_USER, or TANGOKIND_AUTO for a word that the engine registered. */
	unsigned long GetTangoKind() const;
	/* okuri: with OKURI_ANY the form to take (TANGO_OKURI_MASK), or 0 for the next one, that is set there. */
	int GetHyoki(const unsigned char *yomi, unsigned short *hyoki, tagHYOKIMODE &mode, unsigned long &okuri);
	void ChgOkuri(unsigned long okuri, unsigned char place, unsigned short *hyoki);
	int GetInfo(tagDICGET *get, tagHYOKIMODE &mode);
	void GetInfo(tagIMIGET *imi, tagCATGET *cat);
	/* Whether the word has one of the parts of speech. */
	int IsNeeded(const unsigned char *anl);
	/* Makes a form with okurigana (from 1 on) the first one. */
	void SetOkuriNarabi(unsigned char narabi);
	/* Makes of src the word that is learnt, how it is written and its parts of speech; this one must be empty. */
	int MakeAppendTango(const CTangoInfoEdit &src);
	void SetTimeInfo(unsigned long time);
	void SetDelHinsi(unsigned long hinsi);
	void DeleteKugiriInfo();
	int ChgHinsiNo(unsigned long hinsi);
	/* kind: the high half is the AUTOKIND_*. */
	void ChgTangoKind(unsigned long kind);
	/* APPINFO_*. */
	unsigned char GetAppInfo() const;
	int SetHinsiAnl(const unsigned char *anl);
	int AppendCat(tagTANGO *key, tagTANGO *target, unsigned char *frontMask, unsigned char *backMask, int copyMask);
	int DeleteCat(tagTANGO *key, tagTANGO *target, unsigned char *frontMask, unsigned char *backMask);
	int LrnCat(const tagGAKTGT *tgt, const tagGAKINF *inf);
	int MergeCat(const tagCATGET *info, unsigned long kind, int copyMask);
	void SetVisible();
	unsigned long GetHyokiSize(const unsigned char *yomi);
	int GetCmntInfo(CCmntInfo &info);
	int SetCmntInfo(const CCmntInfo &info);
	void SetLrnToAppend(unsigned long kind);
	int CompareHyoki(const unsigned char *yomi, const CTangoInfoEdit &other, tagHYOKIMODE &mode);
	int ChgHyoki(const unsigned char *yomi, const unsigned short *hyoki);
	void DeleteUserCmnt();
	unsigned short GetHyokiSize() const { return hyokiSize; }
	unsigned long GetBunyaSize() const { return bunyaSize; }
	const CKugiriInfo *GetKugiriInfo() const { return kugiriInfo; }
	unsigned long GetAutoKind() { return hinsi.GetAutoKind(); }
	unsigned char GetTngInfoTbl2() const { return infoTbl2; }
	int GetKugiriInfo(tagKGRINF *info) const { return kugiriInfo->GetKugiriInfo(info); }
	unsigned long GetTimeInfo() const { return infoTbl & TANGO_TIME ? timeInfo : 0; }
	unsigned short GetTangoInfoSize() const { return size; }
	/* single: without the parts of speech that are deleted. */
	int GetHinsiAnl(unsigned char *anl, int single) { return hinsi.GetHinsiAnl(anl, single); }
	unsigned long GetLastError() const { return error; }
	unsigned long GetHinsiCtr(int single) { return hinsi.GetHinsiCtr(single); }
	unsigned long GetHinsiNo(unsigned long n, int single) { return hinsi.GetHinsiNo(n, single); }
	int IsKugiriInfoExist() const { return (infoTbl2 & TANGO2_KUGIRI) != 0; }
	int IsKyokiExist() const { return (infoTbl2 & (TANGO2_SYSTEM_KYOKI | TANGO2_USER_KYOKI)) != 0; }
	const unsigned char *GetKugiriBackYomi() const { return kugiriInfo->GetBackYomi(); }
	const unsigned char *GetKugiriBackHinsi() const { return kugiriInfo->GetBackHinsi(); }
	unsigned char GetKugiriBackHyokiLen() const { return kugiriInfo->GetBackHyokiLen(); }
	int IsLrnTango() { return (infoTbl & TANGO_LEARNT) != 0; }
	int IsInvisible() { return hinsi.IsInvisible(); }
	void IncOkuriIndex() { okuriIndex++; }
	void InitOkuriIndex() { okuriIndex = 0; }

private:
	/* The size of the word in the record. */
	unsigned short size;
	unsigned short hyokiSize;
	unsigned short *hyoki;
	CDicHinsi hinsi;
	unsigned char infoTbl;
	unsigned char infoTbl2;
	unsigned char charInfo;
	unsigned char okuri[TANGO_OKURI_SIZE];
	unsigned long okuriIndex;
	unsigned long timeInfo;
	unsigned char *imi;
	unsigned long imiSize;
	unsigned char *bunya;
	unsigned long bunyaSize;
	CCmntInfo *systemCmnt;
	CCmntInfo *userCmnt;
	CKugiriInfo *kugiriInfo;
	/* Parts that the engine only keeps. */
	struct {
		unsigned long size;
		unsigned char *data;
	} ext[TANGO_EXT_KOSU];
	unsigned long error;
	CCatInfo catInfo;
};

#endif
