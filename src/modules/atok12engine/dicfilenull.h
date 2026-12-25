/*
 * CDicFileNull: takes the place of the dictionary of the user when there is none; it is empty and forgets everything.
 */

#ifndef ATOK12ENGINE_DICFILENULL_H
#define ATOK12ENGINE_DICFILENULL_H

#include "dicfileuser.h"

class CDicFileNull : public CDicFileUser {
public:
	CDicFileNull();
	virtual ~CDicFileNull();
	virtual int DicOpen();
	virtual int DicClose();
	virtual int DicCloseLite();
	virtual int CheckDic();
	virtual int CheckAtokDic(int *version, unsigned long *kind);
	virtual int GetHinsi(const unsigned char *yomi, unsigned char *hinOr, unsigned long &tangokan, int &result);
	virtual int GetCont(const unsigned char *yomi, int &result, int loadTail);
	virtual int SearchKey(const unsigned char *yomi, int loadTail);
	virtual int Search(tagSRCHPAC *search, tagTANGO *tango, tagKGRINF *kugiri, unsigned long &flags,
	    unsigned long *count, unsigned long *percent, tagHYOKIMODE &mode, int &result);
	virtual int GetListRecord(tagSRCHPAC *search, unsigned long &flags, unsigned long *percent, int &result);
	virtual unsigned char *GetExcCancel() { return 0; }
	virtual int GetCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind)
	{
		return 0;
	}
	virtual int ReviveCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind)
	{
		return 0;
	}
	virtual int GetRecCancel(tagRECOUT *rec) { return 0; }
	virtual int ReviveRecCancel(tagRECOUT *rec) { return 0; }
	virtual int DeleteWord(const tagTANGO *tango, tagHYOKIMODE &mode) { return 1; }
	virtual int LrnKakari(const tagDICGET *get, unsigned short no) { return 1; }
	virtual int LrnKakari(const tagTANGO *tango) { return 1; }
	virtual unsigned long GetBlockKosu() const { return 0; }
};

#endif
