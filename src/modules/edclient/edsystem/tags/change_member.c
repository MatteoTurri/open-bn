/*
 * The answer of ChangeMember: the change of the data of a member.
 */

#include "tag_handlers.h"

static void enter_ChangeMember(char *text, XMLContext *ctx)
{
	EDChangeMember *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->change_status = -1;
	}
}

static void leave_ChangeMember(char *text, XMLContext *ctx)
{
	EDChangeMember *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
	}
}

ENTER_INT(ChangeStatus, EDChangeMember, get_answer, change_status)

const XMLTag xml_tag_ChangeMember[] = {
	{ _res_StrID_ChangeMember, 0, enter_ChangeMember, leave_ChangeMember },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_ChangeStatus, 0, enter_ChangeStatus, 0 },
	{ 0, 0, 0, 0 },
};
