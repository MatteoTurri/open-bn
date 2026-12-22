/*
 * The EDSystem library: the parameters and the requests to the server.
 */

#include <stdio.h>
#include <string.h>

#include "http/scehttp.h"
#include "http/sceurl.h"

#include "edres.h"
#include "tag_tables.h"
#include "edxml.h"
#include "sceedsystem.h"

#define FIRST_SENT_PARAM SCE_ED_PARAM_GROUP_ID
#define NUM_SENT_PARAMS (SCE_ED_PARAM_MAX - FIRST_SENT_PARAM)

#define MAX_ANSWER_SIZE 0x7FFF

#define HTTP_OK 200

#define ALIGN4(n) (((n) + 3) & ~3)

/* sceEDSystem.state: the step of the request in progress, 0 when there is none, and two flags. */
#define STATE_IDLE 0
#define STATE_OPEN 1
#define STATE_REQUEST 2
#define STATE_RESPONSE 3
#define STATE_CLOSE 4
#define STATE_MASK 0x3FFFFFFF
#define STATE_ABORTED 0x40000000 /* set by sceEDSystemAbort, never tested */
#define STATE_FAILED 0x80000000 /* the request or its response failed: STATE_CLOSE may start another attempt */

#define GET_STATE(ed) ((ed)->state & STATE_MASK)
#define SET_STATE(ed, value) ((ed)->state = ((ed)->state & ~STATE_MASK) | (value))

typedef struct {
	/* 0x00 */ char *value; /* in the strings of the work area; 0: not set */
	/* 0x04 */ int len;
} EDParam; /* size = 0x08 */

struct sceEDSystem {
	/* 0x000 */ int request;
	/* 0x004 */ unsigned int state;
	/* 0x008 */ int retries_left;
	/* 0x00C */ void **answer; /* where the caller wants the address of the answer */
	/* 0x010 */ int port;
	/* 0x014 */ char *host;
	/* 0x018 */ int timeout; /* ms */
	/* 0x01C */ int retry;
	/* 0x020 */ int error; /* 0, an error of sceHTTP or SCE_ED_ERR_* */
	/* 0x024 */ const int *timeouts; /* sceEDSystemSetTimeout */
	/* 0x028 */ struct sceHTTPClient *client;
	/* 0x02C */ char *work;
	/* 0x030 */ int work_size;
	/* 0x034 */ char *free; /* the end of the strings: the request, then the answer go from here */
	/* 0x038 */ char *pos; /* where the next part of the request or of the answer goes */
	/* 0x03C */ int received; /* bytes of the answer */
	/* 0x040 */ EDParam params[SCE_ED_PARAM_MAX];
	/* 0x170 */ int unused[2]; /* unused, but part of the layout */
}; /* size = 0x178 */

#define PARAM_BIT(param) (1ULL << (param))

/* The parameters that are numbers, set by sceEDSystemSetParamInt; sceEDSystemSetParam sets the others. */
#define INT_PARAMS \
	(PARAM_BIT(SCE_ED_PARAM_MAIL_REQUEST_FLAG) | PARAM_BIT(SCE_ED_PARAM_SEX) | \
	 PARAM_BIT(SCE_ED_PARAM_DOMAIN_CHECK_FLAG) | PARAM_BIT(SCE_ED_PARAM_NEW_MAIL_REQUEST_FLAG) | \
	 PARAM_BIT(SCE_ED_PARAM_MEMBER_STATUS))
#define STRING_PARAMS ((PARAM_BIT(SCE_ED_PARAM_MAX) - 1) & ~INT_PARAMS)

static const unsigned long long string_params = STRING_PARAMS;
static const unsigned long long int_params = INT_PARAMS;

/* The parameters sent by each request. */
#define SENT(param) PARAM_BIT(SCE_ED_PARAM_##param - FIRST_SENT_PARAM)

static const unsigned long long request_params[SCE_ED_REQUEST_MAX] = {
	/* GetGroupInfo */
	SENT(GROUP_ID) | SENT(GROUP_PASSWD),
	/* GetGroup */
	SENT(GROUP_ID),
	/* AuthGroup */
	SENT(GROUP_ID) | SENT(GROUP_PASSWD) | SENT(AUTH_SYSTEM_ID) | SENT(AUTH_ID) | SENT(AUTH_PASSWD),
	/* AuthService */
	SENT(SERVICE_ID) | SENT(AUTH_SYSTEM_ID) | SENT(AUTH_ID) | SENT(AUTH_PASSWD),
	/* GetServiceInfo */
	SENT(GROUP_ID) | SENT(GROUP_PASSWD) | SENT(SERVICE_ID),
	/* GetServiceSettlement */
	SENT(GROUP_ID) | SENT(GROUP_PASSWD) | SENT(SERVICE_ID) | SENT(AUTH_SYSTEM_ID) | SENT(AUTH_ID),
	/* OrderService */
	SENT(GROUP_ID) | SENT(GROUP_PASSWD) | SENT(AUTH_SYSTEM_ID) | SENT(AUTH_ID) | SENT(AUTH_PASSWD)
	    | SENT(SERVICE_SETTLEMENT_ID) | SENT(SETTLEMENT_END_TERM) | SENT(STORE_ID) | SENT(PAYMENT_ID)
	    | SENT(CARD_NO) | SENT(CARD_VALID_YM) | SENT(ACCOUNT_ID) | SENT(ACCOUNT_PASSWD),
	/* CheckCard */
	SENT(CARD_NO) | SENT(CARD_VALID_YM) | SENT(ORDER_NO),
	/* PurchaseService */
	SENT(AUTH_SYSTEM_ID) | SENT(AUTH_ID) | SENT(AUTH_PASSWD) | SENT(ORDER_NO) | SENT(SECURITY_CODE)
	    | SENT(BIRTH_MD),
	/* RegistCardInfo */
	SENT(AUTH_SYSTEM_ID) | SENT(AUTH_ID) | SENT(AUTH_PASSWD) | SENT(ORDER_NO),
	/* GetQuitInfo */
	0,
	/* GetQuitService */
	SENT(GROUP_ID) | SENT(AUTH_SYSTEM_ID) | SENT(AUTH_ID) | SENT(AUTH_PASSWD),
	/* QuitService */
	SENT(SERVICE_ID) | SENT(AUTH_SYSTEM_ID) | SENT(AUTH_ID) | SENT(AUTH_PASSWD),
	/* GetHistoryInfo */
	0,
	/* GetHistory */
	SENT(GROUP_ID) | SENT(AUTH_SYSTEM_ID) | SENT(AUTH_ID) | SENT(AUTH_PASSWD),
	/* GetMemberAdminInfo */
	SENT(MEMBER_STATUS),
	/* GetMember */
	SENT(AUTH_SYSTEM_ID) | SENT(AUTH_ID) | SENT(AUTH_PASSWD),
	/* RegistMember */
	SENT(AUTH_SYSTEM_ID) | SENT(AUTH_PASSWD) | SENT(CARD_NO) | SENT(CARD_VALID_YM) | SENT(SECURITY_CODE)
	    | SENT(ZIP_CODE) | SENT(MAIL_ADDRESS) | SENT(MAIL_REQUEST_FLAG) | SENT(FAMILY_NAME_KANA)
	    | SENT(GIVEN_NAME_KANA) | SENT(BIRTH_YMD) | SENT(SEX) | SENT(DOMAIN_CHECK_FLAG),
	/* ChangeMember */
	SENT(AUTH_SYSTEM_ID) | SENT(AUTH_ID) | SENT(AUTH_PASSWD) | SENT(SECURITY_CODE) | SENT(DOMAIN_CHECK_FLAG)
	    | SENT(NEW_AUTH_PASSWD) | SENT(NEW_ZIP_CODE) | SENT(NEW_MAIL_ADDRESS) | SENT(NEW_MAIL_REQUEST_FLAG)
	    | SENT(NEW_CARD_NO) | SENT(NEW_CARD_VALID_YM),
	/* QuitMember */
	SENT(AUTH_SYSTEM_ID) | SENT(AUTH_ID) | SENT(AUTH_PASSWD),
	/* GetMemberAgreement */
	0,
	/* GetECMember */
	SENT(EC_AUTH_ID) | SENT(EC_AUTH_PASSWD),
	/* WMPurchaseService */
	SENT(AUTH_SYSTEM_ID) | SENT(AUTH_ID) | SENT(AUTH_PASSWD) | SENT(ORDER_NO) | SENT(SCRATCH_NO)
	    | SENT(WM_SESSION_ID),
	/* StopWebMoney */
	SENT(ORDER_NO) | SENT(WM_SESSION_ID),
	/* GetGroupChargeInfo */
	SENT(GROUP_ID) | SENT(GROUP_PASSWD),
};

/* The write function of the client: collects the answer. The file descriptor of the client is the handle. */
static int receive(sceEDSystem *ed, const void *buf, int len)
{
	ed->received += len;
	if (ed->received > MAX_ANSWER_SIZE) {
		return -1;
	}
	memcpy(ed->pos, buf, len);
	ed->pos += len;
	return len;
}

/* Returns the handle, or SCE_ED_ERR_NOT_INITIALIZED. */
int sceEDSystemInit(sceEDSystemConf *conf)
{
	sceEDSystem *ed;
	int seconds;

	sceDecryptResources();
	ed = conf->work;
	memset(ed, 0, sizeof(*ed));
	ed->port = conf->port;
	ed->work = conf->work;
	ed->work_size = conf->work_size;
	ed->free = ed->work + sizeof(*ed);
	if (conf->timeout >= 1000 && conf->timeout <= 60000) {
		ed->timeout = conf->timeout;
	} else {
		ed->timeout = 6000;
	}
	if (conf->retry <= 10) {
		ed->retry = conf->retry;
	} else {
		ed->retry = 1;
	}
	ed->host = ed->free;
	ed->free += ALIGN4(strlen(conf->host) + 1);
	strcpy(ed->host, conf->host);
	ed->client = sceHTTPCreate();
	if (ed->client == 0) {
		return SCE_ED_ERR_NOT_INITIALIZED;
	}
	seconds = ed->timeout / 1000;
	sceHTTPSetOption(ed->client, SCE_HTTP_OPT_METHOD, SCE_HTTP_METHOD_POST);
	sceHTTPSetOption(ed->client, SCE_HTTP_OPT_OUT_FD, ed);
	sceHTTPSetOption(ed->client, SCE_HTTP_OPT_WRITE_FN, receive);
	sceHTTPSetOption(ed->client, SCE_HTTP_OPT_UNUSED_TIMEOUT, seconds);
	return (int)ed;
}

int sceEDSystemShutdown(sceEDSystem *ed)
{
	int ret = 0;

	if (ed == 0) {
		return SCE_ED_ERR_NOT_INITIALIZED;
	}
	if (GET_STATE(ed) != STATE_IDLE) {
		ret = sceEDSystemAbort(ed);
	}
	sceHTTPDestroy(ed->client);
	memset(ed->work, 0, ed->work_size);
	return ret;
}

/* Copies the value of a parameter into buf, without a terminator if it has size characters or more. */
int sceEDSystemGetParam(sceEDSystem *ed, int param, char *buf, int size)
{
	EDParam *entry;

	if (ed == 0) {
		return SCE_ED_ERR_NOT_INITIALIZED;
	}
	if (GET_STATE(ed) != STATE_IDLE) {
		return SCE_ED_ERR_BUSY;
	}
	entry = &ed->params[param]; /* NOTE: bug: param is not checked */
	if (entry->value != 0) {
		strncpy(buf, entry->value, size);
		return 0;
	}
	return SCE_ED_ERR_INVALID_PARAM;
}

/* Replaces the value of a parameter: the strings after the old one move down over it. value 0: no value. */
static int set_param(sceEDSystem *ed, int param, const char *value)
{
	EDParam *entry;
	int i;

	if (ed == 0) {
		return SCE_ED_ERR_NOT_INITIALIZED;
	}
	if (GET_STATE(ed) != STATE_IDLE) {
		return SCE_ED_ERR_BUSY;
	}
	entry = &ed->params[param];
	if (entry->value != 0) {
		entry->len++;
		for (i = 0; i < SCE_ED_PARAM_MAX; i++) {
			if (ed->params[i].value > entry->value) {
				ed->params[i].value -= entry->len;
			}
		}
		memset(entry->value, 0, entry->len);
		memmove(entry->value, entry->value + entry->len, ed->free - (entry->value + entry->len));
		ed->free -= entry->len;
		memset(ed->free, 0, entry->len);
		entry->value = 0;
		entry->len = 0;
	}
	if (value != 0) {
		char *copy = ed->free;

		entry->value = copy;
		entry->len = strlen(value);
		memcpy(copy, value, entry->len + 1);
		ed->free += entry->len + 1;
	}
	return 0;
}

int sceEDSystemSetParam(sceEDSystem *ed, int param, const char *value)
{
	unsigned long long bit = PARAM_BIT(param);

	if ((bit & string_params) != 0) {
		return set_param(ed, param, value);
	}
	return SCE_ED_ERR_INVALID_PARAM;
}

int sceEDSystemSetParamInt(sceEDSystem *ed, int param, int value)
{
	char buf[16];
	unsigned long long bit;

	sprintf(buf, _res_StrID_ItoA, value);
	bit = PARAM_BIT(param);
	if ((bit & int_params) == 0) {
		return SCE_ED_ERR_INVALID_PARAM;
	}
	return set_param(ed, param, buf);
}

/* timeouts: seconds, one for each request; without them the requests take default_timeouts. */
int sceEDSystemSetTimeout(sceEDSystem *ed, const int *timeouts)
{
	if (ed == 0) {
		return SCE_ED_ERR_NOT_INITIALIZED;
	}
	if (GET_STATE(ed) != STATE_IDLE) {
		return SCE_ED_ERR_BUSY;
	}
	ed->timeouts = timeouts;
	return 0;
}

/* Writes a value escaped for the request; len is not used. Returns its end, or 0 on an error. */
static char *put_escaped(char *out, const char *value, int len)
{
	char *escaped = sceURLEscape(value);

	if (escaped == 0) {
		return 0;
	}
	strcpy(out, escaped);
	out += strlen(escaped);
	sceHTTPFreeMemory(escaped);
	return out;
}

static char *param_names[NUM_SENT_PARAMS] = {
	_res_StrID_GroupID,
	_res_StrID_GroupPasswd,
	_res_StrID_ServiceID,
	_res_StrID_AuthSystemID,
	_res_StrID_AuthID,
	_res_StrID_AuthPasswd,
	_res_StrID_ServiceSettlementID,
	_res_StrID_SettlementEndTerm,
	_res_StrID_StoreID,
	_res_StrID_PaymentID,
	_res_StrID_CardNo,
	_res_StrID_CardValidYM,
	_res_StrID_AccountID,
	_res_StrID_AccountPasswd,
	_res_StrID_OrderNo,
	_res_StrID_SecurityCode,
	_res_StrID_BirthMD,
	_res_StrID_ZipCode,
	_res_StrID_MailAddress,
	_res_StrID_MailRequestFlag,
	_res_StrID_FamilyNameKana,
	_res_StrID_GivenNameKana,
	_res_StrID_BirthYMD,
	_res_StrID_Sex,
	_res_StrID_DomainCheckFlag,
	_res_StrID_NewAuthPasswd,
	_res_StrID_NewZipCode,
	_res_StrID_NewMailAddress,
	_res_StrID_NewMailRequestFlag,
	_res_StrID_NewCardNo,
	_res_StrID_NewCardValidYM,
	_res_StrID_ECAuthID,
	_res_StrID_ECAuthPasswd,
	_res_StrID_ScratchNo,
	_res_StrID_WMSessionID,
	_res_StrID_MemberStatus,
};

/* Writes the parameters of a request, "name=value&...". Returns the length, or < 0 on an error. */
static int put_params(char *out, int request, EDParam *params)
{
	char *start = out;
	int first = 1;
	unsigned long long mask = request_params[request];
	int i;

	for (i = 0; i < NUM_SENT_PARAMS; i++) {
		if (mask & 1) {
			if (params[i + FIRST_SENT_PARAM].value == 0) {
				return -1;
			}
			if (first) {
				first = 0;
			} else {
				*out++ = '&';
			}
			strcpy(out, param_names[i]);
			out += strlen(param_names[i]);
			*out++ = '=';
			out = put_escaped(out, params[i + FIRST_SENT_PARAM].value, params[i + FIRST_SENT_PARAM].len);
			if (out == 0) {
				return -2;
			}
		}
		mask >>= 1;
	}
	return out - start;
}

/* The error of the last attempt, for the caller. */
static int get_error(sceEDSystem *ed)
{
	switch (ed->error) {
	case SCE_HTTP_ERR_IO:
	case SCE_HTTP_ERR_SOCKET:
	case SCE_HTTP_ERR_CONNECT:
		return -sceHTTPGetSocketError(ed->client);
	case SCE_HTTP_ERR_SSL:
		return sceHTTPGetSSLError(ed->client);
	case SCE_HTTP_ERR_WRITE: /* receive() refused the data */
		return SCE_ED_ERR_TOO_LONG;
	default:
		return ed->error;
	}
}

/*
 * The timeout of each request in seconds, without sceEDSystemSetTimeout: a payment, and the
 * registration or the change of a member, take longer.
 */
static const int default_timeouts[SCE_ED_REQUEST_MAX] = {
	6, /* GetGroupInfo */
	6, /* GetGroup */
	6, /* AuthGroup */
	6, /* AuthService */
	6, /* GetServiceInfo */
	6, /* GetServiceSettlement */
	6, /* OrderService */
	6, /* CheckCard */
	120, /* PurchaseService */
	6, /* RegistCardInfo */
	6, /* GetQuitInfo */
	6, /* GetQuitService */
	6, /* QuitService */
	6, /* GetHistoryInfo */
	6, /* GetHistory */
	6, /* GetMemberAdminInfo */
	6, /* GetMember */
	120, /* RegistMember */
	120, /* ChangeMember */
	6, /* QuitMember */
	6, /* GetMemberAgreement */
	6, /* GetECMember */
	120, /* WMPurchaseService */
	6, /* StopWebMoney */
	6, /* GetGroupChargeInfo */
};

static char *request_names[SCE_ED_REQUEST_MAX] = {
	_res_StrID_GetGroupInfo,
	_res_StrID_GetGroup,
	_res_StrID_AuthGroup,
	_res_StrID_AuthService,
	_res_StrID_GetServiceInfo,
	_res_StrID_GetServiceSettlement,
	_res_StrID_OrderService,
	_res_StrID_CheckCard,
	_res_StrID_PurchaseService,
	_res_StrID_RegistCardInfo,
	_res_StrID_GetQuitInfo,
	_res_StrID_GetQuitService,
	_res_StrID_QuitService,
	_res_StrID_GetHistoryInfo,
	_res_StrID_GetHistory,
	_res_StrID_GetMemberAdminInfo,
	_res_StrID_GetMember,
	_res_StrID_RegistMember,
	_res_StrID_ChangeMember,
	_res_StrID_QuitMember,
	_res_StrID_GetMemberAgreement,
	_res_StrID_GetECMember,
	_res_StrID_WMPurchaseService,
	_res_StrID_StopWebMoney,
	_res_StrID_GetGroupChargeInfo,
};

static const XMLTag *request_tags[SCE_ED_REQUEST_MAX] = {
	xml_tag_GetGroupInfo,
	xml_tag_GetGroup,
	xml_tag_AuthGroup,
	xml_tag_AuthService,
	xml_tag_GetServiceInfo,
	xml_tag_GetServiceSettlement,
	xml_tag_OrderService,
	xml_tag_CheckCard,
	xml_tag_PurchaseService,
	xml_tag_RegistCardInfo,
	xml_tag_GetQuitInfo,
	xml_tag_GetQuitService,
	xml_tag_QuitService,
	xml_tag_GetHistoryInfo,
	xml_tag_GetHistory,
	xml_tag_GetMemberAdminInfo,
	xml_tag_GetMember,
	xml_tag_RegistMember,
	xml_tag_ChangeMember,
	xml_tag_QuitMember,
	xml_tag_GetMemberAgreement,
	xml_tag_GetECMember,
	xml_tag_WMPurchaseService,
	xml_tag_StopWebMoney,
	xml_tag_GetGroupChargeInfo,
};

/* STATE_OPEN: prepares the request and connects. */
static int state_open(sceEDSystem *ed)
{
	struct sceHTTPParsedURI uri;
	struct sceHTTPHeaderList *headers;
	int len;

	ed->error = 0;
	ed->pos = ed->free;
	sceHTTPSetOption(ed->client, SCE_HTTP_OPT_SSL_FLAGS, SCE_HTTP_SSL_VERIFY_PEER | SCE_HTTP_SSL_CHECK_HOST);
	sceHTTPSetOption(ed->client, SCE_HTTP_OPT_STD_HEADERS, SCE_HTTP_HEADER_USER_AGENT);
	if (ed->timeouts != 0) {
		sceHTTPSetOption(ed->client, SCE_HTTP_OPT_TIMEOUT, ed->timeouts[ed->request]);
		sceHTTPSetOption(ed->client, SCE_HTTP_OPT_TRANSFER_TIMEOUT, ed->timeouts[ed->request]);
	} else {
		sceHTTPSetOption(ed->client, SCE_HTTP_OPT_TIMEOUT, default_timeouts[ed->request]);
		sceHTTPSetOption(ed->client, SCE_HTTP_OPT_TRANSFER_TIMEOUT, default_timeouts[ed->request]);
	}
	sprintf(ed->pos, _res_StrID_HttpUserAgent, ed->params[SCE_ED_PARAM_GROUP_ID].value,
	    ed->params[SCE_ED_PARAM_CLIENT_VERSION].value);
	sceHTTPSetOption(ed->client, SCE_HTTP_OPT_USER_AGENT, ed->pos);
	ed->pos += strlen(ed->pos) + 1;
	sprintf(ed->pos, _res_StrID_HttpFile, request_names[ed->request]);
	memset(&uri, 0, sizeof(uri));
	uri.scheme = _res_StrID_HttpScheme;
	uri.host = ed->host;
	uri.port = ed->port;
	uri.path = ed->pos;
	if (sceHTTPSetOption(ed->client, SCE_HTTP_OPT_URI, &uri) < 0
	    || (len = put_params(ed->pos, ed->request, ed->params)) < 0
	    || sceHTTPSetOption(ed->client, SCE_HTTP_OPT_POST_DATA, ed->pos, len, SCE_HTTP_POST_NO_COPY) < 0) {
		SET_STATE(ed, STATE_IDLE);
		return SCE_ED_ERR_INVALID_PARAM;
	}
	headers = sceHTTPAddHeaderList(0, _res_StrID_HttpContentType, _res_StrID_ContentType);
	if (headers == 0) {
		return SCE_ED_ERR_INVALID_PARAM; /* NOTE: bug: the state is still STATE_OPEN: it starts again */
	}
	if (sceHTTPSetOption(ed->client, SCE_HTTP_OPT_HEADERS, headers, SCE_HTTP_HEADERS_REPLACE_ALL) < 0) {
		sceHTTPFreeHeaderList(headers);
		return SCE_ED_ERR_INVALID_PARAM;
	}
	sceHTTPFreeHeaderList(headers);
	memset(ed->pos + len, 0, ed->work + ed->work_size - (ed->pos + len));
	if (sceHTTPOpen(ed->client) < 0) {
		SET_STATE(ed, STATE_CLOSE);
		ed->error = sceHTTPGetClientError(ed->client);
		return 0;
	}
	SET_STATE(ed, STATE_REQUEST);
	return 0;
}

/*
 * STATE_CLOSE: ends the attempt. If the request or its response failed (STATE_FAILED), and not by an abort, starts
 * another while there are any left; a failed connection, or an answer that is not the XML expected, is not tried
 * again.
 */
static int state_close(sceEDSystem *ed)
{
	int ret = get_error(ed);

	sceHTTPClose(ed->client);
	if (ed->state & STATE_FAILED) {
		ed->state &= ~STATE_FAILED;
		if (ret != SCE_HTTP_ERR_ABORTED && --ed->retries_left != -1) {
			SET_STATE(ed, STATE_OPEN);
			return 0;
		}
	}
	SET_STATE(ed, STATE_IDLE);
	return ret;
}

/* STATE_REQUEST: sends the request and receives the answer. */
static int state_request(sceEDSystem *ed)
{
	ed->received = 0;
	ed->pos = ed->free;
	if (sceHTTPRequest(ed->client) < 0) {
		SET_STATE(ed, STATE_FAILED | STATE_CLOSE);
		ed->error = sceHTTPGetClientError(ed->client);
		return 0;
	}
	SET_STATE(ed, STATE_RESPONSE);
	return 0;
}

/* STATE_RESPONSE: checks the answer and parses it into the memory after its text. */
static int state_response(sceEDSystem *ed)
{
	struct sceHTTPResponse *response;
	void *answer;
	char *work = (char *)ALIGN4((int)ed->free + ed->received + 1);

	response = sceHTTPGetResponse(ed->client);
	if (response == 0) {
		SET_STATE(ed, STATE_FAILED | STATE_CLOSE);
		ed->error = sceHTTPGetClientError(ed->client);
		return 0;
	}
	if (response->status_code != HTTP_OK) {
		ed->error = SCE_ED_ERR_BAD_ANSWER;
		SET_STATE(ed, STATE_FAILED | STATE_CLOSE);
		return 0;
	}
	sceHTTPCleanUpResponse(ed->client);
	ed->free[ed->received] = '\0';
	answer = ParseXMLContents(ed->free, work, request_tags[ed->request]);
	*ed->answer = answer;
	if (answer == 0) {
		ed->error = SCE_ED_ERR_BAD_ANSWER;
	}
	SET_STATE(ed, STATE_CLOSE);
	return 0;
}

/* The function of each state. */
static int (*state_functions[])(sceEDSystem *ed) = {
	0,
	state_open,
	state_request,
	state_response,
	state_close,
};

/* Sends a request and waits for its answer, stored in *answer. */
int sceEDSystemRequest(sceEDSystem *ed, int request, void **answer)
{
	int ret;

	if (ed == 0) {
		return SCE_ED_ERR_NOT_INITIALIZED;
	}
	if (GET_STATE(ed) != STATE_IDLE) {
		return SCE_ED_ERR_BUSY;
	}
	ed->request = request;
	ed->answer = answer;
	ed->state = STATE_OPEN;
	ed->retries_left = ed->retry;
	do {
		ret = state_functions[GET_STATE(ed)](ed);
	} while (GET_STATE(ed) != STATE_IDLE);
	return ret;
}

int sceEDSystemAbort(sceEDSystem *ed)
{
	if (ed == 0) {
		return SCE_ED_ERR_NOT_INITIALIZED;
	}
	if (ed->client != 0) {
		ed->state |= STATE_ABORTED;
		sceHTTPAbort(ed->client);
	}
	return 0;
}
