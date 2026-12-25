/*
 * CListTango: the words of a record of the dictionary that a search gives one after the other.
 */

#ifndef ATOK12ENGINE_LISTTANGO_H
#define ATOK12ENGINE_LISTTANGO_H

struct tagCATGET;
struct tagKGRINF;
struct tagLISTTANGO;
struct tagTANGO;

class CListTango {
public:
	CListTango();
	~CListTango();
	int Init();
	/* The reading (yomi) of all the words. */
	void SetKey(const unsigned char *yomi);
	/* The word n; 0 if there are not so many. The first form takes the division (kugiri) if flags has it. */
	int GetAt(unsigned long n, tagTANGO *tango, tagKGRINF *kugiri, unsigned long &flags);
	int GetAt(unsigned long n, tagTANGO *tango, tagCATGET *info);
	/* Adds the word if it is not there; setKind: takes its kind in any case. */
	int Add(const tagTANGO *tango, const tagKGRINF *kugiri, const tagCATGET *info, unsigned long flags,
	    int setKind);
	int IsExist(const tagTANGO *tango, const tagKGRINF *kugiri, unsigned long flags, int setKind);
	int Delete(const tagTANGO *tango);
	unsigned long GetCount();
	unsigned long GetLastError() { return error; }

private:
	unsigned char key[33];
	tagLISTTANGO *first;
	unsigned long error;
};

#endif
