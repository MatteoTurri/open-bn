/*
 * The answer of QuitMember: the end of a membership.
 */

#include "tag_handlers.h"

static void enter_QuitMember(char *text, XMLContext *ctx)
{
	EDQuitMember *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->quit_status = -1;
	}
}

static void leave_QuitMember(char *text, XMLContext *ctx)
{
	EDQuitMember *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
	}
}

ENTER_INT(QuitStatus, EDQuitMember, get_answer, quit_status)

const XMLTag xml_tag_QuitMember[] = {
	{ _res_StrID_QuitMember, 0, enter_QuitMember, leave_QuitMember },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_QuitStatus, 0, enter_QuitStatus, 0 },
	{ 0, 0, 0, 0 },
};
