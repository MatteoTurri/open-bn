/*
 * The answer of GetGroupInfo: the information of a group.
 */

#include "tag_handlers.h"

static void enter_GetGroupInfo(char *text, XMLContext *ctx)
{
	EDGetGroupInfo *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->group_auth_status = -1;
		answer->service_status = -1;
	}
}

static void leave_GetGroupInfo(char *text, XMLContext *ctx)
{
	EDGetGroupInfo *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
		END_STRING(answer, message);
		END_STRING(answer, sg_message);
	}
}

ENTER_INT(GroupAuthStatus, EDGetGroupInfo, get_answer, group_auth_status)
ENTER_INT(ServiceStatus, EDGetGroupInfo, get_answer, service_status)
ENTER_STRING(Message, EDGetGroupInfo, get_answer, message)
LEAVE_STRING(Message, EDGetGroupInfo, get_answer, message)
ENTER_STRING(SGMessage, EDGetGroupInfo, get_answer, sg_message)
LEAVE_STRING(SGMessage, EDGetGroupInfo, get_answer, sg_message)

const XMLTag xml_tag_GetGroupInfo[] = {
	{ _res_StrID_GetGroupInfo, 0, enter_GetGroupInfo, leave_GetGroupInfo },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_GroupAuthStatus, 0, enter_GroupAuthStatus, 0 },
	{ _res_StrID_ServiceStatus, 0, enter_ServiceStatus, 0 },
	{ _res_StrID_Message, 0, enter_Message, leave_Message },
	{ _res_StrID_SGMessage, 0, enter_SGMessage, leave_SGMessage },
	{ 0, 0, 0, 0 },
};
