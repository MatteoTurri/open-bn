/*
 * CLinkMrp: a phrase (bunsetu) made of the morphemes that an application gives for the text beside the cursor, where
 * the conversion begins. The text is divided by the application, that says the part of speech of each piece.
 */

#ifndef ATOK12ENGINE_LINKMRP_H
#define ATOK12ENGINE_LINKMRP_H

class CAnalysis;
struct HTBL2;

/* The part of speech of a morpheme, the low nine bits. */
#define MRPHIN_MASK 0x1FF
#define MRPHIN_SUUSI 22  /* a numeral */
#define MRPHIN_TEINEI_1 39 /* the polite prefixes, "o" and "go" */
#define MRPHIN_TEINEI_2 40
#define MRPHIN_HOJO 100 /* the auxiliary words (hojo) */
#define MRPHIN_HOJO_END 155
#define MRPHIN_GOBI 161 /* the inflected endings (gobi) */
#define MRPHIN_FUZO 281 /* the attached words (fuzokugo) */
#define MRPHIN_KIGOU 491 /* the signs */
#define MRPHIN_KUTEN 492 /* the full stop */
#define MRPHIN_TOUTEN 493 /* the comma */
#define MRPHIN_WORD_KIGOU 494 /* the signs that count as words */
#define MRPHIN_WORD_KIGOU_END 496
#define MRPHIN_WORD_OTHER 500 /* the pieces of any other kind, that count as words too */
#define MRPHIN_KOSU 512
/* Those before MRPHIN_HOJO are words that stand alone (jiritugo). */
#define IS_MRP_JIRITU(hin) (((hin) & MRPHIN_MASK) > 0 && ((hin) & MRPHIN_MASK) < MRPHIN_HOJO)
#define IS_MRP_WORD(hin) \
	(IS_MRP_JIRITU(hin) \
	    || (((hin) & MRPHIN_MASK) >= MRPHIN_WORD_KIGOU && ((hin) & MRPHIN_MASK) < MRPHIN_WORD_KIGOU_END) \
	    || ((hin) >= MRPHIN_WORD_OTHER && (hin) < MRPHIN_KOSU))
#define IS_MRP_HOJO(hin) ((hin) >= MRPHIN_HOJO && (hin) < MRPHIN_HOJO_END)
#define IS_MRP_GOBI(hin) (((hin) & MRPHIN_MASK) >= MRPHIN_GOBI && ((hin) & MRPHIN_MASK) < MRPHIN_FUZO)
#define IS_MRP_FUZO(hin) (((hin) & MRPHIN_MASK) >= MRPHIN_FUZO && ((hin) & MRPHIN_MASK) < MRPHIN_KIGOU)

/* The direction in which the phrase grows from the cursor. */
#define MRPDIR_BACK (-1)
#define MRPDIR_FORWARD 1

/* CLinkMrp::ChkMrpType() */
#define MRPTYPE_GOBI 1
#define MRPTYPE_FUZO 2
#define MRPTYPE_JIRITU 4

/* The parts of speech of the engine (HIN_*) for those of the words that stand alone. */
#define HINCONV_KOSU 97
extern unsigned short HinConvTable[HINCONV_KOSU];

/*
 * num is the number of the morphemes; hyokiPos and yomiPos say where each one begins in the text (hyoki) and in its
 * reading (yomi), with the end of the last one after them.
 */
class CLinkMrp {
public:
	CLinkMrp(CAnalysis *analysis);
	~CLinkMrp();
	/*
	 * The phrase that ends or begins at the cursor (csr, in the text). Returns 1 if its word is in the
	 * dictionaries, 0 if it is not or there is no phrase.
	 */
	int CreateBunsetu(unsigned short *hyoki, unsigned char *yomi, int num, int csr, long *hyokiPos, long *yomiPos,
	    unsigned short *hinsi, int dir, int &yomiStart, int &yomiLen, int &hyokiStart, int &hyokiLen, HTBL2 *&info);
	/* Whether the morpheme after `no`, in the direction dir, belongs to the same phrase. */
	int AddBunsetu(unsigned short *hyoki, unsigned char *yomi, int num, int csr, long *hyokiPos, long *yomiPos,
	    unsigned short *hinsi, int dir, int &no, HTBL2 *&info);
	int GetCsrPos(long *hyokiPos, int len, int csr, int num, int dir);
	int GetHinsi(unsigned short *hinsi, int no, int num, int dir, short &front, short &back);

	/* What two morphemes are, one after the other (front, back), and whether the phrase goes on over them. */
	int ChkSusiPercent(unsigned short *hyoki, short front, short back);
	int ChkAnyKutou(short front, short back);
	int ChkTeineiJiritu(short front, short back);
	int ChkAnyHojo(short front, short back);
	int ChkHojoGobiFuzo(short front, short back);
	int ChkJirituGobiFuzo(short front, short back);
	int ChkGobiFuzoFuzo(short front, short back);
	int PlsSusiPercent(int dir);
	int PlsAnyKutou(int dir);
	int PlsTeineiJiritu(int dir);
	int PlsDousiFuzoTbl(int dir, int &no);

	/*
	 * Puts the morphemes from `first` to `last` together. Returns the number of the last one that is a word, -1 if
	 * there is none or if one is a sign.
	 */
	int SetDataMember(int first, int last, long *hyokiPos, long *yomiPos, unsigned short *hinsi, HTBL2 *&info);
	/* Adds a morpheme to the phrase; the last number is not used. */
	void SetData(long yomiStart, long yomiLen, int hyokiStart, int hyokiLen, long hyokiSize, long fuzoLen, long,
	    HTBL2 *&info);
	void SetData2(long yomiStart, long yomiLen, long hyokiStart, long hyokiLen, short type, HTBL2 *&info);
	void HtblInit(HTBL2 *&info);
	int ChkMrpType(short hinsi, unsigned short *hinsiTbl, int no);
	/* Whether the ending of a predicate can be followed by a noun (rentai). */
	int YogenRentaiChk(unsigned char *yomi, int len);

private:
	int yomiStart;
	int yomiLen;
	int hyokiStart;
	int hyokiLen;
	unsigned short wordHinsi; /* HIN_* */
	CAnalysis *analysis;
};

#endif
