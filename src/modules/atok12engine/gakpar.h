/*
 * tag_GAK_PAR: a phrase as the learning (gakushu) takes it.
 */

#ifndef ATOK12ENGINE_GAKPAR_H
#define ATOK12ENGINE_GAKPAR_H

struct HTBL2;

struct tag_GAK_PAR {
	unsigned short *hyoki;
	short hyokiSize; /* with the attached words, in bytes */
	unsigned char *yomi;
	unsigned char *yomiAttr;
	unsigned char *yomiState;
	short yomiLen;
	unsigned char *romaji; /* the letters that were typed */
	short *romajiPos;      /* ROMAJIPOS() */
	short romajiLen;
	HTBL2 *info;
	unsigned char gakuYomiLen; /* CConvertEngine::gakuYomiLen */
	unsigned char tangokanLen; /* CConvertEngine::gakuTangokanLen */
	unsigned char kakariNo;    /* the word before it: 0 in GAKPAR_PREV, never set in the others; not used */
};

/* The phrase, and the two before it that can be joined to it. */
#define GAKPAR_THIS 0
#define GAKPAR_PREV 1
#define GAKPAR_PREV2 2
#define GAKPAR_KOSU 3

/* FukuPreChkCore(): what the second phrase must be, so that the two make a compound word (fukugo) */
#define FUKUPRE_NONE 0
#define FUKUPRE_OK 1       /* any phrase */
#define FUKUPRE_MEISHI 2   /* a suffix (setsubigo), if the user has chosen it */
#define FUKUPRE_SETSUBI 3  /* a suffix */
#define FUKUPRE_SUUSI 4    /* not a counter (josuushi), in the place of one */
#define FUKUPRE_SETTOGO 8 /* not a numeral, in the place of one: the first is a prefix of numerals */

/* ATGakuHykChk() */
#define ATOHYOKI_OTHER 0
#define ATOHYOKI_HIRA 1
#define ATOHYOKI_KATA 2
#define ATOHYOKI_EIJI 4

/* GakHinChk() */
#define GAKHIN_YOGEN 1  /* a verb or an adjective */
#define GAKHIN_TAIGEN 2 /* a noun */
#define GAKHIN_HOKA 3   /* an adverb, a prefix ... */
#define GAKHIN_NONE 4

#endif
