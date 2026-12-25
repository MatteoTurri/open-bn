/*
 * Constants of the dictionary files (dicheader.h says how they are made) and of the searches in them. No code uses
 * those that have a number for a name, and what they stand for is not known.
 */

#ifndef ATOK12ENGINE_CONSTDIC_H
#define ATOK12ENGINE_CONSTDIC_H

const int DIC_00 = 6;
const int DIC_WORD_MAX = 0x40;
const int DIC_BLOCKINDEX_SIZE = 0x10;
const int DIC_YOMI_MAX = 0x20;
const int DIC_HYOKI_MAX = 0x40;
const int DIC_05 = 0xC;
const int DIC_CODE_SIZE = 0x200;
const int DIC_FILE_VERSION = 7;
const int DIC_YOMI_END = 0xFD;
const int DIC_09 = 0x41;
const int DIC_BLOCK_KOSU_MAX = 0x800;
const int DIC_0B = 0x100;
const int DIC_BLOCKINFO_SIZE = 0x1E;
const int DIC_HINOR_KOSU_MAX = 0xFFFF;
const int DIC_CONT_SIZE_MAX = 0x7FFF;
const int DIC_0F = 0x100;
const int DIC_HINOR_LEN = 4;
const int DIC_11 = 9;
const int DIC_12 = 0xA;
const int DIC_13 = 0xB;
const int DIC_14 = 0xC;
const int DIC_15 = 6;

const short DIC_16 = 7;
const short DIC_17 = 6;
const short DIC_18 = 4;
const short DIC_19 = 1;

const int DIC_1A = 4;
const int DIC_1B = 0x10000;
/*
 * The places and the sizes of the tables of a new file, and the largest parts of a block. Only a dictionary of the user
 * has the three tables before DIC_HINOR_ADDR: in the others the parts of speech are at DIC_CATCANCEL_ADDR.
 */
const int DIC_HEADER_ADDR = 0x100;
const int DIC_HEADER_SIZE = 0x100;
const int DIC_ICHION_ADDR = 0x200;
const int DIC_ICHION_SIZE = 0x300;
const int DIC_CODE_ADDR = 0x500;
const int DIC_CODE_AREA = 0x200;
const int DIC_CATCANCEL_ADDR = 0x700;
const int DIC_CATCANCEL_SIZE = 0x400;
const int DIC_RECCANCEL_ADDR = 0xB00;
const int DIC_RECCANCEL_SIZE = 0x400;
const int DIC_EXC_ADDR = 0xF00;
const int DIC_EXC_SIZE = 0x400;
const int DIC_HINOR_ADDR = 0x1300;
const int DIC_HINOR_SIZE = 0x400;
const int DIC_BC_SIZE_MAX = 0x2000;
const int DIC_BTLINK_LEN = 8;
const int DIC_BTLINK_SIZE_MAX = 0x1800;
const int DIC_BTLINK_MAX = 0x300;
const int DIC_TAIL_SIZE_MAX = 0x3000;
const int DIC_2F = 0xB;
const int DIC_NO_BLOCK = -1;
const int DIC_31 = -1;
const int DIC_32 = -1;
const int DIC_33 = -1;
const int DIC_34 = 1;
const int DIC_35 = 2;
const int DIC_36 = 3;
const int DIC_37 = 4;
const int DIC_38 = 5;
const int DIC_39 = 6;
const int DIC_3A = 7;
const int DIC_3B = (int)0x80000000;
const int DIC_3C = 0x40000000;
const int DIC_3D = (int)0xC0000000;

const char DIC_RESOURCE_NAME[] = "ATOK12DE.DLL";

const int DIC_3F = 0x1000;
const int DIC_40 = 0;
/* The words that CTmpAuto has room for, the bytes of its index and of its records, and the marks of ReflectMark(). */
const int TMPAUTO_WORD_MAX = 0x154;
const int TMPAUTO_INDEX_SIZE = 0x2A8;
const int DIC_43 = 6;
const int TMPAUTO_DATA_SIZE = 0xD52;
const int TMPAUTO_MARK_MAX = 0x16;
const int DIC_46 = 0xA;
const int DIC_47 = 5;
/* Where a word is from: a dictionary of the system, the user, or the engine that has registered it by itself. */
const int TANGOKIND_SYSTEM = 1;
const int TANGOKIND_USER = 2;
const int TANGOKIND_AUTO = 4;

const unsigned char DIC_4B = 0x80;
const unsigned char DIC_4C = 0x40;
const unsigned char DIC_4D = 0x20;
const unsigned char DIC_4E = 0x10;
const unsigned char DIC_4F = 8;
const unsigned char DIC_50 = 4;
const unsigned char DIC_51 = 2;
const unsigned char DIC_52 = 1;
const unsigned char DIC_53 = 0xFF;

const short DIC_54 = 0x400;

/* A candidate (koho) of CLineupKoho, or a word of CLineupInfo (lineupinfo.h). */
const unsigned short KOHO_DELETED = 0x8000;

const short KOHO_SAME_NEXT = 0x4000;
const short KOHO_DIC_MASK = 0x3C00;
const short KOHO_TANGO_MASK = 0x3FF;
const short KOHO_DIC_SHIFT = 0xA;
const short KOHO_NO_MASK = 0x3FFF;

/* The flags of a search, with the TANGOKIND_* that are searched. */
const int SRCHFLAG_BACK = 8; /* backward */
const int SRCHFLAG_CMNT = 0x10; /* only the words with comments */
const int SRCHFLAG_KUGIRI = 0x20; /* not those that the engine has divided or joined, if they have no division */
const int DIC_5E = 0x40;
const int DIC_5F = 0x80;
const int SRCHFLAG_KYOKI = 0x100; /* only the words for which the user has others that go with them (kyoki) */
/* What the word that was found has. */
const int FINDFLAG_CMNT = 0x10000;
const int FINDFLAG_KUGIRI = 0x20000;

/*
 * The kana of the readings that take the sound marks (dakuten, handakuten), the last kana and the two marks: some of
 * the KANA_* of kana.h.
 */
const unsigned char DIC_KANA_U = 0xB3;
const unsigned char DIC_KANA_KA = 0xB6;
const unsigned char DIC_KANA_TO = 0xC4;
const unsigned char DIC_KANA_HA = 0xCA;
const unsigned char DIC_KANA_HO = 0xCE;
const unsigned char DIC_KANA_N = 0xDD;
const unsigned char DIC_DAKUTEN = 0xDE;
const unsigned char DIC_HANDAKUTEN = 0xDF;

#endif
