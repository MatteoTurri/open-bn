/*
 * FUZO_OUT: attached words (fuzokugo) that the user took away from the phrase (CConvertEngine::fuzoFirst) that they had
 * been given to, so that it is not made again.
 */

#ifndef ATOK12ENGINE_FUZOOUT_H
#define ATOK12ENGINE_FUZOOUT_H

#define FUZOOUT_FUZO_MAX 8
#define FUZOOUT_WORD_MAX 16

struct FUZO_OUT {
	short fuzoLen; /* they can be longer than what is kept */
	unsigned char fuzo[FUZOOUT_FUZO_MAX];
	/* What stood beside them: the word that they were attached to, or that of the phrase after them. */
	short prevLen;
	short nextLen;
	unsigned char word[FUZOOUT_WORD_MAX];
};

#define FUZOOUT_MAX 32

#endif
