/*
 * EXCEPT: the exceptions of the dictionaries found in a reading, and which of them is applied. An exception (its rule)
 * says where the reading must be cut (kugiri) into phrases.
 */

#ifndef ATOK12ENGINE_EXCEPT_H
#define ATOK12ENGINE_EXCEPT_H

#include "atokdic.h"
#include "excget.h"

class CConvertEngine;

#define EXCEPT_RULE_MAX 16

/* tagEXCGET::attr */
#define EXCATTR_HEAD 0x01 /* only at the start of a phrase */

/* tagEXCGET::fire: the modes of the conversion in which a rule holds */
#define EXCFIRE_NORMAL 0x01
#define EXCFIRE_KOUGO 0x02 /* CConvertEngine::kougoMode */
#define EXCFIRE_JINMEI 0x04 /* HENKANMODE_FUKUGO, FUKUGO_JINMEI */
#define EXCFIRE_CHIMEI 0x08 /* the same, FUKUGO_CHIMEI */
#define EXCFIRE_FUKUGO_ALL 0x10 /* FUKUGO_ALL, for which the two above hold too */

/* EXC_GAK: the phrases that are remembered, in characters */
#define EXCGAK_MAX 200

/* EXC_GAK::flags */
#define EXCGAK_HEAD 0x01 /* a phrase begins here */
#define EXCGAK_USER 0x02 /* the user has cut the phrases here */

/* Rings of rules: from `first` to `last`, that is not in it. */
class EXCEPT {
public:
	EXCEPT() { available = 0; }

	void init(short pos, const CConvertEngine *engine, CAtokDic *dic);
	/* The first len characters of the reading go away. */
	void hosei(unsigned short len);
	void komagireHosei(unsigned short len);
	/* Looks for rules from where it stopped up to start + len; the result is how far start has moved. */
	unsigned short search(unsigned char *yomi, unsigned short start, unsigned short len);
	void skip(unsigned char *yomi, unsigned short pos);
	/* The phrase ends where the rule wants, or it cannot. */
	void success();
	void cancel();
	void load_rule(short next);
	int InitExc(tagEXCGET *get);
	int SearchExc(tagEXCGET *get);
	int GetExc(tagEXCGET *get);
	int GetExcCancel(tagEXCGET *get);
	int SetExcCancel(tagEXCGET *get);

	unsigned short limit;    /* the rules that begin after it are not complete yet */
	unsigned short searched; /* where search() stopped */
	unsigned short base;     /* where the last rule taken begins */
	unsigned short first;
	unsigned short last;
	unsigned short rules[EXCEPT_RULE_MAX]; /* tagEXCGET::data */
	unsigned short lens[EXCEPT_RULE_MAX]; /* tagEXCGET::len_enable: set, never read */
	unsigned short dists[EXCEPT_RULE_MAX]; /* from the beginning of the rule before */
	/* The rule that is being applied: its cuts, and the one that is next. */
	unsigned short kugiriNum;
	short kugiriNo;
	unsigned char kugiri[2];
	int available; /* there are exceptions */
	tagEXCGET get;
	tagANLPAC pac;
	const CConvertEngine *engine;
	CAtokDic *dic;
	unsigned short state; /* EXCSTATE_* */
	unsigned short cut;   /* where the phrase must end */
	short lastCut;        /* where the last one ended, -1 if there is none */
	unsigned short width; /* length of the phrase */
};

/* What the user does with the phrases is learnt (gakushu) here: a rule that he does not follow is cancelled. */
class EXC_GAK {
public:
	void InitExcGak(CConvertEngine *engine, CAtokDic *dic, EXCEPT *except);
	void Init();
	/* The first len characters of the reading go away. */
	void Hosei(unsigned short len);
	/*
	 * A phrase of len characters, and rest more after it; 0 if there are no exceptions, or if a rule could not be
	 * written. user: the user has changed it; learn: the rules can be cancelled or restored even if he has not;
	 * joined: it is not the start of a phrase. yomiLen is not used.
	 */
	int GakuParagraph(unsigned char *yomi, unsigned short yomiLen, unsigned short len, int user, int learn,
	    unsigned short rest, int joined);

private:
	/* A ring, from tail to head. */
	unsigned short tail;
	unsigned short head;
	unsigned char flags[EXCGAK_MAX];
	unsigned char widths[EXCGAK_MAX]; /* the characters up to the end of the phrase */
	unsigned short pos;
	tagEXCGET get;
	CConvertEngine *engine;
	CAtokDic *dic;
	EXCEPT *except;
};

/* An index of a ring of size items, that may be past one of its ends. */
short LoopHosei(short n, short size);
/* EXCFIRE_* */
unsigned char hen_mode(const CConvertEngine *engine);

#endif
