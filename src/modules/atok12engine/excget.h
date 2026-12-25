/*
 * tagEXCGET: a search in the exceptions of the dictionaries, one character at a time, and what it found.
 */

#ifndef ATOK12ENGINE_EXCGET_H
#define ATOK12ENGINE_EXCGET_H

struct tagEXCGET {
	short state; /* of the trie (CAtokList), 0 at the beginning */
	unsigned char c; /* the next character */
	unsigned short len; /* of the reading that the state stands for */
	/* The rule that ends with c: its number, the length of its reading. */
	unsigned short data;
	unsigned short len_enable;
	unsigned char fire; /* EXCFIRE_* */
	unsigned char attr; /* EXCATTR_* */
	unsigned short kugiri_num; /* how many cuts it has */
	unsigned char kugiri[2]; /* the length of the phrase before each cut */
	int cancel; /* the user has cancelled it */
	unsigned char *str; /* its reading, for cancel */
};

#endif
