/*
 * CDicFileUser: the dictionary of the user, that learns.
 */

#ifndef ATOK12ENGINE_DICFILEUSER_H
#define ATOK12ENGINE_DICFILEUSER_H

#include "dicfile.h"
#include "kyokibuf.h"
#include "recoverbuf.h"

#define DICFILE_EXC_SIZE 0x400

class CDicFileUser : public CDicFile {
	friend class CDicSet;

public:
	CDicFileUser();
	virtual ~CDicFileUser();
	virtual int DicOpen();
	/* Writes the tables that have changed. */
	virtual int DicClose();
	virtual int GetCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind);
	virtual int ReviveCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind);
	virtual int SetCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind);
	virtual int SetCatCancelAll(const unsigned short *key, const unsigned short *hyoki);
	virtual int GetRecCancel(tagRECOUT *rec);
	virtual int SetRecCancel(const tagRECOUT *rec, unsigned long write);
	virtual int ReviveRecCancel(tagRECOUT *rec);
	virtual int AppendWord(const tagTANGO *tango, tagHYOKIMODE &mode, const tagKGRINF *kugiri, int limit);
	virtual int DeleteWord(const tagTANGO *tango, tagHYOKIMODE &mode);
	virtual int LrnKakari(const tagDICGET *get, unsigned short no);
	virtual int LrnKakari(const tagTANGO *tango);
	virtual int WriteNewFile(const unsigned char *title);
	/* The exceptions (CAtokDicExcept) that the user has refused, 0 if the file is in use or cannot be opened. */
	virtual unsigned char *GetExcCancel();
	/* The parts of speech learnt last for the reading, if it was after the word `no` (kakari). */
	virtual int GetKakari(tagDICGET *get, unsigned short no);
	/* Adds or replaces a word; flags: tagDICGET::tangokan and DICFILE_KEEP_TIME. */
	virtual int AppendWord(const unsigned char *yomi, CTangoInfoEdit &tango, tagHYOKIMODE &mode,
	    unsigned long flags);
	/* Makes the word `no` the last one in use. */
	virtual void ChgTimeInfo(unsigned short no);
	virtual void IncTimeInfo(unsigned long &time);

protected:
	CKyokiBuf catCancel;
	CRecoverBuf recCancel;
	unsigned char exc[DICFILE_EXC_SIZE];
	int excChanged;
};

#endif
