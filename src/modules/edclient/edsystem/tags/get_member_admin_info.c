/*
 * The answer of GetMemberAdminInfo: the information of the pages of the membership.
 */

#include "tag_handlers.h"

static void enter_GetMemberAdminInfo(char *text, XMLContext *ctx)
{
	EDGetMemberAdminInfo *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->service_status = -1;
	}
}

static void leave_GetMemberAdminInfo(char *text, XMLContext *ctx)
{
	EDGetMemberAdminInfo *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
		END_STRING(answer, message);
	}
}

ENTER_INT(ServiceStatus, EDGetMemberAdminInfo, get_answer, service_status)
ENTER_STRING(Message, EDGetMemberAdminInfo, get_answer, message)
LEAVE_STRING(Message, EDGetMemberAdminInfo, get_answer, message)

const XMLTag xml_tag_GetMemberAdminInfo[] = {
	{ _res_StrID_GetMemberAdminInfo, 0, enter_GetMemberAdminInfo, leave_GetMemberAdminInfo },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_ServiceStatus, 0, enter_ServiceStatus, 0 },
	{ _res_StrID_Message, 0, enter_Message, leave_Message },
	{ 0, 0, 0, 0 },
};
