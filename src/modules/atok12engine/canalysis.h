/*
 * CAnalysis: the analysis of a reading, which finds the phrases, the words and their written forms.
 */

#ifndef ATOK12ENGINE_CANALYSIS_H
#define ATOK12ENGINE_CANALYSIS_H

#include "agnbunsetu.h"
#include "anltbl.h"
#include "atokdic.h"
#include "cattbl.h"
#include "cconvertengine.h"
#include "kohotbl.h"
#include "except.h"
#include "fuzo.h"
#include "fuzoout.h"
#include "htbl2.h"
#include "recchg.h"
#include "tangoinf.h"

struct BUN_EACH_INFO;
struct BUN_INF;
struct BUN_JIKOHO_TBL;
class CAtokDic;
class CBunsetu;
class CCmntManager;
class CConvertEngine;
class CGoyouCmntData;
class CKanaCmntData;
class CManager;
class CSiji;
struct HTBL;
struct KAKKO_CNV;
struct REC_CHG;
struct REP_TBL;
struct tagCATGET;
struct tagCMNTGET;
struct tagDICGET;
struct tagGAKINF;
struct tagGAKTGT;
struct tagIMIGET;
struct tagKGRINF;
struct tagPRONOUN;
struct tag_GAK_PAR;
struct tag_KEITAISO;
struct tag_ROMAKANA;

/* CAnalysis::dicGetCall: what DicGet() looks for. The reading is findYomi. */
#define DICCALL_HINSI 1 /* the parts of speech (hinsi) of all the words, in dicHinsi */
#define DICCALL_TANGO 2 /* the best word with the parts of speech of findHinsiMask */
#define DICCALL_EXIST 6 /* only whether there is a word; nothing asks for it */
#define DICCALL_BUN_FIRST 7 /* the first word of a reading, whatever its parts of speech */
#define DICCALL_BUN_NEXT 8 /* the word after the one that was found */
#define DICCALL_KAKARI 9 /* the parts of speech of the word learnt after another one (kakari) */
#define DICCALL_HYOKI 10 /* as DICCALL_TANGO, but with the written form of HyokiMatch() */
#define DICCALL_REPLACE 11 /* as DICCALL_TANGO, but with the written form of HyokiMatchReplace() */

#define DICYOMI_MAX 32 /* characters of the reading of a word */

/* AtrCheck(): which characters of the word have the attribute */
#define ATRCHK_ALL 1
#define ATRCHK_HEAD 2 /* only the first ones */
#define ATRCHK_NONE -1
#define ATRCHK_MIXED -2 /* one that comes after a character without it */

/* The step of KohoMake(). */
#define KOHOMAKE_WORD 1 /* the word that the dictionaries have given: dicHinsi */
#define KOHOMAKE_GOBI 2 /* the ending of the candidate kohoCur: katuGobi */

#define PICKLEN_ANY 100 /* PickHyoki(): a candidate of any length */

/* The mode of SetDicHin(): the parts of speech that are looked for. */
#define DICHIN_ALL 0   /* those of the candidate */
#define DICHIN_GROUP 1 /* of these, those of a group, KKRHIN_* */
#define DICHIN_KEEP 2  /* those that findHinsiMask has already */

#define SUBKOHO_GROUP 15

/*
 * CAnalysis::ParaKinshiSet(): what comes before a phrase, that says which words are looked for first and which ones are
 * forbidden (kinsi). It is the low byte of the result; the high one is the kakari of the phrase before.
 */
#define KINSHI_NONE 0
#define KINSHI_RENYOU 1 /* a phrase that modifies a verb or an adjective */
#define KINSHI_MEISHI 2 /* a noun or its suffix */
#define KINSHI_SUUSI 3  /* a numeral */
#define KINSHI_RENTAI 4 /* a phrase that modifies a noun */
#define KINSHI_FUKUGO 5 /* anything: compound words are converted */

/* CAnalysis::affix, CKohoCommon::affix */
#define AFFIX_SETTOGO 0x0F /* SETTOGO_*, the prefix */
#define AFFIX_SUUSI 0xF0   /* a numeral */

#define KOHO_GROUP 32 /* the candidates of a phrase */

/* The mode of sepainit(). */
#define SEPAINIT_ALL 0
#define SEPAINIT_KAKARI 1 /* only sets kakari and route of the phrase before */
#define SEPAINIT_MEISHI 3 /* the phrase before is a noun */
#define SEPAINIT_NONE 4

/* The result of sepamain(): one or more bits. */
#define SEPRES_BUNSETU 0x02 /* there is a phrase: CConvertEngine::outHyoki */
#define SEPRES_BUNYA 0x08   /* SepBunyaCall() is to be called */
#define SEPRES_AFFIX 0x10   /* the phrase after this one is only a prefix or a numeral; nothing reads it */
#define SEPRES_END 0x20     /* there is nothing more in the reading */
#define SEPRES_REC 0x40     /* SepRecover() is to be called */
#define SEPRES_AGAIN 0x80   /* SepAgain() is to be called */

/* CAnalysis::jumpState: where the key that looks for the mistakes has put the cursor. */
#define JUMPSTATE_END 0
#define JUMPSTATE_MISTAKE 1
#define JUMPSTATE_TOP 2

/* The mode of SepProofRead() (kousei = proofreading): what to do with the phrase `no`. */
#define PRF_CHECK_ALL 1 /* look for what to show, in all the phrases */
#define PRF_CHECK 2     /* look for what to show, from this phrase on */
#define PRF_CORRECT 3   /* write the right form in the text */
#define PRF_UNDO 4      /* take the correction back */
#define PRF_SET_INFO 5  /* write what the phrase before is in the parts of speech of a word to be learnt */
#define PRF_JUMP_POS 6  /* put the cursor on a verb without its "ra" or on a wrong style: ProofReadJumpPos() */
#define PRF_ALIGN_ALL_KAKKO 7 /* give the two brackets (kakko) of each pair the same form */
#define PRF_ALIGN_KAKKO 8     /* give the bracket that goes with that of this phrase its form */

#define HYOKI_LEN_MAX 80 /* characters of the written form (hyoki) of a phrase */

/* Nothing uses the pad_ fields, but they are part of the layout. */
class CAnalysis {
public:
	int AgnChgKkrMain();
	int AgnChgKakuMain();
	int AgnChgKakari(short no, short uke, unsigned char *yomi, unsigned char *yomiAttr, KHSUB *koho, CAT_KH *cat,
	    short kohoNo);
	int AgnChgUke(short kakari, short no, unsigned char *yomi, unsigned char *yomiAttr, KHSUB *koho, CAT_KH *cat,
	    short kohoNo);
	void AgnChgKohoReverse(short no);
	void AgnChgMention(short no, unsigned short *hyoki, short oldSize, short newSize);
	void AgnChgCat(short no, CAT_KH *cat, unsigned char set);
	void AgnChgWordInfo(short no, CAT_KH *cat, short hyokiSize);

	int AgnChkKkrJosi(short start, short end, unsigned long josi);
	int AgnChkImiHumanAll(short no);
	int AgnChkNextWord(short kakari, short uke);
	int AgnChkDosiNotRentai(short kakari, short uke);
	int AgnChkNonExistDosi(short start, short end);
	int AgnChkYogenType(KHSUB *koho, unsigned char *yomi);
	int AgnChkDosiYomiRenzoku(short kakari, short uke);
	int AgnChkRejectReigaiYomi(short no, short koho);

	short AgnGetKanaString(short no, unsigned char **str);
	short AgnGetKanaAttribute(short no, unsigned char **attr);
	short AgnGetMentionString(short no, unsigned short **str);
	HTBL2 *AgnGetWordInfo(short no);
	unsigned char AgnGetCatState(short no);
	unsigned char AgnGetCatPos(short no);

	int AgnKakuMain();
	int AgnKakuMatMain(short x, short y, short uke);
	void AgnKakuMatInit(short x, short y, short uke);
	int AgnKakuGetKakari();
	int AgnKakuGetKakariX();
	int AgnKakuGetKakariY();
	int AgnKakuGetUke();
	int AgnKakuGetImi(short no, short group);
	int AgnKakuMatBunsetu();
	int AgnKakuMatUnitMain(short *pos);
	int AgnKakuMatUnitSub(unsigned char condX, short listX, unsigned char condY, short listY);
	int AgnKakuMatZok(unsigned char cond, short list, short imi, short start);
	int AgnKakuMatZokNothing(short list, short start);

	int AgnKkrMain();
	int AgnKkrLocal();
	int AgnKkrChkLocal(short kakari, short uke);
	int AgnKkrGlobal();
	int AgnKkrMatMain(short kakari, short uke);
	int AgnKkrMatSub();
	void AgnKkrMatInit(short kakari, short uke);
	int AgnKkrGetKakari();
	int AgnKkrGetUke();
	int AgnKkrMatBunsetu();
	int AgnKkrMatHyoki(CAT_LOC *a, CAT_LOC *b);

	int SepAgain();
	int AgnScopeMain();
	int AgnScopeNonActive();
	int AgnScopeActive();

	void AgnSetBunsetuPos();
	void AgnSetBunsetuInfo();
	void AgnSetKugiri(short no, HTBL2 *info, unsigned char *yomi, short len);
	void AgnSetKakari(short no, HTBL2 *info, unsigned char *yomi, short len);
	void AgnSetKakariEx(short no, unsigned char *yomi, short len);
	void AgnSetUke(short no, HTBL2 *info, unsigned char *yomi, short len);
	void AgnSetUkeEx(short no);
	void AgnSetCatPos(short no);
	void AgnSetKkrJosi(short no, HTBL2 *info, unsigned char *yomi, short len);
	int AgnSetYogenPos(short *pos, short *pos2, short start, short end);
	int AgnSetTotenPos(short start, short end);
	int AgnSetChkYomiKeiyodosi(unsigned char *yomi, short len);
	int AgnSetChkYomiJosiNo(short no, HTBL2 *info, unsigned char *yomi, short len);
	int AgnSetUkeChkYomi(short no, HTBL2 *info, unsigned char *yomi, short len);
	int AgnSetUkeChkLen(short no, HTBL2 *info, unsigned char *yomi, short len);

	int BunDicSearchSetInfo(BUN_EACH_INFO *info, short stemKind);
	int BunDicSearch(short no);
	int BunDicSeekJikoho(BUN_EACH_INFO *info, unsigned char *bunyaNo, short stemKind);
	int BunDicGetJikoho(BUN_EACH_INFO *info, short stemKind);
	int BunDicSeekAmongExistingJikoho(BUN_EACH_INFO *info, unsigned char *bunyaNo);
	int BunDicChkTangoHinsi();
	void BunDicSetJikohoInfo(BUN_JIKOHO_TBL *jikoho);
	int BunDicChgMentionInfo(BUN_EACH_INFO *info);
	int BunDicChgMention(short size, unsigned short *hyoki, short no, short fuzoDiff);
	void BunDicChgWordInfo(BUN_EACH_INFO *info, short fuzoDiff);

	void SepBunyaCall();
	int SepBunyaMain();
	void BunInitBunConv();
	void BunDelJikoho();
	int BunShiftEachInfo();
	int BunSetPosState(BUN_EACH_INFO *, short);
	void BunInitBunEachInfo(BUN_EACH_INFO *);
	int BunChkYomi(BUN_EACH_INFO *);
	int BunChkStemLen(BUN_EACH_INFO *);

	int BunNormalMain();
	int BunNmlGetCurrentBunNo(unsigned char *);
	int BunNmlChkPreBunsetu();
	int BunNmlExamDefaultHyoki(BUN_INF *, unsigned char *);
	int BunNmlChkDefaultHinsi(BUN_EACH_INFO *);
	int BunNmlDicSeekDefaultStem(BUN_EACH_INFO *, unsigned char *);
	int BunNmlDicSeekChangedStem(BUN_EACH_INFO *, unsigned char *);

	int BunNumeralMain();
	int BunNumChkProperty();
	int BunNumDecideSuusishu();
	unsigned char BunNumDecideBunyaNo();
	int BunNumMatch();
	int BunNumMatchDefault();
	int BunNumChkJikoho();
	int BunNumMatchJikoho();
	int BunNumExchangeKoho();
	unsigned char BunNumChkHinsi(BUN_EACH_INFO *);
	int BunNumChkMiddleProperty(BUN_EACH_INFO *);
	int BunNumChkEachProp(BUN_EACH_INFO *, unsigned char);
	short BunNumChkSuusishu(unsigned char *);
	int BunNumExamJikoho(BUN_EACH_INFO *);
	int BunNumChkEachBunsetu(BUN_EACH_INFO *);
	unsigned char BunNumChkBunyaNo(unsigned char *, unsigned char);
	short BunNumCollectBunno(unsigned char *);

	int BunParallelMain();
	int BunPrlChkProperty();
	int BunPrlChkKoyuSeiMei();
	int BunPrlChkDefaultHinsi(BUN_EACH_INFO *);
	int BunPrlChkMiddleProperty(BUN_EACH_INFO *, short);
	int BunPrlMatch();
	int BunPrlMatchDefaultKoho();
	int BunPrlDicGet(BUN_EACH_INFO *);
	int BunPrlMatchJikoho(BUN_EACH_INFO *, BUN_EACH_INFO *);
	int BunPrlDicSearch(BUN_EACH_INFO *, BUN_INF *);

	void SetBunyaDataMain();
	void BunSetStockBunyaData();
	void BunSetSumTotalBunyaData();
	void BunSetSetNmlBunyaNo();
	void BunSetInitWideScope();
	void BunSetNumBunyaRireki(unsigned char);

	int CatChkMeisi(unsigned char *);
	int CatChkSt(unsigned char *);
	int CatChkSp(unsigned char *);
	int CatChkMeisiZok(unsigned long);
	int CatChkMeisiLocX(unsigned long);
	int CatChkMeisiLocY(unsigned long);
	int CatChkMeisiFuzokugo(unsigned long, short);
	int CatChkMeisiReject(unsigned char *);
	int CatChkYogen(unsigned long);
	int CatChkYogenRentai(short);
	int CatChkYogenHinsi(unsigned char *);
	int CatChkYogenFuzokugo(unsigned long, unsigned long *);
	short CatChkYogenDosi(unsigned long);
	int CatChkYogenKeiyo();
	int CatChkYogenReject(unsigned long);
	int CatChkDefaultHyokiZok();
	int CatChkJosiLimitZok();
	int CatChkRenzokuMoji();

	int CatChkRensetu();
	int CatChkRinsetu();
	int CatChkJojutu(unsigned char *, unsigned char *);
	int CatChkImiHumanAll(short);
	short CatChkFuzokugoLen(short side);
	int CatChkFuzokugoLoc(unsigned char **, short *, short);
	int CatChkLenReject(KHSUB *, KHSUB *, short);
	int CatChkLenDicGet();
	int CatChkYomiRejectX(unsigned char, unsigned char, KHSUB *);
	int CatChkYomiRejectY(unsigned char, unsigned char);
	int CatChkYomiYogenMode(unsigned char *, short, short);
	int CatChkYomiYogenKibo(unsigned char *, short);
	int CatChkYomiYogenTeido(unsigned char *, short);
	int CatChkYomiYogenKekka(unsigned char *, short);
	int CatChkYomiYogenSahenKano(unsigned char *, short);
	int CatChkYomiSahenSeigen(short);
	int CatChkYomiKeiyodosi(short);
	unsigned long CatChkYomiJosi(unsigned char *str, short len);
	unsigned long CatChkYomiAgnJosi(unsigned char *str, short len);
	short CatChkMemCmp(unsigned char *a, unsigned char *b, short len);

	int CatChkGakMain(unsigned long);
	int CatChkGakRentai(unsigned long);
	int CatChkGakYogen(unsigned long);
	int CatChkGakTaigen(unsigned long);
	void CatChkUsrHin(unsigned char *, unsigned char);
	int CatChkGakHin(unsigned char *, const unsigned char *);

	int CatDicKoho();
	int CatDicTango();
	int CatDicKyoki(short);
	int CatDicGet(tagIMIGET *, tagCATGET *, short, short);
	int CatDicHyokiMatch(short, const tagDICGET *);
	int CatDicIsNormalCat();
	int CatDicSetYomi(unsigned char **);
	void CatDicGetBase(tagDICGET *);
	void CatDicGetHin(unsigned char *);
	int CatDicGetImi(tagIMIGET *);
	void CatDicProNounImi();
	void dCopyBtoWMemory(unsigned short *, unsigned char *, unsigned long);

	int CatGetResult(short);
	void CatGetKyoTbl2CatKh(CAT_KH *cat, const KYO_TBL *kyo, const KYO_TBL *pair);
	void CatGetKyoTbl2CatNew(CAT_NEW *, const KYO_TBL *, const KYO_TBL *);
	int CatGetChkFukugoHenkan();
	void CatGetDefaultHyokiB(short, short);
	void CatGetDefaultHyokiC(short);
	int CatGetAnsKoho(short);
	short CatGetTngLen(short);
	void CatGetTmpTngNum();
	int CatGetCatEnableC(short);
	void CatGetLoc(CAT_LOC *loc, short no);

	void CatSelMain();
	int CatAC_APRE();
	int CatBC_BNOT();
	int CatBC_APRE_BNOT_ABNG();
	int CatBC_AFIX_BNOT_ABNG();
	int CatBC_ANOT_BNOT_ABNG();
	int CatBC_AFIX_BTMP_ABOK();
	void CatBC_BTMP_Forward();
	void CatBC_BTMP_Backward();
	int CatAB_AFIX_BTMP_ABOK();
	int CatAB_APRE_BNOT_ABNG();
	int CatAB_AFIX_BNOT_ABNG();
	int CatAB_ANOT_BNOT_ABNG();
	int CatAC_APRE_BNOT_ABNG_BCNG();
	int CatAC_AFIX_BNOT_ABNG_BCNG();
	int CatAC_ANOT_BNOT_ABNG_BCNG();

	int CatMatMainNormal();
	int CatMatMainSpecial();
	int CatMatBC(short);
	int CatMatAC(short);
	int CatMatA(KHSUB *, short);
	int CatMatPC(short);
	int CatMatC(short);
	int CatMatB(short);

	int CatMatBunsetu();
	int CatMatHyoki(CAT_LOC *, CAT_LOC *);

	int CatMatSt(short, short);
	int CatMatSp(short, short);
	int CatMatYogen(short, short);
	int CatMatYogenZok(short, short);
	int CatMatMeisi(short, short);
	int CatMatMeisiZok(short, short);
	int CatMatGak(short, unsigned char);

	int CatPostMatMain();
	int CatPostMatBC();
	int CatPostAfterChk();
	void CatPostChgMain();

	int CatPrpSeiMeiBC(short, short);
	int CatPrpSeiMeiC(short, unsigned char *, short);

	/* The next comment to show of the word found, or the first one. */
	int ReadCmntData(tagCMNTGET *cmnt, int first);
	/* A search in the dictionaries for the word of the phrase `no`; anyHinsi: with any part of speech. */
	void SetDicgetForCmnt(short no, tagDICGET *get, int anyHinsi);
	/* Whether the word found is that of the phrase `no`; tryKoho: with the parts of speech of the candidates. */
	int CmntTangoMatch(short no, const tagDICGET &get, int tryKoho);

	void InitKakkoHenkanData();
	int IsKakkoYomi(const unsigned char *, short);
	int IsKakko(unsigned char);
	int IsOpenKakkoYomi(const unsigned char *, short);
	int IsOpenKakko(unsigned char);
	int IsCloseKakkoYomi(const unsigned char *, short);
	int IsCloseKakko(unsigned char);
	int IsMatchKakko(unsigned char, unsigned char);
	unsigned short *GetKakkoHenkanHyoki(unsigned char);
	unsigned short GetMatchKakkoHyoki(unsigned short);
	int GakuKakkoOrder(unsigned char, unsigned short);
	void SetKakkoOrder(KAKKO_CNV *, short);
	int IsKigouYomi(const unsigned char *, short);
	int IsKigou(unsigned char);
	unsigned short *GetKigouHenkanHyoki(unsigned char);
	int GakuKigouOrder(unsigned char, unsigned short);

	CAnalysis(CConvertEngine *, CManager *, CAtokDic *, CCmntManager **);
	~CAnalysis();
	void NakaInit();

	short DicGet();
	int DicGetHyokiMatch(const tagDICGET *);
	int HyokiMatch(const tagDICGET *);
	int HyokiMatchReplace(const tagDICGET *);
	void DicGetInit();
	void NakaMsg(int open);
	void NakaGakMsg();
	int GetHinsi(tagDICGET *);
	int GetFirst(tagDICGET *, tagIMIGET *);
	int GetNext(tagDICGET *, tagIMIGET *);
	int GetCatFirst(tagDICGET *, tagIMIGET *, tagCATGET *);
	int GetCatNext(tagDICGET *, tagIMIGET *, tagCATGET *);
	int GetCatHyokiNo(tagDICGET *, tagIMIGET *, tagCATGET *);
	int GetCatProNoun(tagPRONOUN *);
	int GetCatCancel(unsigned short *hyoki, unsigned short *hyoki2, unsigned char kind);
	int GetRecCancel(tagRECOUT *);
	int ReviveRecCancel(tagRECOUT *);
	int SetRecCancel(tagRECOUT *);
	int GetKakari(tagDICGET *, unsigned short);
	int GetAutoHinsi(tagDICGET *);
	int GetAutoFirst(tagDICGET *, tagIMIGET *);
	int GetAutoNext(tagDICGET *, tagIMIGET *);
	int CheckDic();
	int GetCmntFirst(tagDICGET *, tagCMNTGET *, int);
	int GetCmntNext(tagDICGET *, tagCMNTGET *);
	int LrnStart(tagDICGET *);
	int LrnEnd(tagDICGET *);
	int LrnTango(tagDICGET *);
	int LrnShortGokan(tagDICGET *);
	int AppendWordAuto(tagDICGET *, unsigned long, void *);
	int AppendWordAtoHira(tagDICGET *);
	int AppendWordAtoKata(tagDICGET *);
	int AppendWordAtoEi(tagDICGET *);
	int AppendWordMitouroku(tagDICGET *);
	int AppendWordFukugo(tagDICGET *, tagKGRINF *);
	int AppendWordKugiri(tagDICGET *, tagKGRINF *);
	int AppendWordFukugoEi(tagDICGET *, tagKGRINF *);
	int ReviveCatCancel(unsigned short *hyoki, unsigned short *hyoki2, unsigned char kind);
	int SetCatCancel(unsigned short *hyoki, unsigned short *hyoki2, unsigned char kind);
	int SetCatCancelAll(unsigned short *hyoki, unsigned short *hyoki2);
	int LrnCat(tagGAKTGT *, tagGAKINF *);
	int LrnKakari(tagDICGET *, unsigned short);
	int LrnAutoTangoReal(tagDICGET *);
	int GetByHyokiNo(tagDICGET *);
	unsigned long GetDicLastError() const;
	unsigned long GetActiveDic() const;
	int SetActiveDic(unsigned long, unsigned long *);
	unsigned long GetDefaultDic() const;
	int RestoreDefaultDic();
	unsigned long GetGakuMode(unsigned long no) const;
	unsigned long GetAiGakuMode(unsigned long no) const;
	unsigned long GetAutoAppendMode(unsigned long no, unsigned long kind) const;
	unsigned long GetAppendCaps(unsigned long no) const;

	int GakuMain(short);
	int GakuMainLoop(short, short, tagGAKTGT *, tagGAKINF *);
	int GCatMain(tagGAKTGT *, const tagGAKINF *, const tag_GAK_PAR *);
	int GTangMain(unsigned short, short, tag_GAK_PAR *);
	int GAtoMain(tag_GAK_PAR *);
	int GKugiMain(unsigned short &, short, tag_GAK_PAR *, short, unsigned long);
	int GKakariMain(unsigned short, const unsigned char *, const unsigned char *, int);
	int GAutoRealMain(const tag_GAK_PAR *);
	void GakuFuzoOut();
	int GFukueiChk(unsigned short, tag_GAK_PAR *, unsigned char *, short *);
	int FukuPreChkCore(HTBL2 *, HTBL *);
	int FukuKakuChkCore(HTBL2 *, HTBL *, short);
	short KanaAtrToRomaAtr(unsigned char *, unsigned char *, const short *, const unsigned char *,
	    const unsigned char *, short);
	int SetCatLearn(short);
	int EijiYomiChkXor2(unsigned char *, short);
	int ATGakuHykChk(const unsigned short *);
	int IsHyokiHira(const unsigned short *);
	int ChkFuzoRen(const tag_GAK_PAR *);
	int GakInfoGet(const tagGAKTGT *, tagGAKINF *, short, unsigned long);
	int GakHinChk(const tagGAKTGT *);
	int GakFukaChk(const tagGAKTGT *, tagGAKINF *, short);
	int GakYogenRentaiChk(const tagGAKTGT *);
	int GakYogenSahenChk(const unsigned char *, short);
	int GakYogenKeidouChk(const unsigned char *, short);
	int GakuExc(short);
	int GKugiSetInf(const tag_GAK_PAR *, tagKGRINF *);
	int SetBunyaNGYomi(const tag_GAK_PAR *);

	short ReadDic(short top, short end, short relative);
	short HinMatch();
	short KoteiMake();
	void KakkoMake(short kind);

	int SettouTest();
	short Settou();
	short SettouCheck();
	short AtrCheck(unsigned char attr);
	void TanbunHen(KHTBL *kh);
	int MaxTest(short no);

	short GetFreeKoho(short keep);
	short Onsetu(short pos, short len);
	short knspchk(short pos);

	unsigned short SearchKatuGobi(unsigned char (*gobi)[KATUGOBI_SIZE], int *more, const unsigned char *src,
	    unsigned short len);
	unsigned short SearchFuzokugo(FUZODATA *fuzo, int *more, const unsigned char *src, unsigned short len);

	void ParseFuzoInit();
	void ParseKatuGobi(KHTBL *kh, const unsigned char *str);
	void ParseFuzokugo(KHTBL *kh, const unsigned char *str);
	void ParseFuzoFirst(const KHTBL *kh, const unsigned char *str);
	void FuzoHinSet(const KHTBL *kh, unsigned char *gobi);
	int ParseFuzoCore(const KHTBL *kh, const unsigned char *str);
	int FuzoCheck(const KHTBL *kh, const unsigned char *str);
	int FuzoRensetuOK(const KHTBL *kh, const FUZODATA *fuzo, const unsigned char *str);
	int FuzoJiritugoRensetuOK(const unsigned char *data);
	int JiritugoRensetuException(const KHTBL *kh, const unsigned char *str);
	void FuzoSetFuzoKoho(const KHTBL *kh, const FUZODATA *fuzo, int more);
	int FuzoEndOK(const unsigned char *data);
	void FuzoSetKoho(KHTBL *kh, unsigned short top);
	int IsTatinaoriFuzokugo();

	short PickHyoki(short maxLen, short kinshi);
	short RealTestKakariNo(short kakari);
	short RealTest(short kinshi);
	short DicCheck(short kkrHin);
	int PassKakari(short kkrHin, short kinshi);
	int KakariCheck(unsigned char *hinsi, short kkrHin);
	void SortGokan(short add, short no, unsigned char *gokanLen);
	int SetDicHin(short mode, KHTBL *kh, short kkrHin, unsigned char *str);
	void HinTsumi();
	int ParaChgJinmei(short no);
	void ParaChgJinmeiMae(short no, short pos, unsigned char koyu);
	void ParaChgJinmeiAto(short no, short candNo, short pos, unsigned char koyu);

	short ParaKinshiSet(short no);

	int YomiMake();
	void KohoMake(short step);
	short KohoWrite(short kind, unsigned char state, unsigned char route);
	void KaeruChk(KHTBL *kh);

	int ParaMake();
	int KaiBun();
	int JosusiTest();
	int ParaJosusi(KHTBL *kh);
	int JosusiChk(KHTBL *kh, short relative);
	void KillKoho(KHTBL *kh);
	int IsTatinaoriFuzokugo(const unsigned char *str, short len);
	int IsTatinaoriException(const KHTBL *kh, short pos);
	int IsInputEnd(const KHTBL *kh, short pos);
	int CutMizen(KHTBL *kh);
	int FuzoCut(KHTBL *kh);
	void KohoShort(KHTBL *kh);

	int Jikoho();
	int ZzbufSet(short maxLen);
	int SetKohoBufSub(short len);
	int AddCmnt2Koho(short no, const unsigned short *cmnt);
	int ReconvOrgMake(const unsigned short *org);
	int KataMake();
	int MitoZzbufSet(short len, unsigned char *str);
	int MitoWrite(short len, unsigned char *str);
	short JosiCheck(short len, unsigned char *str, short skip);
	int KutouCheck(unsigned char c);
	int KakkoKohoMake();
	short SameCheck(short len, int hasCmnt, int subst, short *pos);
	short SameCheckSub(unsigned short *kohoHyoki, unsigned short *newHyoki, short len, int hasCmnt, int subst,
	    short *pos);
	int ZzbufWrite(short len, int hasCmnt, int subst, short *pos, const unsigned short *cmnt);
	int ZzbufWriteSub(short len, int hasCmnt, int subst, short *pos, const unsigned short *cmnt);
	short GetKohoPos(short len, int subst, const short *pos);
	short SortKoho();
	int makeZenHanHyoki(int zen, unsigned short *hyoki, short *len);
	int atoHenkanMake(unsigned short kinds, unsigned short keyTopKinds);
	int addAtoHenkanHyoki(unsigned long flags, short len, const unsigned char *str, short strLen);
	int zenHanUnityHyoki(unsigned short *hyoki, short *len);

	void ParaInit(short keepKoho);
	void ParaInitFuzo();
	short ParaMitoroku();
	short OnsetuCheck(short pos, short len);

	void ParaUraGet(short kinshi, short num);
	void UraPick(short kinshi, short num);

	int PrfChkBuntai(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso, unsigned short *nextBuntai,
	    short *nextPos);
	int ChkBuntaiMain(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso, unsigned short *nextBuntai,
	    short *nextPos);
	int ChkBuntaiSub(const CBunsetu &bunsetu, unsigned short buntai, unsigned short *nextBuntai, short *nextPos);
	int PrfIsKeitai(const CBunsetu &bunsetu, unsigned short num, const tag_KEITAISO *keitaiso);
	int PrfChkJoutai(const CBunsetu &bunsetu, unsigned short num, const tag_KEITAISO *keitaiso);
	int IsMeirei(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso);
	short PrfGetBuntai(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso);

	int PrfAlignAllKakko(short num);
	int PrfAlignKakko(short no);
	int AlignKakko(const CBunsetu &bunsetu, short start);
	int PrfChkCharCode(const CBunsetu &bunsetu);
	int isNonStandardCode(unsigned short c, unsigned short kind);

	int PrfChkKouseiCmnt(CBunsetu &bunsetu, int num, const tag_KEITAISO *keitaiso);
	int ChkGoyou(const CBunsetu &bunsetu, const CGoyouCmntData *cmnt, int *pos);
	int bChkGoyouFuzo(const CBunsetu &bunsetu, const unsigned char *fuzo, int *pos);
	int bChkGoyouMatch(CBunsetu &bunsetu, int type, const unsigned char *yomi, const unsigned short *hyoki);
	int IsRenyouSyusyoku(const CBunsetu &bunsetu);
	void SetGoyouComment(const CBunsetu &bunsetu, const CGoyouCmntData *cmnt, int pos);
	int ChkKanadukai(const CBunsetu &bunsetu, const CKanaCmntData *cmnt);
	void SetKanadukaiComment(const CBunsetu &bunsetu, const CKanaCmntData *cmnt, int num,
	    const tag_KEITAISO *keitaiso);
	int GetKatuGobiLen(const CBunsetu &bunsetu, int num, const tag_KEITAISO *keitaiso);

	int PrfFuzoLoop(const KHTBL *kh, const CBunsetu &bunsetu, unsigned short no, tag_KEITAISO *keitaiso,
	    short fuzoNo);
	void PrfSetKohoBuf(const CBunsetu &bunsetu, KHTBL *kh);
	void ModifyFuzoResult(const CBunsetu &bunsetu, tag_KEITAISO *keitaiso);
	int PrfParseFuzokugo(const CBunsetu &bunsetu, tag_KEITAISO *keitaiso);

	int PrfIsSyusyoku(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso);
	int PrfChkSyusyoku(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso, unsigned short *count,
	    int *nikansuru, int *withNo, short *pos);
	int ChkSyusyokuMain(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso, unsigned short *count,
	    int *nikansuru, int *withNo, short *pos);
	int ConfirmRentai(const CBunsetu &bunsetu);
	int IsRentai(const CBunsetu &bunsetu, unsigned short num, const tag_KEITAISO *keitaiso);
	int IsRentaiStartOnly(const CBunsetu &bunsetu, unsigned short num, const tag_KEITAISO *keitaiso);
	int IsJyoshiTukiWord(const CBunsetu &bunsetu);
	int IsNiyoru(const CBunsetu &bunsetu, unsigned short num, const tag_KEITAISO *keitaiso);
	int IsNikansuru(const CBunsetu &bunsetu, unsigned short num, const tag_KEITAISO *keitaiso);
	int IsMeishiNo(const CBunsetu &bunsetu, unsigned short num, const tag_KEITAISO *keitaiso);
	int IsMeishiNi(const CBunsetu &bunsetu, unsigned short num, const tag_KEITAISO *keitaiso);

	int PrfChkJyoshiRenzoku(const CBunsetu &bunsetu, unsigned short *count, unsigned short *jyoshi, short *pos);
	int ChkJyoshiRenzokuMain(const CBunsetu &bunsetu, unsigned short *count, unsigned short *jyoshi, short *pos);
	short PrfIsJyoshi(const CBunsetu &bunsetu);
	short Chk1Jyoshi(const CBunsetu &bunsetu, short jyoshi);
	int Chk1JyoshiKouseiInfo(const CBunsetu &bunsetu, short jyoshi);

	short SepProofRead(short mode, short no, unsigned char *hinsi);
	int ProofReadMain(short mode, short no);
	int ProofReadCorrect(short no);
	int ProofReadUndo(short no);
	int ProofReadSetInfo(short no, unsigned char *hinsi);
	int ProofReadJumpPos();

	void PrfSetResult(const CBunsetu &bunsetu, short no, short pos, const unsigned short *message);
	int PrfIsBunmatu(const CBunsetu &bunsetu);
	int IsSetuzokuJosiCustom(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso);
	int IsSetuzokuJosi(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso);
	int IsMeishi(const CBunsetu &bunsetu);
	int IsKeishikiMeishi(const CBunsetu &bunsetu, int withNo);

	int PrfIsHitei(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso);
	int PrfChkHitei(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso, int *hitei, int *youni,
	    short *pos);
	int ChkHiteiMain(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso, int *hitei, int *youni,
	    short *pos);
	int IsHiteiAbort(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso);
	int IsPossibleFukubun(const CBunsetu &bunsetu, short no, short num, const tag_KEITAISO *keitaiso, short pos);
	int IsHitei(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso, int second);
	int IsHiteiKeiyousi(const CBunsetu &bunsetu, const tag_KEITAISO *keitaiso, int second);
	int IsMeishiNoYouni(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso);
	int IsHiteiException(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso);
	int IsSorry(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso);
	int IsToui(const CBunsetu &bunsetu, short pos, short no, const tag_KEITAISO *keitaiso);
	int IsKanyu(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso);
	int IsKatei(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso);

	int PrfChkRanuki(const CBunsetu &bunsetu);
	int PrfIsRanuki(const CBunsetu &bunsetu);
	int PrfIsRanuki1Dan(const CBunsetu &bunsetu);
	int PrfIsRanukiJyodou(const CBunsetu &bunsetu);
	int PrfCorrectRanuki(CBunsetu &bunsetu);
	int PrfCorrectRanuki1Dan(CBunsetu &bunsetu);
	int PrfCorrectRanukiJyodou(CBunsetu &bunsetu);
	int PrfRestoreRanuki(CBunsetu &bunsetu);
	int PrfRestoreRanuki1Dan(CBunsetu &bunsetu);
	int PrfRestoreRanukiJyodou(CBunsetu &bunsetu);
	short PrfChkRanukiPos(const CBunsetu &bunsetu);

	int PrfChkUkemi(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso);

	int RecChkKotei(short len);
	int RecChkRmbufKana();
	int RecChkRmbufEiji();
	int RecChkCutScope(short no, short len);
	int RecChkCutYomi(short no);
	int RecChkYoon(short no, short len);
	int RecChkYoonPostCut(short no);
	int RecChkYoonPreNNNN(short no, short len);
	int RecChkBoin(short no);
	int RecChkChgNYO(short no);
	int RecChkAddPlus(short len);
	int RecChkAddElse(short no, short bunNo);
	int RecChkOutChgNI(unsigned char *str);
	int RecChkChgNNA();
	int RecChkHandakuDaku();
	int RecChkWa();
	int RecChkTu();
	int RecChkKanaMulti(short no);
	int RecChkKanaSusi(short no);

	int RecEiji();
	void SetIatrbufWork(tag_ROMAKANA *work);
	int RecEijiCore(tag_ROMAKANA *work);
	short GetEijiYomiLenMin(short no);
	int IsEijiChecked(tag_ROMAKANA *work);
	int RecEijiChkAvail(short no);
	int RecIsPossibleEiji(short pos);
	int RecEijiWordChk(short lenMin, tag_ROMAKANA *work);
	int RomaRecover(short pos, short len, short top, short end, tag_ROMAKANA *work);
	/* RomaKanaEx() for the letters that it has left: those that make no kana go into the reading as they are. */
	void RomaKanaEndSet(unsigned char *src, unsigned char *attr, unsigned char *state, short len,
	    unsigned char *dst, unsigned char *dstAttr, unsigned char *dstState, short *dstLen, short *used,
	    unsigned char *dstPos);
	int IsEijiException(short pos, short len, const unsigned char *romajiPos);
	int IsYomiNG(unsigned char c);
	void SetRomaRecAtr(short pos, short len);
	void ModifyStopTbl(short pos);

	void RecJmpMain();
	int RecJmpPreChk();
	int RecJmpInputOrgChk();
	int RecJmpMitoEijiChk(short first);
	int RecJmpMitoNormalChk(short first);
	int RecJmpShortYomiChk(short first);
	int RecJmpShortHyokiChk(short first);
	int RecJmpGrammarChk1(short first);
	int RecJmpShortGokanChk(short first);
	int RecJmpShortGokanYomiChk(unsigned char *str, short len);
	int RecJmpRareYomiChk(short first);
	int RecJmpGrammarChk2(short first);
	int RecJmpKigoChk(short first);

	void SepRecover();
	int RecMain();
	void RecMainFirst();
	int RecMainRoma();
	int RecMainChkChg();
	int RecMainChkCut();
	int RecMainChkAdd();
	int RecMainKana();
	int RecMainChkHandaku();
	int RecMainChkDaku();
	int RecMainChkTu();
	int RecMainChkWa();
	void RecMainSetOrg();
	int RecMainSelect(short isEiji);
	int IsYomiKabe(unsigned char c);
	int IsEijiWordNext(short no);
	int RecMainSelectEiji();
	int RecMainSelectInc(short orgNum, short newNum);
	int RecMainSelectDec(short orgNum, short newNum);

	void RecOutMain();
	void RecOutSet(short);
	int RecOutYomiChk(unsigned char *, short);
	int RecOutSearch();
	void RecOutRevivalMain();
	int RecOutRevivalYomiChk(unsigned char *);
	void RecOutRevivalSearch();
	void RecOutRevivalSet(short);

	void RecSetInf(short pos, short newPos, unsigned char kind, short no, short len);
	void RecSetChkStart();
	void RecSetNewYomiRecStart();
	void RecSetNewYomiJmpStart();
	void RecSetOrgCpy(short num);
	void RecSetRecCpy(short num);
	void RecSetOrgBak();
	void RecSetBakInfo();
	void RecSetOrgRecover();
	void RecSetOrgNokori();

	void SepGetKohoA();
	int SepGetAnsKakari(ANSTBL *ans);
	int SepGetAnsRoute(ANSTBL *ans);

	void SetKomagireStat(int on);
	void SepFuzoInit();
	void SepFuzoCancel();
	int SepIsKomagireMode(short paraMode);
	int SepIsKomagireException();
	int SepIsKomagirePromote();
	void insertMem(short len, short size, const void *src, void *dst);
	int SepFuzoFirst(short paraMode);
	void SepFuzoFirstRestore();
	void SepPreKakuSet();
	void SepPreKakuRestore();
	void SepOutFuzoA();
	void InitFuzoOut();
	void copynum_max(short n, const void *src, void *dst, short max);
	void SetFuzoOutSub(FUZO_OUT *out);
	void SetFuzoOut();
	int memcmp_max(const unsigned char *a, const unsigned char *b, short n, short max);
	int SearchFuzoOutSub(const FUZO_OUT *out, const unsigned char *str, short len, const ANSTBL *ans,
	    const KHTBL *kh);
	int SearchFuzoOut(const unsigned char *str, short len, const ANSTBL *ans, const KHTBL *kh);
	int IsKutouten(unsigned char c);
	int IsKigou_sep(unsigned char c);

	void SepGetMainB(short kinshi);
	void SepGetAnsB(short no);
	void SepGetKohoB(short no);
	void SepGetMitHyoki();
	void SepGetMainP();
	void SepGetYomiP();
	void SepGetKakariP();

	/* SEPAINIT_*, and for SEPAINIT_KAKARI the phrase before. */
	void sepainit(short mode, unsigned char kakari, unsigned char route);
	void SepInitP();
	void SepInitA();
	void SepInitB();
	void SepInitCatABC();
	void SepInitCatA();
	void SepInitCatB();
	void SepInitCatC();

	/* Looks for the next phrase of the conversion. The result is SEPRES_*. */
	int sepamain();
	short SepMainKernel();
	void SepMainFirst();
	void SepMainLast(short result);

	short SepOutMainA();
	void SepOutKyokiA();
	void SepOutKyokiLearnA();
	void SepOutDefaultA();
	void SepOutKohoAgn();
	short SepSftMainBC(short result);
	void SepSftB(short isWord);
	void SepSftSettogoB();
	void SepSftNotSettogoB();
	void SepSftSelectB();
	int SepSftSelectKohoB(short *no);
	int SepSftAgnSelectKohoB(short *no, KHSUB *koho);
	void SepSftC();
	void SepSftSelectC();
	short Yomi2Hyoki(const unsigned char *str, unsigned short len, unsigned short *dst, unsigned short size,
	    short hira, const unsigned char *attr);

	void SepPostSetMain();
	int SepPostChkSettogo();
	int SepPostChkBase();
	int SepPostChkDetail(short no, short other);
	void SepPostSetKoho(short no);
	void SepPostSetYomiLen(short no);

	int SepRecNewYomi();
	void SepRecNewYomiFirst();
	void SepRecSetPreKari(short no);
	int SepRecStock(REC_CHG *chg);
	void SepRecStockCatInfo(REC_CHG *chg);
	void SepRecStockBunsetuInfo(REC_CHG *chg);

	int SepRepMain(unsigned long *repNo);
	int SepRepChkCommon();
	int SepRepMatMain(unsigned long *repNo);
	int SepRepChkSeiyakuYomi(unsigned char *top, short len, short wordLen, REP_TBL *rep);
	int SepRepChkTypeMain(REP_TBL *rep);
	int SepRepChkTypeJosi();
	int SepRepChkTypeTime();
	int SepRepChkTypeSahen(REP_TBL *rep);
	int SepRepChkTypeJosusiJi();
	int SepRepChkTypeKansusiDai();
	int SepRepChkTypeJitai();
	int SepRepChkTypeTabi();
	int SepRepChkTypeSai();
	int SepRepChkTypeHou();
	int SepRepChkTypeOmoi(REP_TBL *rep);
	int SepRepChkTypeSei(REP_TBL *rep);
	int SepRepChkTypeKinou();
	int SepRepChkTypeKonoEtc();
	int SepRepChkDic(REP_TBL *rep);
	int SepRepDicGet(unsigned char *wordYomi, unsigned short *wordHyoki, unsigned char hin, unsigned long *hyokiNo);
	void SepRepChgA(REP_TBL *rep);
	int SepRepChkIsKakuteiNaka();
	int SepRepChkIsRentai();
	int SepRepChkIsDosiRentai();
	int SepRepChkIsYogenRentai();
	int SepRepChkIsMeisiJosiNasi();

	void SepSelMain();
	int SepSelSpdUra(short *point);
	int CompareLength(const short *point, int *longest);
	int SepSelEvalModification(short *point);
	int Is_fbjosi(short a, short b);
	int FeedBackSChk(short a, short b);
	int FeedBackOK(short a, short b);
	int FeedBackNG(short a, short b);
	int SepSelFeedBack(short *point, short no, short num, const int *longest);
	void SepSelEvalException(short *point, short no, short num, const int *longest);
	void SepSelFukugo(const short *len, short *point);
	int SepSelEvaluate(const short *point, short no);
	int SepSelFuzoTatinaori(short *point, short no);
	int IsTatinaoriRestrict(const short *point, short no);
	int SepSelTatinaoriConfirm(short no, short other);
	int SepSelKakari(short no);

	void SepSpdMain();
	int SepSpdCheck();
	int SepSpdUra2Chk();

	short SuusiHenkan();
	void SuusiOut(short hyokiSize, short kana);
	short SuusiYomi(unsigned char *dst, unsigned char *yomi);
	short SuujiChk(unsigned char *suuji);
	void PlusEqu(unsigned char *dst, unsigned char *src);
	int KansuujiSft(short pos, short keta, unsigned char *suuji);
	void SusibufSet(unsigned char *dst, unsigned char *src);
	int SusiRenChk(short num, short prev, short no);
	int Susi1Chk(short no);

	short SuusiHyokiMake(short form, short len, unsigned char *suuji);
	short Cfig(unsigned char *suuji, short len, unsigned short *hyoki);
	short Cfig1(unsigned char *suuji, short len, unsigned short *hyoki);
	short Cfig0(unsigned char *suuji, short len, unsigned short *hyoki);
	short Comma(unsigned char *suuji, short len, unsigned short *hyoki, short width);
	unsigned short China(unsigned char c);
	unsigned short China1(unsigned char c);
	unsigned short Tania(short keta);
	unsigned short Tania1(short keta);
	unsigned short Tanib(short keta, unsigned short prev);
	short SIzon1(unsigned char *suuji, short len, unsigned short *hyoki);
	short SIzon2(unsigned char *suuji, short len, unsigned short *hyoki, short kind);

	/* inline */
	int ReadCmntDataFirst(tagCMNTGET *cmnt) { return ReadCmntData(cmnt, 1); }
	int ReadCmntDataNext(tagCMNTGET *cmnt) { return ReadCmntData(cmnt, 0); }

	CConvertEngine *engine;
	CManager *manager;
	CCmntManager *cmntManager;
	CAtokDic *dic;
	unsigned char *yomi; /* the reading (yomi) */
	unsigned char *yomiAttr; /* YOMI_* of each character */
	short *romajiPos; /* where the letters of each character begin, -1 in the middle of a kana */
	/*
	 * The words of the phrases that are examined: A, the last one of the answer, then the three divisions of what
	 * follows it: a phrase B (answers[]) and its next one, C.
	 */
	TANGO_INF tangoA;
	TANGO_INF tangoB[3];
	TANGO_INF tangoC[3];
	unsigned char hinsiC[3][HINTBL_SIZE];
	/* The candidate for C of each division, in koho, -1 if there is none. */
	short kohoNo[3];
	unsigned char godanC[3]; /* the byte HINPOS_GODAN of the word, if it is a proper noun */
	/* The numbers of all the candidates for C, KOHOLIST_END after the last one. */
	unsigned char kohoListC[3][KOHO_GROUP];
	unsigned char pickGodan; /* godanC of the word that PickHyoki() has chosen */
	/* The phrase B of each division: bunNo is the division that was chosen. */
	ANSTBL answers[3];
	KHTBL koho[3 * KOHO_GROUP];
	short answerNum; /* the division that is being made, from 1 */
	short kohoCur;
	short answerPos; /* where the phrase that is being made begins in the reading, from `start` */
	short affixDone; /* the parts of affix that are phrases of the answer already */
	short kohoNoUra; /* in koho: the second candidate (ura = the other side) of the first phrase, or -1 */
	short dicEnd; /* no longer word can be found */
	unsigned char pickHinsi[HINTBL_SIZE]; /* the parts of speech of the word that PickHyoki() has chosen */
	unsigned char kohoOrder[0x23]; /* the numbers of the candidates, the best one first */
	/* The attached words (fuzokugo): each candidate has a part of the ring fuzoBuf, from fuzoTop to fuzoLast. */
	const FUZO_TABLE *fuzoTable;
	unsigned short fuzoBufNum; /* how many have been put in fuzoBuf */
	FUZO_KOHO fuzoBuf[FUZOBUF_SIZE];
	FUZO_KOHO fuzoCur; /* the one that is examined */
	/* The inflected ending (katuyou gobi) found: KATUGOBI_*. After FuzoHinSet(), what the word gives: RENSETU_*. */
	unsigned char katuGobi[6];
	short fuzoBufNo; /* of the last one that was found in fuzoBuf, -1 if there is none */
	unsigned char fuzoData[6]; /* FUZODATA::data of it */
	unsigned char kohoHinsi[HINTBL_SIZE]; /* all the parts of speech of the longest candidates */
	unsigned char pad_21BD[0x1];
	short readCount; /* the lengths that have been tried */
	short readLen; /* the characters of the word that is looked for now */
	short readLenMax;
	short uraSearch; /* the second candidate is looked for: ParaUraGet() */
	short affixed; /* the word goes with a prefix or with a numeral */
	short affix; /* AFFIX_* */
	short kohoNum;
	/* The candidates of the phrase that is being made, in koho. */
	short kohoTop;
	short kohoEnd;
	/* The first candidate chosen, not to look for it again: KKRHIN_*, the number in koho, its parts of speech. */
	short pickKkrHin;
	short pickKohoNo;
	unsigned char pickFindHinsi[HINTBL_SIZE];
	unsigned char pad_21E1[0x1];
	short suusiResult; /* of SuusiHenkan(): 1 = there is a numeral, -1 = there cannot be one */
	short suusiLen; /* the numeral before the word */
	short plainLen; /* the longest word found without a prefix or a numeral */
	/* readLen and affix of the prefix, while a numeral is looked for in its place. */
	short settogoLen;
	short settogoAffix;
	short catStep; /* CATSTEP_* */
	short catFix; /* CATFIX_* */
	short catMode; /* CATMODE_* */
	/* CATRANK_*: how good is the category that was found, and the one that is examined. */
	short catRank;
	short catRankCur;
	/* A word of the pairs learnt from the user: reading, written form, parts of speech. */
	unsigned char lrnYomi[34];
	unsigned short lrnHyoki[65];
	unsigned char lrnHinsi[16];
	short prevBunNo; /* bunNo before the category changed it */
	short catDirection; /* CATDIR_* */
	short kyoNoA; /* in kyoTbl: the two words that are compared */
	short kyoNoB;
	/* The numbers of kohoA and kohoB, in subKoho or in koho; of each phrase of answers, in koho. */
	short kohoNoA;
	short kohoNoB;
	short answerKohoNo[3];
	/* The two sides: the word found, the candidate that is examined, the one of the answer. */
	CAT_KH *catA;
	CAT_KH *catB;
	KHSUB *kohoA;
	KHSUB *kohoB;
	KHSUB *defaultKohoA;
	KHSUB *defaultKohoB;
	CAT_PRE *preBunsetu; /* P, the phrase before the reading: CConvertEngine::preKaku or preKari */
	CAT_KH catBufB;
	CAT_KH catBufC;
	CAT_NEW catNewB; /* CATRES_CHANGE: the word that B has to take */
	ANSTBL answerA;
	KHSUB answerP;
	KHSUB subKohoA; /* the same phrase A with another word */
	KHSUB subKoho[3 * SUBKOHO_GROUP]; /* the candidates of each one of answers */
	/* How many candidates there are for C and for B. */
	short kohoNumC;
	short kohoNumB;
	/* The candidate C whose words are in kyoTbl already, if it is the only one. */
	unsigned char dicDoneYomi[34];
	KHSUB dicDoneKoho;
	CAT_LOC catLocA;
	CAT_LOC catLocB;
	/* Two more words for the phrase A, that SepAgain() and CSiji can give it. */
	KHSUB subKohoAgn;
	KHSUB subKohoAgn2;
	unsigned short defaultHyokiA[HYOKI_LEN_MAX + 1];
	unsigned short defaultHyokiB[HYOKI_LEN_MAX + 1];
	/* The third phrase. */
	short kyoNoC;
	KHSUB *kohoC;
	CAT_KH *catC;
	CAT_LOC catLocC;
	unsigned char pad_3026[0x1A];
	short bunNo;
	short catBunNo; /* in answers: the phrase between the two compared ones, if they are not adjacent */
	short start; /* where the analysis begins in the reading */
	short readStart; /* where the part that is not divided yet begins */
	short yomiEnd; /* the end of the part of the reading that is analysed */
	short lastParaMode; /* CConvertEngine::paraMode of the last call of sepamain(), -1 before the first one */
	/* The analysis goes on from here at the next call, if it does not begin before contTop. */
	short contStart;
	short contReadStart;
	short contTop;
	short contOn;
	/* start and readStart, while paraMode is PARAMODE_NEXT. */
	short savedStart;
	short savedReadStart;
	short mitorokuLen; /* the phrase that is not in the dictionaries: ParaMitoroku() */
	short startC; /* where the phrase C begins in the reading */
	short prevStartA; /* CConvertEngine::startA of the phrase before */
	/* The longest word that A could have, and the longest one from when the phrase was begun. */
	short wordLenA;
	short wordLenMaxA;
	unsigned char pad_3062[0x2];
	/* SepSelMain(): the longest division is taken at once. */
	int selLongest;
	/* Because the second division begins with an adverb (fukushi) or a word that modifies a noun (rentaishi). */
	int selLongestFukushi;
	REC_INF recInf[RECCHG_MAX]; /* the corrections of the reading (recovery) */
	REC_INF recUndo; /* the last one that was not made, because the user took it back before */
	/* The correction goes on from here: in the old reading (recYomi), in the new one, in the new letters. */
	short recSrcPos;
	short recDstPos;
	short recDstRomajiPos;
	short recRomajiDiff;
	short recSkip; /* how many of the next characters are not to be examined */
	short recStart; /* the new conversion begins here in the reading */
	short recStartBunsetu; /* the new conversion begins with this phrase */
	short recChkStart; /* nothing is corrected before this place of the reading */
	short recKanaOnly; /* typed in letters, but there are only kana */
	/*
	 * The reading before the corrections, but with the English words that were found: as yomi, yomiAttr, yomiState,
	 * romaji and romajiPos of the engine.
	 */
	short recYomiLen;
	short recRomajiLen;
	unsigned char recYomi[READING_MAX + 1];
	unsigned char recYomiAttr[READING_MAX + 1];
	unsigned char recYomiState[READING_MAX + 1];
	unsigned char recRomaji[ROMAJI_MAX + 1];
	short recRomajiPos[READING_MAX + 1];
	int recEiji; /* English words (eiji) were found among the kana */
	unsigned char recEijiAttr[READING_MAX + 1]; /* 1 for the characters of those words */
	/* The reading as it was typed. */
	short orgYomiLen;
	unsigned char orgYomi[READING_MAX + 1];
	unsigned char orgYomiAttr[READING_MAX + 1];
	unsigned char orgYomiState[READING_MAX + 1];
	short orgRomajiPos[READING_MAX + 1];
	short orgBunsetuPos[BUNSETU_MAX + 1]; /* where its phrases begin */
	unsigned char zokusei[2]; /* the attribute (zokusei) that was compared: set, never read */
	short recNum; /* the corrections in recInf */
	short recUndone; /* one was not made: recUndo */
	short jumpState; /* JUMPSTATE_* */
	short jumpFound; /* the likely mistake that was found, -1 until the cursor leaves it */
	short suusiCount; /* the forms of the numeral that SuusiHenkan() has given */
	unsigned char suuji[0x40]; /* its digits, when the reading has them in kana */
	EXCEPT except;
	EXC_GAK excGak;
	short exceptInit; /* the exceptions are to be looked for from the beginning */
	short jinmeiA; /* the result of ParaChgJinmei() for the phrase A */
	int prfChecking; /* SepProofRead() is examining the text; nothing reads it */
	unsigned short prfPos; /* where what shows the style (buntai) of the phrase ends in its reading, or 0 */
	unsigned short prfJoutaiPos; /* prfPos of the last phrase in the plain style (joutai) */
	FUZO_OUT fuzoOut[FUZOOUT_MAX]; /* the newest first */
	unsigned char repNg[40]; /* the entries of RepTbl that the user has undone */
	/* The phrase before A, as it was given out: only if prevOn is 1. */
	short prevOn;
	short prevFuzoLen;
	unsigned char prevHinsi[16];
	unsigned char prevKakari;
	unsigned char pad_42ED[0x1];
	/* Another division of the phrases A and B, for when none of the others gives a category: SepPostSetMain(). */
	ANSTBL postAnswerA;
	ANSTBL postAnswerB;
	KHSUB postKohoB;
	unsigned long postHyokiNoA;
	unsigned long postHyokiNoB;
	IMI_INF postImiA;
	IMI_INF postImiB;
	BUN_INF postBunyaA;
	BUN_INF postBunyaB;
	unsigned short postHyokiA[HYOKI_LEN_MAX + 1];
	unsigned short postHyokiB[HYOKI_LEN_MAX + 1];
	short postWordLen; /* wordLenA with this division */
	/*
	 * The new examination of the phrases: SepAgain(). The phrases are numbered from the first of those already
	 * decided. X and Y are two phrases that depend on the same predicate.
	 */
	AGN_BUNSETU agnBunsetu[BUNSETU_MAX + 1];
	short agnTotenPos[TOTEN_MAX]; /* the phrases with a comma in the scope and the last one, then -1 */
	short agnDecNum; /* the phrases already decided */
	short agnActiveStart; /* the first phrase that can change */
	short agnBunsetuNum;
	unsigned char pad_49CE[0x4];
	short agnScopeStart; /* the sentence */
	short agnScopeEnd;
	short agnLocalStart; /* the part of the sentence before a comma */
	short agnLocalEnd;
	short agnYogenPos;
	short agnYogenPos2; /* the second verb, when the one at agnYogenPos ends with "te" or "to"; else -1 */
	short agnKakariKoho; /* AGNKOHO_* */
	short agnUkeKoho;
	short agnKakariPos;
	short agnUkePos;
	short agnKohoX;
	short agnKohoY;
	short agnPosX;
	short agnPosY;
	unsigned long agnJosiX;
	unsigned long agnJosiY;
	unsigned char agnYogenType; /* YOGENTYPE_* */
	/* The readings of the phrases that are compared and their attributes. */
	unsigned char *yomiA;
	unsigned char *yomiB;
	unsigned char *yomiC;
	unsigned char *yomiAttrA;
	unsigned char *yomiAttrB;
	unsigned char *yomiAttrC;
	/* The words whose choice by field the user undid (NG): a ring of readings, and where each one begins. */
	unsigned char bunNgYomi[READING_MAX + 2];
	short bunNgPos[BUNSETU_MAX + 1];
	short bunNgNo;
	short bunNgNum;
	unsigned char pronounImi[6][2]; /* the meaning of a proper noun, one for each kind: ANLHIN_KOYU_* */
	unsigned char imiHuman[2]; /* the meaning of a human being, ZOKUSEI_ANY = any */
	unsigned char pad_4BBA[0x2];
	short kyoGroup; /* KYOGROUP_*, for CatDicKoho() */
	unsigned char pad_4BBE[0x2];
	unsigned long kyoBufUsed; /* the bytes of kyoBuf that the group has filled */
	unsigned char pad_4BC4[0x4];
	KHSUB *dicKoho; /* the candidate whose word is searched in the dictionaries, and its reading */
	unsigned char *dicYomi;
	unsigned char *dicYomiAttr;
	KYO_TBL kyoTbl[KYOTBL_MAX];
	unsigned char kyoBuf[KYOBUF_SIZE];
	CAT_KH catBufA;
	unsigned char unk_824C[0x24]; /* always 0: a reading is compared with it, but nothing writes it */
	tagANLPAC pac;
	unsigned char setubiMask; /* the suffixes (setubigo) that can be taken: ANLHIN_SETSUBIGO, ANLHIN_JOSUSHI */
	unsigned char pad_82E5[0x1];
	/* HinMatch() also takes the words that stand only after a noun (meishi): DIC_DOSHI_AFTER_MEISHI. */
	short afterMeishiOk;
	/* The first and the last character of the word to look for, in yomi or in dicYomi. */
	short dicYomiStart;
	short dicYomiEnd;
	short checkDicDoshi; /* HinMatch() also compares DIC_DOSHI_LAST and DIC_DOSHI_LAST_TARI */
	unsigned char meishiMask; /* the nouns that can be taken: ANLHIN_* of HINPOS_MEISHI */
	unsigned char pad_82EF[0x1];
	short dicGetCall; /* DICCALL_*: what DicGet() does */
	unsigned char pad_82F2[0x2];
	unsigned char dicHinsi[16]; /* all the parts of speech of the words found */
	unsigned char findHinsiMask[16]; /* the parts of speech that the word to look for can have */
	/* The word found: its parts of speech in the form of the analysis, its reading, its meanings and its fields. */
	unsigned char findHinsi[16];
	unsigned char findYomi[0x40];
	IMI_INF findImi;
	BUN_INF findBunya;
	unsigned long findTime; /* when the word was used last: tagDICGET::timeInfo */
	short tangokan; /* tagDICGET::tangokan of the word */
	unsigned char pad_8392[0x2];
	short unk_8394; /* set to -2 where suusiResult is, never read */
	unsigned short findHyoki[HYOKI_LEN_MAX + 1];
	unsigned short dicHyoki[HYOKI_LEN_MAX + 1]; /* the written form that HyokiMatchReplace() looks for */
	unsigned long findHyokiNo;
	unsigned long dicHyokiNo; /* the only word that CatDicTango() takes */
	short koteiLen; /* the characters typed as they are, that are not to be converted (kotei) */
	short findHyokiLen;
	/* KAKARI_* of the word found; for DICCALL_KAKARI, the number of the word before it, always 0. */
	unsigned short kakariKoho;
	short longerLen; /* HTBL::longerLen of the word found */
	int nextAuto; /* DICCALL_BUN_NEXT: the dictionary of the words registered by themselves is not finished yet */
	int nextOk; /* DICCALL_BUN_NEXT: there was no error up to now */
	CSiji *siji;
};

#endif
