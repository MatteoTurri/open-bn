/*
 * CCmntData: a comment on a word, which says when the word is the right one.
 */

#ifndef ATOK12ENGINE_CMNTDATA_H
#define ATOK12ENGINE_CMNTDATA_H

#include "cmntget.h"

/* The constants with a number for a name (CMT_*) are not used. */
const short CMT_04 = 1;
const short CMT_05 = 2;
const short CMT_06 = 3;
const short CMT_07 = 4;
const short CMT_08 = 5;
const short CMT_09 = 6;
const short CMT_0A = 7;
const short CMT_0B = 8;

/* The number of the comments that the user writes. */
const unsigned char CMNT_ID_USER = 0xFF;

const unsigned short CMNT_INDEX_NONE = 0xFFFF;

const int CMT_0E = 3;

/*
 * The flags of a comment: it is for one part of speech only, it has a string, it has sub strings, the first of them can
 * take the place of the word by itself.
 */
const unsigned char CMNT_ATTR_HINSI = 1;
const unsigned char CMNT_ATTR_STR = 2;
const unsigned char CMNT_ATTR_SUB = 0x10;
const unsigned char CMNT_ATTR_AUTO_SUBST = 0x20;

/* The flag of the first byte of a size that takes two bytes, as TANGO_SIZE_LONG. */
#define CMNT_SIZE_LONG 0x80
/* The size of data that starts with its own length, in one or two bytes. */
#define CMNT_LEN_SIZE(n) ((n) < CMNT_SIZE_LONG ? (n) + 1 : (n) + 2)

class CCmntData {
public:
	CCmntData();
	~CCmntData();
	int Init();
	int Copy(const CCmntData &src);
	int Copy(const CCmntData &src, unsigned long hinsi);
	/* The form of the dictionary file; pos: the length of the data. */
	int SetCmntData(const unsigned char *src, unsigned short &pos);
	int GetCmntData(unsigned char *dst, unsigned short &pos);
	/* 0 if the comment is for all the parts of speech. */
	unsigned long GetCmntHinsiNo() const;
	int IsSameCmntData(const CCmntData &other, unsigned long hinsi);
	int MergeCmntData(const CCmntData &src);
	int SetHinsiInfo(unsigned long hinsi);
	int SetCmntData(const tagCMNTPAC *pac, unsigned long hinsi);
	int GetCmntData(tagCMNTPAC *pac);
	int IsSameCmntData(const tagCMNTPAC *pac, unsigned long hinsi);
	int GetCmntData(tagCMNTGET *get);
	unsigned short GetCmntSize() const { return size; }
	unsigned char GetCmntID() const { return id; }
	unsigned char GetCmntAttr() const { return attr; }
	unsigned char GetCmntAttrEx() const { return hinsiNo; }
	const unsigned short *GetCmntStr() const { return str; }
	unsigned long GetLastError() const { return error; }

private:
	unsigned short size;
	unsigned char id;
	unsigned char attr;
	unsigned char hinsiNo;
	unsigned short str[CMNT_STR_LEN + 1];
	unsigned char subKosu;
	unsigned short *sub[CMNT_KOSU_MAX];
	unsigned long error;
};

#endif
