/*
 * CDicProperty: the settings of the dictionaries. A copy of a part of them is in the memory of MapSharedMem().
 */

#ifndef ATOK12ENGINE_DICPROPERTY_H
#define ATOK12ENGINE_DICPROPERTY_H

#include "autoappend.h"
#include "hyokimode.h"
#include "memutil.h"

/* The sets of dictionaries. */
#define DICSET_KOSU 10
#define DICSET_ASSIST_KOSU 4
#define DICSET_TITLE_SIZE 67

/* The longest name of a file, of a user or of a host. */
#define DICSET_NAME_MAX 260

/* tagDICSETMODE::aiGaku: whether the words that go together (kyoki) are learnt. */
#define AIGAKU_NONE 0
#define AIGAKU_SURE 1 /* only if a known pair chose the word (CATSET_KYOKI), or two nouns with nothing between them */
#define AIGAKU_ALL 2

/* The files of a set. */
struct tagDICFILESET {
	unsigned long no;
	unsigned char *user;
	unsigned char *system;
	unsigned char *assist[DICSET_ASSIST_KOSU];
};

/* The settings of a set. */
struct tagDICSETMODE {
	/* 1 if the dictionaries learn. */
	unsigned long gaku;
	/* AUTOAPPEND_* for each APPENDWORD_*. */
	unsigned long kugiri;
	unsigned long fukugo;
	unsigned long mitoroku;
	unsigned long atoEiji;
	unsigned long atoKata;
	unsigned long atoHira;
	unsigned long fukugoEi;
	unsigned long aiGaku; /* AIGAKU_* */
	/* 0 if a word with letters is registered with the other case of its reading too. */
	unsigned long appendCaps;
	unsigned short title[DICSET_TITLE_SIZE];
};

struct tagDICSHARE;

class CDicProperty {
public:
	CDicProperty();
	~CDicProperty();
	int Init(const unsigned short *user, const unsigned short *host);
	int GetDicName(tagDICFILESET *set);
	int SetDicName(const tagDICFILESET *set);
	unsigned short *GetDicSetTitle(unsigned long no)
	{
		if (no >= DICSET_KOSU)
			return 0;
		return modes[no].title;
	}
	void SetDicSetTitle(unsigned long no, const unsigned short *title);
	int SetDefaultDic(unsigned long no, unsigned long *old);
	int SetActiveDic(unsigned long no, unsigned long *old);
	int GetShareDic() { return shareDic; }
	int SetShareDic(int on, int *old);
	unsigned long GetGakuMode(unsigned long no)
	{
		if (no >= DICSET_KOSU)
			return 0;
		return modes[no].gaku;
	}
	void SetGakuMode(unsigned long no, unsigned long mode, unsigned long *old);
	unsigned long GetAutoAppendMode(unsigned long no, unsigned long kind);
	void SetAutoAppendMode(unsigned long no, unsigned long kind, unsigned long mode, unsigned long *old);
	unsigned long GetAiGakuMode(unsigned long no)
	{
		if (no >= DICSET_KOSU)
			return 0;
		return modes[no].aiGaku;
	}
	void SetAiGakuMode(unsigned long no, unsigned long mode, unsigned long *old);
	unsigned long GetOkuriMode() { return hyokiMode.okuri; }
	void SetOkuriMode(unsigned long mode) { hyokiMode.okuri = mode; }
	unsigned long GetHnZnHyokiMode() { return hyokiMode.hnZn; }
	void SetHnZnHyokiMode(unsigned long mode) { hyokiMode.hnZn = mode; }
	unsigned long GetHnZnHyokiKind() { return hyokiMode.hnZnKind; }
	void SetHnZnHyokiKind(unsigned long kind) { hyokiMode.hnZnKind = kind; }
	unsigned long GetHnZnHyokiTangoKind() { return hyokiMode.hnZnTangoKind; }
	void SetHnZnHyokiTangoKind(unsigned long kind) { hyokiMode.hnZnTangoKind = kind; }
	unsigned char *GetHanHyokiKigo() { return hyokiMode.hanKigo; }
	void SetHanHyokiKigo(const unsigned char *kigo) { dStrCopy(hyokiMode.hanKigo, kigo); }
	unsigned char *GetZenHyokiKigo() { return hyokiMode.zenKigo; }
	void SetZenHyokiKigo(const unsigned char *kigo) { dStrCopy(hyokiMode.zenKigo, kigo); }
	unsigned long GetZenkakuCodeRule() { return hyokiMode.zenCodeRule; }
	void SetZenkakuCodeRule(unsigned long rule) { hyokiMode.zenCodeRule = rule; }
	unsigned long GetAppendCaps(unsigned long no)
	{
		if (no >= DICSET_KOSU)
			return 0;
		return modes[no].appendCaps;
	}
	void SetAppendCaps(unsigned long no, unsigned long caps, unsigned long *old);
	void SetDefaultProperty(unsigned long no);
	void DisableSharedMemory();
	/* 1 if another process changed the files. */
	int CheckSharedDic();
	void LoadDicShareInfo();
	int LoadDicFileShareInfo();
	int IsDicFileChanged();
	int GetUserName(unsigned short *user, unsigned short *host);
	int SetUserName(const unsigned short *user, const unsigned short *host);
	/* base: 0 for the memory of this class. */
	void MakeShareName(unsigned char *name, const unsigned char *base);
	unsigned long GetActiveDic() { return activeDic; }
	unsigned long GetDefaultDic() { return defaultDic; }
	void RestoreDefaultDic() { activeDic = defaultDic; }
	unsigned long GetLastError() { return error; }

	unsigned long activeDic;
	unsigned long defaultDic;
	tagHYOKIMODE hyokiMode;
	tagDICFILESET files[DICSET_KOSU];
	tagDICSETMODE modes[DICSET_KOSU];
	int shareDic;
	void *shareHandle;
	/* 0 if there is no shared memory. */
	tagDICSHARE *share;
	unsigned short *userName;
	unsigned short *hostName;
	unsigned long error;
};

#endif
