/*
 * Constants of CSiji: the sizes of its tables and the ways of looking for the antecedent (senkousi) of a pointing word.
 */

#ifndef ATOK12ENGINE_CONSTSIJI_H
#define ATOK12ENGINE_CONSTSIJI_H

const int SIJI_00 = 1;

/* How many sentences (bun) before the pointing word the antecedent can be. */
const short SENKOUSI_BUN_MAX = 4;
/* The same for each way of finding it: SIJICAT_*. SIJICAT_BUBUN is never looked for. */
const short SENKOUSI_BUN_KANZEN = 4;
const short SENKOUSI_BUN_BUBUN = 3;
const short SENKOUSI_BUN_JOUIGO = 3;
const short SENKOUSI_BUN_DAIKOU = 3;
/* The same for the pointing words that are nouns. */
const short SENKOUSI_BUN_MEISI = 2;

/* CRingBunsetuBuf: characters, phrases. RING_ORDER_SIZE and RING_POINT_SIZE are not used. */
const short RING_YOMI_SIZE = 500;
const short RING_BUNSETU_SIZE = 40;
const short RING_ORDER_SIZE = 40;
const short RING_POINT_SIZE = 40;
const short SENKOUSI_DISTANCE_MAX = 40; /* phrases between the pointing word and the antecedent */

/* CSiji::catKind: how the word after the pointing word goes with the antecedent */
const short SIJICAT_KANZEN = 1; /* it is the same word (kanzen itti = complete agreement) */
const short SIJICAT_BUBUN = 2;  /* it is the end of the antecedent (bubun itti = partial agreement) */
const short SIJICAT_JOUIGO = 4; /* it has a wider meaning (jouigo), as "city" for the name of one */
const short SIJICAT_DAIKOU = 8; /* it is in a category with the antecedent, that takes the place of the pointing word */
/* CSiji::catKinds also has the kind of the pointing word. */
const short SIJICAT_RENTAI = 0x10; /* "kono": it modifies a noun */
const short SIJICAT_MEISI = 0x20; /* "kore": it is a noun */
const short SIJICAT_SONO = 0x40; /* "sono": it also stands for "of it" */

const short SIJI_RENTAI_FORMS = 5; /* the pointing words of each of SIJITYPE_* that modify a noun */
#define SIJI_MEISI_FORMS 2 /* those that are nouns: "kore", "korera" */

/* CSiji::keitai: the words that look for a category with the antecedent */
const short SIJIKEITAI_KAKARI = 0x10; /* only the pointing word and the one that it goes with */
const short SIJIKEITAI_KAKU_X = 0x21; /* also another phrase of the same predicate, after the pointing word */
const short SIJIKEITAI_KAKU_Y = 0x22; /* the same, before the pointing word */

/* The first character of a pointing word. */
const short SIJITYPE_KO = 1;
const short SIJITYPE_SO = 2;
const short SIJITYPE_A = 3;
const short SIJITYPE_DO = 4;

#endif
