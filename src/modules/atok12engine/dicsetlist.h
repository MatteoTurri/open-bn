/*
 * CDicSetList: goes through the words of a set of dictionaries, in the order of their readings.
 */

#ifndef ATOK12ENGINE_DICSETLIST_H
#define ATOK12ENGINE_DICSETLIST_H

class CDicSet;
class CListTango;
struct tagCATGET;
struct tagHYOKIMODE;
struct tagKGRINF;
struct tagSRCHPAC;
struct tagTANGO;

#define DICSETLIST_KOSU 6
/* The value of current when more than one dictionary is there. */
#define DICSETLIST_MERGED ((unsigned long)-1)

/* Where the search is in one of the dictionaries. */
struct tagLISTSTATE {
	/* The reading (yomi) that comes next. */
	unsigned char yomi[33];
	unsigned long percent;
	/* 1 if the reading has a record, 0 if it is only where the search goes on. */
	int exist;
	/* SRCHRES_* (srchpac.h). */
	int result;
};

class CDicSetList {
public:
	CDicSetList();
	~CDicSetList();
	int Init(CDicSet &set);
	/* The first word of the search; count: the words with its reading, percent: 100 at the end (GetPercent()). */
	int GetListStart(CDicSet &set, tagSRCHPAC *search, tagTANGO *tango, unsigned long &flags, unsigned long *count,
	    unsigned long *percent, tagHYOKIMODE &mode, int &result, tagKGRINF *kugiri, tagCATGET *cat);
	/* The first word of the next reading. */
	int GetList(CDicSet &set, tagSRCHPAC *search, tagTANGO *tango, unsigned long &flags, unsigned long *count,
	    unsigned long *percent, tagHYOKIMODE &mode, int &result, tagKGRINF *kugiri, tagCATGET *cat);
	/* The next word with the same reading. */
	int GetListOnly(CDicSet &set, tagTANGO *tango, unsigned long &flags, unsigned long *percent, int &result,
	    tagKGRINF *kugiri, tagCATGET *cat);
	void NextTango(CDicSet &set);
	/* Makes the list of the words of a reading that more than one dictionary has. */
	int MakeListImage(CDicSet &set, const unsigned char *hinsi, unsigned long &flags, unsigned long *count,
	    tagHYOKIMODE &mode, int &result);
	int GetListTango(tagTANGO *tango, tagKGRINF *kugiri, unsigned long &flags, int &result);
	int GetListKyoki(tagTANGO *tango, tagCATGET *cat, int &result);
	/* Looks for the dictionaries with the next reading; 1 if they are more than one, and exist is then set. */
	int CompareYomi(CDicSet &set, int back, int *exist);
	int CheckSearchingEnd(CDicSet &set);
	unsigned long GetPercent(CDicSet &set);
	unsigned long GetLastError() { return error; }

private:
	tagLISTSTATE states[DICSETLIST_KOSU];
	/* The dictionary with the next reading, or DICSETLIST_MERGED. */
	unsigned long current;
	/* 1 for the dictionaries that have the reading of the last word. */
	int used[DICSETLIST_KOSU];
	/* The next word of list. */
	unsigned long listNo;
	/* Never set: the functions put their errors in CDicSet::error. */
	unsigned long error;
	CListTango *list;
};

#endif
