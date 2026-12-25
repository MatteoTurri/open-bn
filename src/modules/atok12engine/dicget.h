/*
 * tagDICGET: a word that a dictionary gives to the analysis.
 */

#ifndef ATOK12ENGINE_DICGET_H
#define ATOK12ENGINE_DICGET_H

/* The bytes of the parts of speech that tell the words apart, up to HINPOS_DOSHI. */
#define HINSI_WORD_SIZE 13

struct tagDICGET {
	int found; /* 1, 2 if only longer readings begin with yomi, 0 if there is nothing */
	unsigned char *yomi; /* the reading */
	unsigned short *hyoki; /* the written form, in UCS-2 */
	/* The number of the candidate, its form with okurigana (TANGO_OKURI_MASK) and TMPGET_AUTO: HTBL2::hyokiNo. */
	unsigned long okuri;
	unsigned long hyokiLen; /* in characters */
	/*
	 * The parts of speech that are searched, or those of the word to learn, in the form of the analysis. For
	 * LrnKakari(), and in hinsi for GetKakari(), only six of its bytes: CAnalysis::GKakariMain().
	 */
	unsigned char *kakari;
	unsigned char *hinsi; /* those that were found, in the same form */
	unsigned long tangokan; /* how much shorter than the reading its short stem (tan-gokan) is, 0 = none */
	unsigned long timeInfo; /* when the word was last used (CDicHeader::timeInfo), 0 = never */
	unsigned long appInfo; /* APPINFO_* */
};

#endif
