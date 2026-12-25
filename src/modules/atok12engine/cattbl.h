/*
 * The categories (kyoki): the pairs of words that go together, "coffee" and "to drink", and that choose each other
 * between the words with the same reading. The analysis takes the words of the dictionaries that have a category
 * (KYO_TBL), compares the categories of the two sides and gives the words that it finds (CAT_KH).
 */

#ifndef ATOK12ENGINE_CATTBL_H
#define ATOK12ENGINE_CATTBL_H

#include "tangoinf.h"

/* The words are in groups, one for each phrase that is examined. */
#define KYOGROUP_A 0
#define KYOGROUP_B 1
#define KYOGROUP_C 2
#define KYOGROUP_MAX 3
#define KYOTBL_GROUP 32 /* words of a group */
#define KYOTBL_MAX (KYOTBL_GROUP * KYOGROUP_MAX)
#define KYOBUF_SIZE 0x2008
/* With CATMODE_AGN_KAKU the first group has the predicate, and the two phrases that depend on it are the others. */
#define KYOGROUP_KAKU_UKE 0
#define KYOGROUP_KAKU_X 1
#define KYOGROUP_KAKU_Y 2

/*
 * CAnalysis::catMode: which two phrases are compared, in their order in the text. A is the last one that is ready,
 * B and C the next ones, P the one before the reading (CConvertEngine::preKaku or preKari), when there is no A.
 */
#define CATMODE_PC 1
#define CATMODE_PB 2
#define CATMODE_BC 3
#define CATMODE_AC 4
#define CATMODE_AB 5
#define CATMODE_AGN_KKR 6  /* in the new examination, a phrase and the one that it depends on (kakari, uke) */
#define CATMODE_AGN_KAKU 7 /* three phrases: two that depend on the same predicate (kaku = case) */

/* CAnalysis::catFix: the words that can change */
#define CATFIX_FIRST 1 /* the first word is fixed */
#define CATFIX_NONE 2
#define CATFIX_TMP 3 /* it has a category with the phrase before: another word is only proposed (CATRES_CHANGE) */

/*
 * CAnalysis::catStep: what CatSelMain() compares next. The name has the two phrases and what is known of the others:
 * PRE = the phrase A is P; NOT, FIX, TMP = CATKH_*; OK, NG = a category was found or not.
 */
#define CATSTEP_FIRST 1 /* there is no phrase A */
#define CATSTEP_AC_APRE 2
#define CATSTEP_BC_BNOT 3
#define CATSTEP_BC_APRE_BNOT_ABNG 4
#define CATSTEP_BC_AFIX_BNOT_ABNG 6
#define CATSTEP_BC_ANOT_BNOT_ABNG 7
#define CATSTEP_BC_APRE_BTMP_ABOK 8
#define CATSTEP_BC_AFIX_BTMP_ABOK 9
#define CATSTEP_BC_BTMP_ACOK 10
#define CATSTEP_AB_APRE_ACOK 11
#define CATSTEP_AB_BCOK 12
#define CATSTEP_AB_BTMP_BCOK 13
#define CATSTEP_AB_APRE_BNOT 14
#define CATSTEP_AB_AFIX_BNOT 15
#define CATSTEP_AB_ANOT_BNOT 16
#define CATSTEP_AC_APRE_BNOT_ABNG_BCNG 17
#define CATSTEP_AC_AFIX_BNOT_ABNG_BCNG 18
#define CATSTEP_AC_ANOT_BNOT_ABNG_BCNG 19

/* CAnalysis::catRank */
#define CATRANK_NONE 0
#define CATRANK_ZOKUSEI 1 /* by the attributes of the meanings */
#define CATRANK_HYOKI 2 /* by the word itself */
#define CATRANK_LEARN 3 /* learnt from the user */

/* The two lists of the pairs of the user: CAT_LOC::learnList, learnList2. Their first byte says which there are. */
#define CATLEARN_LIST 0x80
#define CATLEARN_LIST2 0x40

/* As the second byte of an attribute (zokusei) of a meaning, or in the place of both: any. */
#define ZOKUSEI_ANY 0xFF

/* CatGetCatEnableC(): what the candidates have */
#define CATENABLE_IMI 0x01   /* a meaning */
#define CATENABLE_KYOKI 0x02 /* a category */

/*
 * CAnalysis::catDirection: the side whose number is searched in the list of the other one; for the attributes and the
 * pairs of the user, the side that has the list.
 */
#define CATDIR_A 1
#define CATDIR_B 2

/* The side of the functions CatChk...(): which of the two words, or of their phrases, is examined */
#define CATSIDE_A 1
#define CATSIDE_B 2

/* CAnalysis::CatChkYomiYogenMode() */
#define YOGENMODE_PASSIVE 1
#define YOGENMODE_CAUSATIVE 2

/* The results of the comparison. */
#define CATRES_FOUND 1
#define CATRES_NONE 2
#define CATRES_CHANGE 3 /* only with another first word: CAnalysis::catNewB */

/* CatChkYogenHinsi(): the kinds of verbs and adjectives (yogen) */
#define YOGEN_NONE 0
#define YOGEN_DOSI 1
#define YOGEN_KEIYOSI 2
#define YOGEN_KEIYODOSI 3

/* CConvertEngine::catSet: why the phrase has its word */
#define CATSET_NONE 0
#define CATSET_KYOKI 1
#define CATSET_KYOKI_TMP 2 /* the same for a word that is CATKH_TMP */
#define CATSET_CANCEL 3 /* the user does not want this pair */
#define CATSET_CANCEL_TMP 4 /* the same for a pair that is CATKH_TMP */

/* CConvertEngine::catPos: where the other word of the category is */
#define CATPOS_NEXT 0x01 /* in the next phrase */
#define CATPOS_NEXT2 0x02 /* in the one after that */
#define CATPOS_PREV 0x04 /* in the phrase before */
#define CATPOS_PREV2 0x08 /* in the one before that */
#define CATPOS_SIJI 0x10 /* the word of the phrase was given by CSiji */
#define CATPOS_SIJI_CHANGED 0x20 /* with CATPOS_SIJI: it is another one than before */

/* What divides two words in CAT_KH::pairHyoki: a full-width plus. */
#define CATPAIR_SEPARATOR 0xFF0B

/*
 * A category of three phrases (CAT_LOC::unitList): what the meaning of a word must be for the attributes in a list. All
 * but the first are only for the word that the phrase has.
 */
#define CATUNIT_ANY 0x80 /* one of them, any word of the phrase */
#define CATUNIT_HAS 0x40 /* one of them */
#define CATUNIT_NOT 0x20 /* none of them */
#define CATUNIT_NOTHING 0x10 /* none of them in any word of the phrase */

/* KYO_TBL::kind */
#define KYOKIND_END -1
#define KYOKIND_NONE 0 /* the word has neither categories nor meanings */
#define KYOKIND_DIC 1 /* it has the data of the dictionary */

/* A word with its categories. The positions are those of its data in CAnalysis::kyoBuf, one after the other. */
struct KYO_TBL {
	short kind; /* KYOKIND_* */
	unsigned long hyokiNo;
	int catPos;
	int learnPos; /* the pairs of the user, registered or learnt */
	int imiPos;
	int bunyaPos;
	int hyokiPos;
	int hyokiLen; /* in characters */
	unsigned long imiSize;
	unsigned long bunyaSize;
	unsigned char hinsi[16];
};

/*
 * The records of the lists of CAT_LOC, after their number: two bytes with the number of the category or the meaning,
 * then the particles between the two words (CATJOSI).
 */
#define CATREC_DATA 2 /* the particles */
#define CATREC_JOSI_SIZE 3
/* The second ones, for the other direction or for what is after the second word. */
#define CATREC_DATA_2 (CATREC_DATA + CATREC_JOSI_SIZE)
#define CATREC_MEISI_SIZE 3 /* of two nouns: CATMEISI_* */
#define CATREC_SIZE 8 /* with the particles twice */
#define CATREC_YOGEN_SIZE 5
#define CATREC_JOUIGO_SIZE 2 /* only the meaning */

/*
 * Where the categories of a word are in CAnalysis::kyoBuf, 0 = it has none of that sort. No is the number of the word,
 * List the numbers of the words that go with it.
 */
struct CAT_LOC {
	short meisiNo; /* two nouns (meisi), up to two categories */
	short meisiList;
	short meisiNo2;
	short meisiList2;
	short stNo;
	short stList;
	short spNo;
	short spList;
	short yogenNo; /* a noun and a verb or an adjective (yogen) */
	short yogenList;
	/* By the attribute (zokusei) of the meaning of a noun or of a yogen. */
	short meisiZokList;
	short yogenZokList;
	short jouigoList; /* the meanings of the words that this one can stand for (jouigo = a word of wider meaning) */
	short unitList; /* three phrases together: CATUNIT_* */
	short learnList; /* the pairs registered by the user */
	short learnList2; /* the pairs learnt */
	short imi; /* the meanings of the word */
};

/* CAT_KH::state: the word of the phrase */
#define CATKH_NOT 0 /* as the analysis gives it */
#define CATKH_FIX 1 /* chosen by a category */
#define CATKH_TMP 2 /* the same, but the phrases before and after it go with two different words */

/* A word found by its category, with the one that it goes with. */
struct CAT_KH {
	short state; /* CATKH_* */
	/* How well it goes with the phrases beside it: 1 = the best, 0 = there is nothing. */
	short fitNext;
	short fitNext2; /* with the one after the next */
	short fitPrev;
	short fitPrev2;
	short kohoNo; /* CAnalysis::kohoNoA or kohoNoB */
	TANGO_INF tango;
	unsigned char hinsi[16];
	unsigned short pairHyoki[66]; /* the other word, or both of them with CATPAIR_SEPARATOR */
};

/* The word that B is to take if it goes with C at least as well as the present one goes with the phrase before. */
struct CAT_NEW {
	short kohoNo;
	TANGO_INF tango;
	unsigned char hinsi[16];
	unsigned short pairHyoki[66];
};

#endif
