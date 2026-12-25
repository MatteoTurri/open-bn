/*
 * CAtokDicExcept: the exceptions of the dictionaries, rules on where a reading must be cut into phrases.
 */

#ifndef ATOK12ENGINE_ATOKDICEXCEPT_H
#define ATOK12ENGINE_ATOKDICEXCEPT_H

#include "atoklist.h"
#include "excget.h"

class CAtokDicExcept {
public:
	CAtokDicExcept() { loaded = 0; }

	int SearchInit(tagEXCGET *get)
	{
		get->state = 0;
		return 1;
	}
	int Search(tagEXCGET *get);
	int Get(tagEXCGET *get);
	int GetCancel(tagEXCGET *get);
	int SetCancel(tagEXCGET *get);
	void LoadExceptData();
	void LoadExceptBuf(const unsigned char *p) { list.LoadCancel(p); }
	void SaveExceptBuf(unsigned char *p) { list.SaveCancel(p); }

private:
	CAtokList list;
	int loaded;
};

#endif
