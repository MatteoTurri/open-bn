/*
 * What the library offers to the input method: the sessions of the engine, and the dictionaries for the utilities.
 */

#ifndef ATOK12ENGINE_ATOKENGINEATTACH_H
#define ATOK12ENGINE_ATOKENGINEATTACH_H

class CAtokDic;
struct tagCMNPAC;
struct tagUTPAC;

/* The converters of atokcodeconv.so: the last argument is the code for a character that has no conversion. */
typedef int (*SJIS2UCS)(unsigned char *src, int src_len, unsigned short *dst, int dst_size, unsigned short def);
typedef int (*UCS2SJIS)(const unsigned short *src, int src_len, unsigned char *dst, int dst_size, unsigned short def);

extern SJIS2UCS psjis2ucs;
extern UCS2SJIS pucs2sjis;

extern "C" {
/* 0 if a converter is missing. */
int AtokEngineAttach(SJIS2UCS sjis2ucs, UCS2SJIS ucs2sjis);
int AtokEngineDettach(void);
void *AtokCreateSession(void *parm);
int AtokDestroySession(void *session);
int AtokCommunicate(unsigned short cmd, void *session, void *msg);
}

CAtokDic *DICUT_new_CAtokDic(void);
void DICUT_delete_CAtokDic(CAtokDic *dic);
int DICUT_CallDicCmn(CAtokDic *dic, unsigned long no, tagCMNPAC *pac);
int DICUT_CallDicUtl(CAtokDic *dic, unsigned long no, tagUTPAC *pac);

#endif
