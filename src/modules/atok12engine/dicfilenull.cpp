/*
 * The dictionary without a file: it has no reading, every search is at its end, and it cannot be opened for writing.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicfilenull.h"
#include "atokerror.h"
#include "srchpac.h"

CDicFileNull::CDicFileNull()
{}

CDicFileNull::~CDicFileNull()
{}

int CDicFileNull::DicOpen()
{
	if (open_mode & FILE_WRITE) {
		error = ATOKERR_NO_FILE;
		return 0;
	}
	return 1;
}

int CDicFileNull::DicClose()
{
	return 1;
}

int CDicFileNull::DicCloseLite()
{
	return 1;
}

int CDicFileNull::CheckDic()
{
	return 1;
}

/* It passes for a dictionary of the user of this version. */
int CDicFileNull::CheckAtokDic(int *version, unsigned long *kind)
{
	if (version)
		*version = ATOKVER_12;
	if (kind)
		*kind = DICKIND_USER;
	return 1;
}

int CDicFileNull::GetHinsi(const unsigned char *yomi, unsigned char *hinOr, unsigned long &tangokan, int &result)
{
	result = 0;
	return 1;
}

int CDicFileNull::GetCont(const unsigned char *yomi, int &result, int loadTail)
{
	result = 0;
	return 1;
}

int CDicFileNull::SearchKey(const unsigned char *yomi, int loadTail)
{
	return 0;
}

int CDicFileNull::Search(tagSRCHPAC *search, tagTANGO *tango, tagKGRINF *kugiri, unsigned long &flags,
    unsigned long *count, unsigned long *percent, tagHYOKIMODE &mode, int &result)
{
	*percent = 100;
	result = SRCHRES_END;
	return 1;
}

int CDicFileNull::GetListRecord(tagSRCHPAC *search, unsigned long &flags, unsigned long *percent, int &result)
{
	*percent = 100;
	result = SRCHRES_END;
	return 1;
}
