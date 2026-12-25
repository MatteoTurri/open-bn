/*
 * The functions in C of CUTGlobalApi, for the dictionary utility: but for the first three, that make, set and delete
 * the instance, a DUT function is the method UTAPI of the same name. Its result is also -1 if there is no instance and,
 * but for a few of them, if an argument that must be there is 0.
 */

#include "constatok.h"
#include "constcmnt.h"
#include "utglobalapi.h"

extern "C" {

void *DUTCreateInst(ATOKSTATUS *status, int activeNo, unsigned char **names, unsigned char *userName)
{
	CUTGlobalApi *api;

	api = new CUTGlobalApi;
	if (api)
		api->SetAtokStatus(status, activeNo, names, userName);
	return api;
}

void *DUTResetInst(void *inst, ATOKSTATUS *status, int activeNo, unsigned char **names, unsigned char *userName)
{
	CUTGlobalApi *api = (CUTGlobalApi *)inst;

	if (api)
		api->SetAtokStatus(status, activeNo, names, userName);
	return api;
}

void DUTDestroyInst(void *inst)
{
	CUTGlobalApi *api = (CUTGlobalApi *)inst;

	if (api)
		delete api;
}

int DUTTangoFile(void *inst, unsigned char *yomi, unsigned short *hyoki, int hinsi, int handle, int append)
{
	CUTGlobalApi *api = (CUTGlobalApi *)inst;
	int ret = -1;

	if (api && yomi && hyoki)
		ret = api->UTAPITangoFile(yomi, hyoki, hinsi, handle, append);
	return ret;
}

int DUTTangoAppend(void *inst, unsigned char *yomi, unsigned short *hyoki, unsigned char *name, int bothCases,
    int hinsi)
{
	CUTGlobalApi *api = (CUTGlobalApi *)inst;
	int ret = -1;

	if (api && yomi && hyoki && name)
		ret = api->UTAPITangoAppend(yomi, hyoki, name, bothCases, hinsi);
	return ret;
}

int DUTTangoDelete(void *inst, unsigned char *yomi, unsigned short *hyoki, unsigned char *name, int hinsi)
{
	CUTGlobalApi *api = (CUTGlobalApi *)inst;
	int ret = -1;

	if (api && yomi && hyoki && name)
		ret = api->UTAPITangoDelete(yomi, hyoki, name, hinsi);
	return ret;
}

int DUTTangoChange(void *inst, unsigned char *yomi, unsigned short *hyoki, unsigned char *newYomi,
    unsigned short *newHyoki, int hinsi, int newHinsi, int kind, int newKind, int unused, unsigned char *name)
{
	CUTGlobalApi *api = (CUTGlobalApi *)inst;
	int ret = -1;

	if (api && yomi && hyoki && newYomi && newHyoki && name)
		ret =
		    api->UTAPITangoChange(yomi, hyoki, newYomi, newHyoki, hinsi, newHinsi, kind, newKind, unused, name);
	return ret;
}

int DUTYoureiCheck(void *inst, unsigned char *yomi, unsigned short *hyoki, int hinsi, int *kosu,
    unsigned char *hinsiTbl, int *count, unsigned char *name, int wordNo)
{
	CUTGlobalApi *api = (CUTGlobalApi *)inst;
	int ret = -1;

	if (api && yomi && hyoki && kosu && hinsiTbl && name)
		ret = api->UTAPIYoureiCheck(yomi, hyoki, hinsi, kosu, hinsiTbl, count, name, wordNo);
	return ret;
}

int DUTYoureiAppend(void *inst, unsigned char *yomi, unsigned short *hyoki, unsigned char *yomi2,
    unsigned short *hyoki2, int hinsi, int hinsi2, unsigned short frontMask, unsigned short backMask,
    unsigned char *name)
{
	CUTGlobalApi *api = (CUTGlobalApi *)inst;
	int ret = -1;

	if (api && yomi && hyoki && yomi2 && hyoki2 && name)
		ret = api->UTAPIYoureiAppend(yomi, hyoki, yomi2, hyoki2, hinsi, hinsi2, frontMask, backMask, name);
	return ret;
}

int DUTMakeDic(void *inst, unsigned char *name, int user, unsigned char *title)
{
	CUTGlobalApi *api = (CUTGlobalApi *)inst;
	int ret = -1;

	if (api && name && title)
		ret = api->UTAPIMakeDic(name, user, title);
	return ret;
}

int DUTDicOpen(void *inst, unsigned char *name, int *handle, int *blockKosu, int write, int checkOnly)
{
	CUTGlobalApi *api = (CUTGlobalApi *)inst;
	int ret = -1;

	if (api && name && handle)
		ret = api->UTAPIDicOpen(name, handle, blockKosu, write, checkOnly);
	return ret;
}

int DUTSearch(void *inst, unsigned char *yomi, unsigned short *hyoki, int *hinsi, int *kind, tagSEARCH *search,
    tagKGRINF *kugiri, unsigned char *hinsiTbl, int flags, int mode, int handle, int *found, int *count, int *percent,
    int *hasKugiri, int *hasCmnt)
{
	CUTGlobalApi *api = (CUTGlobalApi *)inst;
	int ret = -1;

	if (api)
		ret = api->UTAPISearch(yomi, hyoki, hinsi, kind, search, kugiri, hinsiTbl, flags, mode, handle, found,
		    count, percent, hasKugiri, hasCmnt);
	return ret;
}

int DUTGabCollect(void *inst, int handle, int *next, int *found, int extend)
{
	CUTGlobalApi *api = (CUTGlobalApi *)inst;
	int ret = -1;

	if (api && next && found)
		ret = api->UTAPIGabCollect(handle, next, found, extend);
	return ret;
}

int DUTDicClose(void *inst, int handle)
{
	CUTGlobalApi *api = (CUTGlobalApi *)inst;
	int ret = -1;

	if (api)
		ret = api->UTAPIDicClose(handle);
	return ret;
}

int DUTCmntFile(void *inst, unsigned char *yomi, unsigned short *hyoki, int hinsi, int kind, int handle,
    tagCMNTPAC *cmnt, int append, int word)
{
	CUTGlobalApi *api = (CUTGlobalApi *)inst;
	int ret = -1;

	if (api && yomi && hyoki)
		ret = api->UTAPICmntFile(yomi, hyoki, hinsi, kind, handle, cmnt, append, word);
	return ret;
}

int DUTCmntOperation(void *inst, unsigned char *yomi, unsigned short *hyoki, int hinsi, int kind, int hasCmnt,
    unsigned char *name, tagCMNTPAC *cmnt, int *kosu, int mode)
{
	CUTGlobalApi *api = (CUTGlobalApi *)inst;
	int ret = -1;

	if (api && yomi && hyoki)
		ret = api->UTAPICmntOperation(yomi, hyoki, hinsi, kind, hasCmnt, name, cmnt, kosu, mode);
	return ret;
}

} /* extern "C" */
