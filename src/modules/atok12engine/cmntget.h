/*
 * The comments of a word as the dictionaries take them (tagCMNTPAC) and give them (tagCMNTGET).
 */

#ifndef ATOK12ENGINE_CMNTGET_H
#define ATOK12ENGINE_CMNTGET_H

/* The comments of one part of speech, and the sub strings of one comment. */
const unsigned int CMNT_KOSU_MAX = 5;
/* The longest string. */
const unsigned int CMNT_STR_LEN = 0x40;
/* The longest text for the screen: all the comments of a word, with their sub strings. */
const unsigned int CMNT_TEXT_MAX = 0x50;
/* The longest sub string that can take the place of a word. */
const int CMNT_SUBST_MAX = 0x40;

/* A comment as the user gives it. */
struct tagCMNTPAC {
	unsigned short id;
	unsigned short str[CMNT_STR_LEN + 1];
	int autoSubst; /* the first sub string can take the place of the word by itself: bIsAutoSubstCmnt() */
	unsigned short subKosu;
	unsigned short sub[CMNT_KOSU_MAX][CMNT_STR_LEN + 1];
};

/* A comment to show; the sub strings are those of the dictionary. */
struct tagCMNTGET {
	unsigned short id;
	unsigned short str[CMNT_STR_LEN + 1];
	int autoSubst; /* the first sub string can take the place of the word by itself: bIsAutoSubstCmnt() */
	unsigned short subKosu;
	const unsigned short *sub[CMNT_KOSU_MAX];
};

#endif
