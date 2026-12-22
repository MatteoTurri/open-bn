/*
 * The answer of GetHistoryInfo: the information of the pages of the purchases and of the services in use.
 */

#include "tag_handlers.h"

static void enter_GetHistoryInfo(char *text, XMLContext *ctx)
{
	EDGetHistoryInfo *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->service_status = -1;
	}
}

static void leave_GetHistoryInfo(char *text, XMLContext *ctx)
{
	EDGetHistoryInfo *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
		END_STRING(answer, message);
	}
}

ENTER_INT(ServiceStatus, EDGetHistoryInfo, get_answer, service_status)
ENTER_STRING(Message, EDGetHistoryInfo, get_answer, message)
LEAVE_STRING(Message, EDGetHistoryInfo, get_answer, message)

const XMLTag xml_tag_GetHistoryInfo[] = {
	{ _res_StrID_GetHistoryInfo, 0, enter_GetHistoryInfo, leave_GetHistoryInfo },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_ServiceStatus, 0, enter_ServiceStatus, 0 },
	{ _res_StrID_Message, 0, enter_Message, leave_Message },
	{ 0, 0, 0, 0 },
};
