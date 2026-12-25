/*
 * The words that the engine registers by itself.
 */

#ifndef ATOK12ENGINE_AUTOAPPEND_H
#define ATOK12ENGINE_AUTOAPPEND_H

/*
 * Words divided in another way (kugiri), compound (fukugo), unknown (mitoroku), changed afterwards (ato) into letters,
 * katakana or hiragana, and compound with letters where the two parts meet (GAKU_FUKUGO_EI).
 */
enum {
	APPENDWORD_KUGIRI,
	APPENDWORD_FUKUGO,
	APPENDWORD_MITOROKU,
	APPENDWORD_ATO_EIJI,
	APPENDWORD_ATO_KATA,
	APPENDWORD_ATO_HIRA,
	APPENDWORD_FUKUGO_EI,
	APPENDWORD_KOSU
};

/* Where they go. */
#define AUTOAPPEND_NONE 0
#define AUTOAPPEND_USER 1
#define AUTOAPPEND_TMP 2
/* To the user's dictionary the second time. */
#define AUTOAPPEND_TMP_USER 3
#define AUTOAPPEND_KOSU 4

#endif
