/*
 * The answer of RegistCardInfo: the registration of the card of an order.
 */

#include "tag_handlers.h"

static void enter_RegistCardInfo(char *text, XMLContext *ctx)
{
	EDRegistCardInfo *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->regist_status = -1;
	}
}

static void leave_RegistCardInfo(char *text, XMLContext *ctx)
{
	EDRegistCardInfo *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
	}
}

ENTER_INT(RegistStatus, EDRegistCardInfo, get_answer, regist_status)

const XMLTag xml_tag_RegistCardInfo[] = {
	{ _res_StrID_RegistCardInfo, 0, enter_RegistCardInfo, leave_RegistCardInfo },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_RegistStatus, 0, enter_RegistStatus, 0 },
	{ 0, 0, 0, 0 },
};
