/*
 * The answer of StopWebMoney: the end of a WebMoney session; it has no fields.
 */

#include "tag_handlers.h"

static void enter_StopWebMoney(char *text, XMLContext *ctx)
{
	create_answer(ctx, sizeof(*ctx), sizeof(EDStopWebMoney));
}

static void leave_StopWebMoney(char *text, XMLContext *ctx)
{
	EDStopWebMoney *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
	}
}

const XMLTag xml_tag_StopWebMoney[] = {
	{ _res_StrID_StopWebMoney, 0, enter_StopWebMoney, leave_StopWebMoney },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ 0, 0, 0, 0 },
};
