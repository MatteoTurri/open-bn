/*
 * CAtokDic: the interface of the dictionaries, for the analysis and for the dictionary utilities. A call has a number
 * and a packet with its parameters and its results.
 */

#ifndef ATOK12ENGINE_ATOKDIC_H
#define ATOK12ENGINE_ATOKDIC_H

#include "autoappend.h"

/* The numbers of CallDicCmn. */
enum {
	DICCMN_INIT = 1,
	DICCMN_GET_DIC_NAME,
	DICCMN_SET_DIC_NAME,
	DICCMN_GET_DIC_TITLES,
	DICCMN_GET_DIC_TITLE,
	DICCMN_GET_DIC_SET_TITLE,
	DICCMN_SET_DIC_SET_TITLE,
	DICCMN_GET_SHARE_DIC,
	DICCMN_SET_SHARE_DIC,
	DICCMN_DISABLE_SHARED_MEMORY,
	DICCMN_GET_GAKU_MODE,
	DICCMN_SET_GAKU_MODE,
	DICCMN_GET_AUTO_APPEND_MODE,
	DICCMN_SET_AUTO_APPEND_MODE,
	DICCMN_GET_AI_GAKU_MODE,
	DICCMN_SET_AI_GAKU_MODE,
	DICCMN_GET_HYOKI_MODE,
	DICCMN_SET_HYOKI_MODE,
	DICCMN_GET_APPEND_CAPS,
	DICCMN_SET_APPEND_CAPS,
	DICCMN_GET_REGISTER_WORD_STYLE,
	DICCMN_CHECK_ATOK_DIC,
	DICCMN_MAKE_DIC_FILE,
	DICCMN_OPEN,
	DICCMN_CLOSE,
	DICCMN_CLOSE_LITE,
	DICCMN_GET_ACTIVE_DIC,
	DICCMN_SET_ACTIVE_DIC,
	DICCMN_GET_DEFAULT_DIC,
	DICCMN_SET_DEFAULT_DIC,
	DICCMN_RESTORE_DEFAULT_DIC,
	DICCMN_APPEND_WORD,
	DICCMN_DELETE_WORD,
	DICCMN_GET_LAST_ERROR,
	DICCMN_GET_OKURI_MODE,
	DICCMN_SET_OKURI_MODE,
	DICCMN_GET_ZENKAKU_CODE_RULE,
	DICCMN_SET_ZENKAKU_CODE_RULE,
	DICCMN_GET_HNZN_HYOKI_MODE,
	DICCMN_SET_HNZN_HYOKI_MODE,
	DICCMN_GET_HNZN_HYOKI_KIND1,
	DICCMN_SET_HNZN_HYOKI_KIND1,
	DICCMN_GET_HNZN_HYOKI_KIND2,
	DICCMN_SET_HNZN_HYOKI_KIND2,
	DICCMN_GET_HNZN_HYOKI_KIND3,
	DICCMN_SET_HNZN_HYOKI_KIND3,
	DICCMN_GET_HAN_HYOKI_KIGO,
	DICCMN_SET_HAN_HYOKI_KIGO,
	DICCMN_GET_ZEN_HYOKI_KIGO,
	DICCMN_SET_ZEN_HYOKI_KIGO,
	DICCMN_GET_HNZN_HYOKI_TANGO_KIND,
	DICCMN_SET_HNZN_HYOKI_TANGO_KIND,
	DICCMN_CHECK_SHARED_DIC,
	DICCMN_END,
	DICCMN_IS_DIC_SET_AVAILABLE,
	DICCMN_IS_ANY_DIC_CHANGED,
	DICCMN_GET_USER_NAME,
	DICCMN_SET_USER_NAME,
	DICCMN_IS_DIC_CHANGED
};

/* The numbers of CallDicAnl. */
enum {
	DICANL_GET_HINSI = 0x101,
	DICANL_GET_FIRST,
	DICANL_GET_NEXT,
	DICANL_GET_CAT_FIRST,
	DICANL_GET_CAT_NEXT,
	DICANL_GET_CAT_HYOKI_NO,
	DICANL_GET_CAT_PRONOUN,
	DICANL_GET_CAT_CANCEL,
	DICANL_GET_REC_CANCEL,
	DICANL_REVIVE_REC_CANCEL,
	DICANL_SET_REC_CANCEL,
	DICANL_INIT_EXC,
	DICANL_SEARCH_EXC,
	DICANL_GET_EXC,
	DICANL_GET_EXC_CANCEL,
	DICANL_SET_EXC_CANCEL,
	DICANL_GET_KAKARI,
	DICANL_GET_AUTO_HINSI,
	DICANL_GET_AUTO_FIRST,
	DICANL_GET_AUTO_NEXT,
	DICANL_GET_AUTO_CAT_FIRST,
	DICANL_GET_AUTO_CAT_NEXT,
	DICANL_CHECK_DIC,
	DICANL_GET_CMNT_DATA_FIRST,
	DICANL_GET_CMNT_DATA_NEXT,
	DICANL_LRN_START,
	DICANL_LRN_END,
	DICANL_LRN_TANGO,
	DICANL_LRN_TANGOKAN,
	DICANL_APPEND_WORD,
	DICANL_REVIVE_CAT_CANCEL,
	DICANL_SET_CAT_CANCEL,
	DICANL_SET_CAT_CANCEL_ALL,
	DICANL_LRN_CAT,
	DICANL_LRN_KAKARI,
	DICANL_LRN_AUTO_TANGO_REAL,
	DICANL_GET_BY_HYOKI_NO
};

/* The numbers of CallDicUtl. */
enum {
	DICUTL_CHECK_ATOK_DIC = 0x201,
	DICUTL_OPEN,
	DICUTL_CLOSE,
	DICUTL_SEARCH,
	DICUTL_APPEND_WORD,
	DICUTL_DELETE_WORD,
	DICUTL_SEARCH_WORD,
	DICUTL_CHANGE_WORD,
	DICUTL_GAB_COLLECT,
	DICUTL_NOP,
	DICUTL_EXTEND_BLOCK,
	DICUTL_MAKE_DIC_FILE,
	DICUTL_APPEND_CMNT,
	DICUTL_DELETE_CMNT,
	DICUTL_GET_CMNT,
	DICUTL_MERGE_CMNT,
	DICUTL_SEARCH_USER_KYOKI,
	DICUTL_APPEND_USER_KYOKI,
	DICUTL_DELETE_USER_KYOKI,
	DICUTL_MERGE_USER_KYOKI
};

class CDicManager;
struct tagCATGET;
struct tagDICFILESET;
struct tagDICGET;
struct tagIMIGET;
struct tagTANGO;

/*
 * The packets of CallDicCmn, CallDicAnl and CallDicUtl. No code uses the members unk_*, that are only part of the
 * layout; which of the others count, and for what, depends on the call.
 */
struct tagCMNPAC {
	unsigned long error;
	const unsigned char *name;
	tagDICFILESET *set;
	int flag;
	int oldFlag;
	unsigned char unk_14[12];
	unsigned long value;
	unsigned long oldValue;
	unsigned long kind;
	unsigned char unk_2C[28];
	void *data;
	void *data2;
	unsigned char unk_50[32];
};

struct tagANLPAC {
	unsigned long error;
	tagDICGET *get;
	tagIMIGET *imi;
	tagCATGET *cat;
	int flag;
	unsigned char unk_14[16];
	unsigned long value;
	unsigned char unk_28[36];
	void *data;
	void *data2;
	unsigned char unk_54[32];
};

/* A dictionary of the utilities: the set `no` or, if that is -1, the file name or the files of a set. */
struct tagDICSET {
	unsigned long handle;
	unsigned long no;
	const unsigned char *name;
	tagDICFILESET *files;
};

struct tagUTPAC {
	int found;
	unsigned long error;
	tagDICSET *set;
	tagTANGO *tango;
	tagTANGO *tango2;
	int flag;
	int flag2;
	unsigned char unk_1C[12];
	unsigned long value;
	unsigned long value2;
	unsigned long result;
	unsigned long result2;
	unsigned char unk_38[24];
	void *data;
	void *data2;
	void *data3;
	unsigned char unk_5C[36];
};

class CAtokDic {
public:
	CAtokDic();
	~CAtokDic();
	int CallDicCmn(unsigned long no, tagCMNPAC *pac);
	int CallDicAnl(unsigned long no, tagANLPAC *pac);
	int CallDicUtl(unsigned long no, tagUTPAC *pac);

private:
	CDicManager *manager;

public:
	/* The owner of the files that are made. */
	unsigned long uid;
	unsigned long gid;
};

#endif
