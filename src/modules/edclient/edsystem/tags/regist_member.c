/*
 * The answer of RegistMember: the registration of a member.
 */

#include "tag_handlers.h"

static void enter_RegistMember(char *text, XMLContext *ctx)
{
	EDRegistMember *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->regist_status = -1;
	}
}

static void leave_RegistMember(char *text, XMLContext *ctx)
{
	EDRegistMember *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
		END_STRING(answer, auth_id);
		END_STRING(answer, common_inq_id);
	}
}

ENTER_INT(RegistStatus, EDRegistMember, get_answer, regist_status)
ENTER_STRING(AuthID, EDRegistMember, get_answer, auth_id)
LEAVE_STRING(AuthID, EDRegistMember, get_answer, auth_id)
ENTER_STRING(CommonInqID, EDRegistMember, get_answer, common_inq_id)
LEAVE_STRING(CommonInqID, EDRegistMember, get_answer, common_inq_id)

const XMLTag xml_tag_RegistMember[] = {
	{ _res_StrID_RegistMember, 0, enter_RegistMember, leave_RegistMember },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_RegistStatus, 0, enter_RegistStatus, 0 },
	{ _res_StrID_AuthID, 0, enter_AuthID, leave_AuthID },
	{ _res_StrID_CommonInqID, 0, enter_CommonInqID, leave_CommonInqID },
	{ 0, 0, 0, 0 },
};
