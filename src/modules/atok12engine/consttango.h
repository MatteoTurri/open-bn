/*
 * The parts of speech (hinsi) as the dictionaries and the analysis keep them.
 */

#ifndef ATOK12ENGINE_CONSTTANGO_H
#define ATOK12ENGINE_CONSTTANGO_H

/* CDicHinsi::info: the parts that follow the kind of a part of speech in the dictionary. */
const unsigned char HININFO_SUB = 0x80;
const unsigned char HININFO_DELETED = 0x40;
const unsigned char HININFO_ATTR1 = 0x20;
const unsigned char HININFO_ATTR2 = 0x10;
const unsigned char HININFO_ATTR3 = 8;
const unsigned char HININFO_EXTRA = 4;
const unsigned char HININFO_AUTO = 2;

/* The bits of the form of the analysis, byte 10 (HINPOS_MEISHI): the nouns and what makes them. */
const unsigned char HINANL_MEISHI = 0x80;
const unsigned char HINANL_MEISHI_SAHEN = 0x40;
const unsigned char HINANL_SUSHI = 0x20;
const unsigned char HINANL_SETSUBIGO = 8;
const unsigned char HINANL_JOSUSHI = 4;
const unsigned char HINANL_SETTOGO = 2;
const unsigned char HINANL_KANSUSHI = 1;

/* Byte 11 (HINPOS_FUKUSHI): the words that are not inflected, the single kanji and the adjectival nouns (keido). */
const unsigned char HINANL_FUKUSHI = 0x80;
const unsigned char HINANL_RENTAISHI = 0x40;
const unsigned char HINANL_SETSUZOKUSHI = 0x20;
const unsigned char HINANL_KANDOSHI = 0x10;
const unsigned char HINANL_TANKANJI = 8;
const unsigned char HINANL_KEIDO = 2;
const unsigned char HINANL_KEIDO_TARI = 1;

/* Byte 12 (HINPOS_DOSHI): the verbs and the adjectives. HINANL_SAHEN2 is the other verbs in suru. */
const unsigned char HINANL_GODAN = 0x80;
const unsigned char HINANL_ICHIDAN = 0x40;
const unsigned char HINANL_SAHEN = 0x20;
const unsigned char HINANL_ZAHEN = 0x10;
const unsigned char HINANL_SAHEN2 = 8;
const unsigned char HINANL_KAHEN = 4;
const unsigned char HINANL_KEIYOSHI = 2;
const unsigned char HINANL_KEIYOSHI_U = 1;

/* Byte 9 (HINPOS_KOYU): the proper nouns. No code uses these: the KOYU_* below have the same bits. */
const unsigned char HINANL_KOYU_SEI = 0x80;
const unsigned char HINANL_KOYU_MEI = 0x40;
const unsigned char HINANL_KOYU_HOKA = 0x20;
const unsigned char HINANL_KOYU_CHIMEI = 0x10;
const unsigned char HINANL_KOYU_SOSHIKI = 8;
const unsigned char HINANL_KOYU_SHOHIN = 4;
const unsigned char HINANL_KOYU_IPPAN = 2;

/* The kinds of the dictionary; HINKIND_MEISHI_FUKUSHI is both a noun and an adverb. */
const unsigned char HINKIND_MEISHI = 1;
const unsigned char HINKIND_KOYU = 2;
const unsigned char HINKIND_MEISHI2 = 4;
const unsigned char HINKIND_MEISHI3 = 6;
const unsigned char HINKIND_MEISHI_SAHEN = 8;
const unsigned char HINKIND_MEISHI_ZAHEN = 0xA;
const unsigned char HINKIND_MEISHI_KEIDO = 0xC;
const unsigned char HINKIND_MEISHI_SAHEN_KEIDO = 0xE;
const unsigned char HINKIND_FUKUSHI = 0x10;
const unsigned char HINKIND_MEISHI_FUKUSHI = 0x11;
const unsigned char HINKIND_SUSHI = 0x20;
const unsigned char HINKIND_RENTAISHI = 0x40;
const unsigned char HINKIND_SETSUZOKUSHI = 0x42;
const unsigned char HINKIND_KANDOSHI = 0x44;
const unsigned char HINKIND_DOKURITSUGO = 0x46;
const unsigned char HINKIND_SETTOGO = 0x60;
const unsigned char HINKIND_KANSUSHI = 0x62;
const unsigned char HINKIND_SETSUBI = 0x64;
const unsigned char HINKIND_GODAN = 0x80;
const unsigned char HINKIND_ICHIDAN = 0x82;
const unsigned char HINKIND_KAHEN = 0x84;
const unsigned char HINKIND_SAHEN = 0x86;
const unsigned char HINKIND_ZAHEN = 0x88;
const unsigned char HINKIND_SAHEN2 = 0x8A;
const unsigned char HINKIND_KEIYOSHI = 0xA0;
const unsigned char HINKIND_KEIYOSHI_U = 0xA2;
const unsigned char HINKIND_KEIYODOSHI = 0xC0;
const unsigned char HINKIND_KEIDO_TARI = 0xC2;
const unsigned char HINKIND_TANKANJI = 0xE0;

/* The rows of HINKIND_GODAN; the last three have an irregular sound change. No code uses GODAN_NONE. */
const unsigned char GODAN_NONE = 0;
const unsigned char GODAN_WA = 1;
const unsigned char GODAN_KA = 2;
const unsigned char GODAN_GA = 3;
const unsigned char GODAN_SA = 4;
const unsigned char GODAN_TA = 5;
const unsigned char GODAN_NA = 6;
const unsigned char GODAN_BA = 7;
const unsigned char GODAN_MA = 8;
const unsigned char GODAN_RA = 9;
const unsigned char GODAN_HA = 0xA;
const unsigned char GODAN_WA2 = 0xB;
const unsigned char GODAN_KA2 = 0xC;
const unsigned char GODAN_RA2 = 0xD;

/* The bits of HINKIND_SETSUBI: a suffix or a counter, and what it makes of the word before it. */
const unsigned char SETSUBI_CMP_MASK = 0xF3;
const unsigned char SETSUBI_ATTR_MASK = 0xC;
const unsigned char SETSUBI_MAKE_MASK = 0xF0;
const unsigned char SETSUBI_MAKE_MEISHI = 0x80;
const unsigned char SETSUBI_MAKE_SAHEN = 0x40;
const unsigned char SETSUBI_MAKE_ZAHEN = 0x20;
const unsigned char SETSUBI_MAKE_KEIDO = 0x10;
const unsigned char SETSUBI_KIND_MASK = 3;
const unsigned char SETSUBI_JOSUSHI = 2;
const unsigned char SETSUBI_SETSUBIGO = 1;

/* The bits of HINKIND_KOYU. */
const unsigned char KOYU_CMP_MASK = 0xFE;
const unsigned char KOYU_SEI = 0x80;
const unsigned char KOYU_MEI = 0x40;
const unsigned char KOYU_HOKA = 0x20;
const unsigned char KOYU_CHIMEI = 0x10;
const unsigned char KOYU_SOSHIKI = 8;
const unsigned char KOYU_SHOHIN = 4;
const unsigned char KOYU_IPPAN = 2;

/* The sizes of the parts. */
const int HININFO_ATTR1_SIZE = 2;
const int HININFO_ATTR2_SIZE = 3;
const int HININFO_ATTR3_SIZE = 3;

/* How a word was registered by itself (autoKind). */
const unsigned char AUTOKIND_KUGIRI = 1;
const unsigned char AUTOKIND_FUKUGO = 2;
const unsigned char AUTOKIND_MITOROKU = 3;
const unsigned char AUTOKIND_EIJI = 4;
const unsigned char AUTOKIND_KATA = 5;
const unsigned char AUTOKIND_HIRA = 6;
const unsigned char AUTOKIND_FUKUGO_EI = 7;
const unsigned char AUTOKIND_MASK = 7;
const unsigned char AUTOKIND_NONE = 0;
const unsigned char AUTOKIND_MAX = 7;

const int TNG_6F = 0xE; /* nothing uses it */

#endif
