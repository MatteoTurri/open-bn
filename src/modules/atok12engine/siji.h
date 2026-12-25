/*
 * CSiji: the words that point to another one before them (siji: "this", "that"). It looks for the word that they stand
 * for (senkousi, the antecedent) and uses it in their place to choose the written form of the word after them.
 */

#ifndef ATOK12ENGINE_SIJI_H
#define ATOK12ENGINE_SIJI_H

#include "hinsianl.h"
#include "htbl2.h"
#include "ringshort.h"
#include "puchar.h"
#include "bunsetudata.h"
#include "ringbunsetu.h"

class CAnalysis;
class CConvertEngine;
struct IMI_INF;
struct KHSUB;
struct KYO_TBL;
struct TANGO_INF;

/* CSiji::catKind: CAnalysis is to see the antecedent in place of the pointing word (SIJICAT_DAIKOU of constsiji.h) */
#define SIJIFLAG_SWAPPED 0x08

/* CSiji::state: the word of bunsetuDaian (daian = alternative). The searches only go up to 1. */
#define SIJISTATE_SHORT_DAIAN 2

/* GetSijisiType() */
#define SIJISI_NONE 0
#define SIJISI_RENTAI 1 /* "kono": it modifies the noun after it (rentai) */
#define SIJISI_MEISI 2  /* "kore": it is a noun (meisi) */

#define SIJI_TOTEN_SIZE 30
#define SIJI_YOMI_SIZE 60
#define SIJI_HYOKI_SIZE 132 /* bytes */

class CSiji {
public:
	CSiji(const CConvertEngine *engine, CAnalysis *analysis);
	/* Examines all the phrases that can change. */
	int Entry();
	int Main();
	/* SIJISI_*, from the written form of the word and the reading of what is attached to it. */
	int GetSijisiType(CPUChar word, CPUChar fuzo);
	/* Puts in CAnalysis the part of the sentence between two commas (touten) that has the phrase. */
	void SetTotenFromTo(short no);
	/* A pointing word of each kind. Nothing reads what they return. */
	short RentaiMain(short no);
	short MeisiMain(short no);
	/* Whether the word of se is in a category already, not counting the one with the pointing word si. */
	int CheckCat(short si, short se);
	/* The predicate whose word can have a category with the one that a noun stands for, or -1. */
	int GetKkrSyoForMeisiKeitai(short no);
	int CheckKkrSyoForMeisiKeitai(short si, short se);
	/* The same, but a predicate with two phrases that go with it. */
	int GetKakuSyoForMeisiKeitai(short no);
	int MatchSenkousiForKanzenIcchi();
	/* Looks for the antecedent, sentence by sentence going back. */
	int SetSenkousiAreaForRentaiKeitai();
	/* Looks for it among the phrases from `start` to `end` - 1, bunCount sentences before. */
	int MatchSenkousiForRentaiKeitai(const CRingShort &start, const CRingShort &end, short bunCount);
	int SetSenkousiAreaForMeisiKeitai();
	int MatchSenkousiForMeisiKeitai(const CRingShort &start, const CRingShort &end, short bunCount);
	/* SIJICAT_*: whether the phrase `no` is the antecedent of the word `stem`. */
	int CatKanzenIcchi(const CRingShort &no, const CPUChar &stem, const unsigned char (&hinsi)[16]);
	int CatBubunIcchi(const CRingShort &no, const CPUChar &stem, const unsigned char (&hinsi)[16]);
	int CatJouigoKaigo(const CRingShort &no, const CPUChar &stem, const unsigned char (&hinsi)[16]);
	/* The name of a place has to end with the word itself: "shi" (city) only for "...-shi". */
	int CheckCity(const CPUChar &name, const CPUChar &word, unsigned short imi);
	void GetTangoInfoFromKyo(TANGO_INF &tango, const unsigned char *buf, const KYO_TBL &kyo);
	/* Gives the word to the phrase indexSe. */
	int CatGenteiSiji(const TANGO_INF &tango, const unsigned char (&hinsi)[16]);
	int CatDaikouSiji(const CRingShort &no);
	/* Whether a noun can stand for a word with these meanings. */
	int IsImiMeisiKeitai(const IMI_INF &imi);
	/* Makes the phrase that takes the place of the pointing word. */
	int MergeSenkousiSijisi();
	/* The words of the dictionaries with this reading: GetHyokiFromDic() gives the next one, or -1. */
	void InitYomiOfDic(const CPUChar &yomi);
	short GetHyokiFromDic(CPUChar &hyoki, unsigned char (&hinsi)[16], IMI_INF &imi);
	void GetTangoInfoFromDic(TANGO_INF &tango);
	/* Finds where the clauses of a sentence end: totenPos. */
	int SetTotenPos(short start, short end);
	short GetNumOfToten(short no);
	/* The second candidate for the next examination: into the members of CConvertEngine for bunsetuDaian. */
	void SepOutKohoAgn2();
	int SepSftAgn2SelectKohoB(short *no, KHSUB *koho);
	/* Puts a mark before a written form: it is not the one of the text. */
	int InsertSharpInHyoki(unsigned short *hyoki);
	int CheckRentaiKeitai(const unsigned char (&hinsi)[16]);
	CPUChar GetKanaString(short no);
	CPUChar GetKanaAttribute(short no);
	CPUChar GetMentionString(short no);
	/* daian: 0 = the word of the phrase, 1 = bunsetu2, 2 = bunsetuDaian */
	HTBL2 *GetWordInfo(short no, short daian);

	int HinTaigen(const unsigned char (&hinsi)[16]) { return hinsi[HINANL_POS_MEISHI]; }
	CRingBunsetuBuf *GetSenkouBuf() { return &buf; }
	int IsRunning() { return running; }
	short IsSwapped_SiAndSe() { return catKind & SIJIFLAG_SWAPPED; }
	int IsGettingShortDaian() { return state == SIJISTATE_SHORT_DAIAN; }
	short GetIndexSi() { return indexSi; }
	HTBL2 *GetInfoK() { return &infoK; }
	short GetYomiK(unsigned char **str)
	{
		if (str)
			*str = yomiK;
		return yomiK.GetLen();
	}
	short GetAtrK(unsigned char **str)
	{
		if (str)
			*str = attrK;
		return attrK.GetLen();
	}
	short GetHyokiK(unsigned short **str)
	{
		if (str)
			*str = hyokiK;
		return hyokiK.GetLen() / 2;
	}
	short GetCatDistance() { return indexSe - indexSi; }

private:
	/* The pointing words that modify a noun, one row for each of SIJITYPE_*, and what must follow them. */
	static unsigned short *m_ppwzRentaiSijisi_JiHyoki[];
	static unsigned char *m_ppszRentaiSijisi_FzYomi[];
	/* The same for those that are nouns. */
	static unsigned short *m_ppwzMeisiSijisi_JiHyoki[];
	/* The words after them that are not examined. */
	static unsigned char *m_ppszRentai_Ignore_Yomi[];
	static unsigned char *m_ppszMeisi_Ignore_Yomi[];
	/* The meanings (imi) that a noun does not stand for. */
	static unsigned short m_pusMeisi_Ignore_Imi[];

	short dicNum; /* the words that GetHyokiFromDic() has given */
	const CConvertEngine *engine;
	CAnalysis *analysis;
	CRingBunsetuBuf buf;
	int running;
	short catKind;  /* SIJICAT_*: the way that has found the antecedent */
	short catKinds; /* the ways to try */
	short state; /* the word of indexSe that is examined: the `daian` of GetWordInfo() */
	short indexSi; /* the phrase of the pointing word */
	short indexSe; /* that of the word that goes with it */
	short indexOther; /* SIJIKEITAI_KAKU_X, _Y: the third one */
	short keitai; /* SIJIKEITAI_* */
	/* The words between the pointing word and its noun: nouns alone, and those that modify one (rentai). */
	short meisiNum;
	short rentaiNum;
	CPUChar yomiSe; /* the reading of indexSe */
	CBunsetuData *senkousi; /* the antecedent */
	short totenPos[SIJI_TOTEN_SIZE]; /* where the clauses of the sentence end, then -1 */
	/* The antecedent with the attached words of the pointing word. */
	unsigned char yomiKBuf[SIJI_YOMI_SIZE];
	CPUChar yomiK;
	unsigned char attrKBuf[SIJI_YOMI_SIZE];
	CPUChar attrK;
	unsigned char hyokiKBuf[SIJI_HYOKI_SIZE]; /* UCS-2 */
	CPUChar hyokiK;
	HTBL2 infoK;
};

#endif
