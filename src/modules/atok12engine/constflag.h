/*
 * Constants of the analysis: the bits of the parts of speech (hinsi). Of those whose name has only a number the meaning
 * is not known. Of all the FLG_* only FLG_34 is used.
 */

#ifndef ATOK12ENGINE_CONSTFLAG_H
#define ATOK12ENGINE_CONSTFLAG_H

const unsigned char FLG_00 = 0x80;
const unsigned char FLG_01 = 0x40;
const unsigned char FLG_02 = 0x20;
const unsigned char FLG_03 = 0x10;
const unsigned char FLG_04 = 8;
const unsigned char FLG_05 = 7;
const unsigned char FLG_MEISHI = 0x80;
const unsigned char FLG_MEISHI_SAHEN = 0x40;
const unsigned char FLG_SUSHI = 0x20;
const unsigned char FLG_SETSUBIGO = 8;
const unsigned char FLG_JOSUSHI = 4;
const unsigned char FLG_SETTOGO = 2;
const unsigned char FLG_KANSUSHI = 1;
const unsigned char FLG_FUKUSHI = 0x80;
const unsigned char FLG_RENTAISHI = 0x40;
const unsigned char FLG_SETSUZOKUSHI = 0x20;
const unsigned char FLG_KANDOSHI = 0x10;
const unsigned char FLG_TANKANJI = 8;
const unsigned char FLG_12 = 4;
const unsigned char FLG_KEIDO = 2;
const unsigned char FLG_KEIDO_TARI = 1;
const unsigned char FLG_GODAN = 0x80;
const unsigned char FLG_ICHIDAN = 0x40;
const unsigned char FLG_SAHEN = 0x20;
const unsigned char FLG_ZAHEN = 0x10;
const unsigned char FLG_SAHEN2 = 8;
const unsigned char FLG_KAHEN = 4;
const unsigned char FLG_KEIYOSHI = 2;
const unsigned char FLG_KEIYOSHI_U = 1;
const unsigned char FLG_1D = 0xFF;
const unsigned char FLG_KOYU_SEI = 0x80;
const unsigned char FLG_KOYU_MEI = 0x40;
const unsigned char FLG_KOYU_HOKA = 0x20;
const unsigned char FLG_KOYU_CHIMEI = 0x10;
const unsigned char FLG_KOYU_SOSHIKI = 8;
const unsigned char FLG_KOYU_SHOHIN = 4;
const unsigned char FLG_KOYU_IPPAN = 2;
const unsigned char FLG_25 = 1;
/* The high half of the byte HINPOS_KOUSEI: what the word is for the proofreading (kousei). */
const unsigned char ANLHIN_KOUSEI_MASK = 0xF0;
const unsigned char ANLHIN_KOUSEI_KIND = 0x70;
const unsigned char KOUSEI_INFO_0 = 0;
const unsigned char KOUSEI_INFO_KEITAI = 1; /* in the polite style */
const unsigned char KOUSEI_INFO_JOUTAI = 2; /* in the plain style */
const unsigned char KOUSEI_INFO_RANUKI = 3; /* a verb without its "ra" (ranuki) */
const unsigned char KOUSEI_INFO_JYOSHI_NO = 4; /* a word with the particle "no" in it: JYOSHI_NO */
const unsigned char KOUSEI_INFO_JYOSHI_DE = 5; /* with "de", "ga", "wo" */
const unsigned char KOUSEI_INFO_JYOSHI_GA = 6;
const unsigned char KOUSEI_INFO_JYOSHI_WO = 7;
const unsigned char ANLHIN_KOUSEI_RENTAI = 0x80; /* with ANLHIN_KOUSEI_KIND: it has a modifier (syusyoku) in it */
const unsigned char ANLHIN_KOUSEI_NONE = 0xF0; /* there is no information */
const unsigned char FLG_32 = 0x80;
const unsigned char FLG_33 = 0x40;
const unsigned char FLG_34 = 0x10;
const unsigned char ANLHIN_WRONG_KANA = 8; /* byte 6: the word is written with a wrong use of kana */
/* The parts of speech in the form of the analysis: byte 7, how the word was registered by itself. */
const unsigned char ANLHIN_AUTOKIND_MASK = 0xF;
const unsigned char FLG_37 = 0xF;
const unsigned char ANLHIN_AUTO_KUGIRI = 1;
const unsigned char ANLHIN_AUTO_FUKUGO = 2;
const unsigned char ANLHIN_AUTO_MITOROKU = 3;
const unsigned char ANLHIN_AUTO_EIJI = 4;
const unsigned char ANLHIN_AUTO_KATA = 5;
const unsigned char ANLHIN_AUTO_HIRA = 6;
const unsigned char ANLHIN_AUTO_FUKUGO_EI = 7;
/* Byte 8, what the word does not have: APPINFO_* of tangoinfoedit.h, inverted by CAnalysis. */
const unsigned char ANLHIN_NO_SYSTEM_CMNT = 0x80;
const unsigned char ANLHIN_NO_BUNYA_2 = 0x40;
const unsigned char ANLHIN_NO_BUNYA_1 = 0x20;
const unsigned char ANLHIN_NO_IMI = 0x10;  /* the word has no meaning (imi) to compare */
const unsigned char ANLHIN_NO_KYOKI = 8; /* the user has given the word no category (kyoki) */
const unsigned char FLG_44 = 4;
const unsigned char ANLHIN_NO_USER_CMNT = 2;
const unsigned char ANLHIN_NO_KAKARI = 1; /* no word of the reading was ever learnt: it has no relation (kakari) */
const unsigned char ANLHIN_KOYU_SEI = 0x80;
const unsigned char ANLHIN_KOYU_MEI = 0x40;
const unsigned char ANLHIN_KOYU_HOKA = 0x20;
const unsigned char ANLHIN_KOYU_CHIMEI = 0x10;
const unsigned char ANLHIN_KOYU_SOSHIKI = 8;
const unsigned char ANLHIN_KOYU_SHOHIN = 4;
const unsigned char ANLHIN_KOYU_IPPAN = 2;
const unsigned char ANLHIN_KOYU_MASK = 0xFE;
/* Byte 10, the nouns. */
const unsigned char ANLHIN_MEISHI = 0x80;
const unsigned char ANLHIN_MEISHI_SAHEN = 0x40;
const unsigned char ANLHIN_SUSHI = 0x20;
const unsigned char ANLHIN_SETSUBIGO = 8;
const unsigned char ANLHIN_JOSUSHI = 4;
const unsigned char ANLHIN_SETTOGO = 2;
const unsigned char ANLHIN_KANSUSHI = 1;
const unsigned char ANLHIN_FUKUSHI = 0x80;
const unsigned char ANLHIN_RENTAISHI = 0x40;
const unsigned char ANLHIN_SETSUZOKUSHI = 0x20;
const unsigned char ANLHIN_KANDOSHI = 0x10;
const unsigned char ANLHIN_TANKANJI = 8;
const unsigned char ANLHIN_KEIDO = 2;
const unsigned char ANLHIN_KEIDO_TARI = 1;
/* Byte 12, the verbs and the adjectives. */
const unsigned char ANLHIN_GODAN = 0x80;
const unsigned char ANLHIN_ICHIDAN = 0x40;
const unsigned char ANLHIN_SAHEN = 0x20;
const unsigned char ANLHIN_ZAHEN = 0x10;
const unsigned char ANLHIN_SAHEN2 = 8;
const unsigned char ANLHIN_KAHEN = 4;
const unsigned char ANLHIN_KEIYOSHI = 2;
const unsigned char ANLHIN_KEIYOSHI_U = 1;
/*
 * Bytes 13 and 14, the row of the kana of a verb that is GODAN. WA2, KA2 and RA2 are the verbs of these rows with an
 * irregular form.
 */
const unsigned char ANLHIN_GODAN_WA = 0x80;
const unsigned char ANLHIN_GODAN_KA = 0x40;
const unsigned char ANLHIN_GODAN_GA = 0x20;
const unsigned char ANLHIN_GODAN_SA = 0x10;
const unsigned char ANLHIN_GODAN_TA = 8;
const unsigned char ANLHIN_GODAN_NA = 4;
const unsigned char ANLHIN_GODAN_BA = 2;
const unsigned char ANLHIN_GODAN_MA = 1;
const unsigned char ANLHIN_GODAN_RA = 0x80;
const unsigned char ANLHIN_GODAN_HA = 0x40;
const unsigned char ANLHIN_GODAN_WA2 = 0x20;
#define ANLHIN_GODAN_KA2 0x10
#define ANLHIN_GODAN_RA2 8
const unsigned char FLG_70 = 0x80;
const unsigned char FLG_71 = 0x40;
const unsigned char FLG_72 = 0x80;
const unsigned char FLG_73 = 0x40;
const unsigned char FLG_74 = 1;
const unsigned char FLG_75 = 0x80;
const unsigned char FLG_76 = 0x40;
const unsigned char FLG_77 = 0x20;
const unsigned char FLG_78 = 0x10;
const unsigned char FLG_79 = 8;

/* All the verbs, and the nouns that are neither a numeral nor a part of a word. */
#define ANLHIN_DOSHI \
	(ANLHIN_GODAN | ANLHIN_ICHIDAN | ANLHIN_SAHEN | ANLHIN_ZAHEN | ANLHIN_SAHEN2 | ANLHIN_KAHEN)
#define ANLHIN_MEISHI_FUTSU (ANLHIN_MEISHI | ANLHIN_MEISHI_SAHEN)
/* The same with the suffixes and the counters, that make a noun of the whole phrase. */
#define ANLHIN_MEISHI_ALL (ANLHIN_MEISHI_FUTSU | ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI)

#endif
