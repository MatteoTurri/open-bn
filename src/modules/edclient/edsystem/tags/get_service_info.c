/*
 * The answer of GetServiceInfo: the information of a service.
 */

#include "tag_handlers.h"

static void enter_GetServiceInfo(char *text, XMLContext *ctx)
{
	EDGetServiceInfo *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->group_auth_status = -1;
		answer->service_status = -1;
	}
}

static void leave_GetServiceInfo(char *text, XMLContext *ctx)
{
	EDGetServiceInfo *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
		END_STRING(answer, message);
		END_STRING(answer, agreement);
	}
}

ENTER_INT(GroupAuthStatus, EDGetServiceInfo, get_answer, group_auth_status)
ENTER_INT(ServiceStatus, EDGetServiceInfo, get_answer, service_status)
ENTER_STRING(Message, EDGetServiceInfo, get_answer, message)
LEAVE_STRING(Message, EDGetServiceInfo, get_answer, message)
ENTER_STRING(Agreement, EDGetServiceInfo, get_answer, agreement)
LEAVE_STRING(Agreement, EDGetServiceInfo, get_answer, agreement)

const XMLTag xml_tag_GetServiceInfo[] = {
	{ _res_StrID_GetServiceInfo, 0, enter_GetServiceInfo, leave_GetServiceInfo },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_GroupAuthStatus, 0, enter_GroupAuthStatus, 0 },
	{ _res_StrID_ServiceStatus, 0, enter_ServiceStatus, 0 },
	{ _res_StrID_Message, 0, enter_Message, leave_Message },
	{ _res_StrID_Agreement, 0, enter_Agreement, leave_Agreement },
	{ 0, 0, 0, 0 },
};
