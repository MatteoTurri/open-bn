/*
 * The answer of GetGroupChargeInfo: whether the services of a group are paid.
 */

#include "tag_handlers.h"

static void enter_GetGroupChargeInfo(char *text, XMLContext *ctx)
{
	EDGetGroupChargeInfo *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->group_auth_status = -1;
		answer->service_status = -1;
		answer->charge_status = -1;
	}
}

static void leave_GetGroupChargeInfo(char *text, XMLContext *ctx)
{
	EDGetGroupChargeInfo *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
		END_STRING(answer, msg_code);
		END_STRING(answer, message);
	}
}

ENTER_INT(GroupAuthStatus, EDGetGroupChargeInfo, get_answer, group_auth_status)
ENTER_INT(ServiceStatus, EDGetGroupChargeInfo, get_answer, service_status)
ENTER_STRING(MsgCode, EDGetGroupChargeInfo, get_answer, msg_code)
LEAVE_STRING(MsgCode, EDGetGroupChargeInfo, get_answer, msg_code)
ENTER_STRING(Message, EDGetGroupChargeInfo, get_answer, message)
LEAVE_STRING(Message, EDGetGroupChargeInfo, get_answer, message)
ENTER_INT(ChargeStatus, EDGetGroupChargeInfo, get_answer, charge_status)

const XMLTag xml_tag_GetGroupChargeInfo[] = {
	{ _res_StrID_GetGroupChargeInfo, 0, enter_GetGroupChargeInfo, leave_GetGroupChargeInfo },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_GroupAuthStatus, 0, enter_GroupAuthStatus, 0 },
	{ _res_StrID_ServiceStatus, 0, enter_ServiceStatus, 0 },
	{ _res_StrID_MsgCode, 0, enter_MsgCode, leave_MsgCode },
	{ _res_StrID_Message, 0, enter_Message, leave_Message },
	{ _res_StrID_ChargeStatus, 0, enter_ChargeStatus, 0 },
	{ 0, 0, 0, 0 },
};
