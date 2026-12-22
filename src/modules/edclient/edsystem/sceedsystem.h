/*
 * The EDSystem library ("PSaccountLib" 1.1.2 in its User-Agent): the requests to the account and billing
 * server. A request is an https POST of the parameters; the XML answer becomes one of the structures of
 * edanswer.h, and _tag_cmd describes them field by field.
 */

#ifndef SCEEDSYSTEM_H
#define SCEEDSYSTEM_H

#ifdef __cplusplus
extern "C" {
#endif

/* The requests, named after the commands of the server. */
enum {
	SCE_ED_REQUEST_GET_GROUP_INFO,
	SCE_ED_REQUEST_GET_GROUP,
	SCE_ED_REQUEST_AUTH_GROUP,
	SCE_ED_REQUEST_AUTH_SERVICE,
	SCE_ED_REQUEST_GET_SERVICE_INFO,
	SCE_ED_REQUEST_GET_SERVICE_SETTLEMENT,
	SCE_ED_REQUEST_ORDER_SERVICE,
	SCE_ED_REQUEST_CHECK_CARD,
	SCE_ED_REQUEST_PURCHASE_SERVICE,
	SCE_ED_REQUEST_REGIST_CARD_INFO,
	SCE_ED_REQUEST_GET_QUIT_INFO,
	SCE_ED_REQUEST_GET_QUIT_SERVICE,
	SCE_ED_REQUEST_QUIT_SERVICE,
	SCE_ED_REQUEST_GET_HISTORY_INFO,
	SCE_ED_REQUEST_GET_HISTORY,
	SCE_ED_REQUEST_GET_MEMBER_ADMIN_INFO,
	SCE_ED_REQUEST_GET_MEMBER,
	SCE_ED_REQUEST_REGIST_MEMBER,
	SCE_ED_REQUEST_CHANGE_MEMBER,
	SCE_ED_REQUEST_QUIT_MEMBER,
	SCE_ED_REQUEST_GET_MEMBER_AGREEMENT,
	SCE_ED_REQUEST_GET_EC_MEMBER,
	SCE_ED_REQUEST_WM_PURCHASE_SERVICE,
	SCE_ED_REQUEST_STOP_WEB_MONEY,
	SCE_ED_REQUEST_GET_GROUP_CHARGE_INFO,
	SCE_ED_REQUEST_MAX
};

/*
 * The parameters (sceEDSystemSetParam), named after the fields of the requests. The first two are not among them: the
 * version goes in the User-Agent, the name is not used.
 */
enum {
	SCE_ED_PARAM_CLIENT_NAME,
	SCE_ED_PARAM_CLIENT_VERSION,
	SCE_ED_PARAM_GROUP_ID,
	SCE_ED_PARAM_GROUP_PASSWD,
	SCE_ED_PARAM_SERVICE_ID,
	SCE_ED_PARAM_AUTH_SYSTEM_ID,
	SCE_ED_PARAM_AUTH_ID,
	SCE_ED_PARAM_AUTH_PASSWD,
	SCE_ED_PARAM_SERVICE_SETTLEMENT_ID,
	SCE_ED_PARAM_SETTLEMENT_END_TERM,
	SCE_ED_PARAM_STORE_ID,
	SCE_ED_PARAM_PAYMENT_ID,
	SCE_ED_PARAM_CARD_NO,
	SCE_ED_PARAM_CARD_VALID_YM,
	SCE_ED_PARAM_ACCOUNT_ID,
	SCE_ED_PARAM_ACCOUNT_PASSWD,
	SCE_ED_PARAM_ORDER_NO,
	SCE_ED_PARAM_SECURITY_CODE,
	SCE_ED_PARAM_BIRTH_MD,
	SCE_ED_PARAM_ZIP_CODE,
	SCE_ED_PARAM_MAIL_ADDRESS,
	SCE_ED_PARAM_MAIL_REQUEST_FLAG,
	SCE_ED_PARAM_FAMILY_NAME_KANA,
	SCE_ED_PARAM_GIVEN_NAME_KANA,
	SCE_ED_PARAM_BIRTH_YMD,
	SCE_ED_PARAM_SEX,
	SCE_ED_PARAM_DOMAIN_CHECK_FLAG,
	SCE_ED_PARAM_NEW_AUTH_PASSWD,
	SCE_ED_PARAM_NEW_ZIP_CODE,
	SCE_ED_PARAM_NEW_MAIL_ADDRESS,
	SCE_ED_PARAM_NEW_MAIL_REQUEST_FLAG,
	SCE_ED_PARAM_NEW_CARD_NO,
	SCE_ED_PARAM_NEW_CARD_VALID_YM,
	SCE_ED_PARAM_EC_AUTH_ID,
	SCE_ED_PARAM_EC_AUTH_PASSWD,
	SCE_ED_PARAM_SCRATCH_NO,
	SCE_ED_PARAM_WM_SESSION_ID,
	SCE_ED_PARAM_MEMBER_STATUS,
	SCE_ED_PARAM_MAX
};

/* The errors of the library; those of sceHTTP and SSL are returned as they are, one of the socket as -errno. */
#define SCE_ED_ERR_NOT_INITIALIZED (-3000)
#define SCE_ED_ERR_INVALID_PARAM (-3001)
#define SCE_ED_ERR_BUSY (-3002)
#define SCE_ED_ERR_TOO_LONG (-3003) /* the answer is longer than 32767 bytes */
#define SCE_ED_ERR_BAD_ANSWER (-3004) /* an HTTP status other than 200, or not the XML expected */

/* The arguments of sceEDSystemInit. */
typedef struct {
	/* 0x00 */ void *work; /* the memory of the library: its state, the strings and the answer */
	/* 0x04 */ int work_size;
	/* 0x08 */ const char *host;
	/* 0x0C */ int port;
	/* 0x10 */ unsigned int timeout; /* ms, 1000 to 60000, otherwise 6000; sceHTTP does not use it */
	/* 0x14 */ unsigned int retry; /* 0 to 10; otherwise 1 */
} sceEDSystemConf; /* size = 0x18 */

typedef struct sceEDSystem sceEDSystem;

/* The types of the fields of an answer. */
#define SCE_ED_FIELD_INT 0
#define SCE_ED_FIELD_STRING 1
#define SCE_ED_FIELD_LIST 2

typedef struct {
	/* 0x00 */ int type; /* SCE_ED_FIELD_* */
	/* 0x04 */ int offset; /* in the answer or in the list entry */
} sceEDField; /* size = 0x08 */

/* An answer, or an entry of one of its lists. */
typedef struct sceEDRecord {
	/* 0x00 */ int num_fields; /* without the list */
	/* 0x04 */ sceEDField *fields; /* the list, if any, follows the num_fields fields */
	/* 0x08 */ int list_count; /* the index of the field with the number of entries */
	/* 0x0C */ struct sceEDRecord *entry; /* the entries of the list; 0: no list */
} sceEDRecord; /* size = 0x10 */

/* The answers of the requests (edfields.c). */
extern sceEDRecord _tag_cmd[SCE_ED_REQUEST_MAX];

int sceEDSystemInit(sceEDSystemConf *conf);
int sceEDSystemShutdown(sceEDSystem *ed);
int sceEDSystemGetParam(sceEDSystem *ed, int param, char *buf, int size);
int sceEDSystemSetParam(sceEDSystem *ed, int param, const char *value);
int sceEDSystemSetParamInt(sceEDSystem *ed, int param, int value);
int sceEDSystemSetTimeout(sceEDSystem *ed, const int *timeouts);
int sceEDSystemRequest(sceEDSystem *ed, int request, void **answer);
int sceEDSystemAbort(sceEDSystem *ed);

#ifdef __cplusplus
}
#endif

#endif
