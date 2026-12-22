/*
 * The answer of QuitService: the end of a service.
 */

#include "tag_handlers.h"

static void enter_QuitService(char *text, XMLContext *ctx)
{
	EDQuitService *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->quit_status = -1;
	}
}

static void leave_QuitService(char *text, XMLContext *ctx)
{
	EDQuitService *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
	}
}

ENTER_INT(QuitStatus, EDQuitService, get_answer, quit_status)

const XMLTag xml_tag_QuitService[] = {
	{ _res_StrID_QuitService, 0, enter_QuitService, leave_QuitService },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_QuitStatus, 0, enter_QuitStatus, 0 },
	{ 0, 0, 0, 0 },
};
