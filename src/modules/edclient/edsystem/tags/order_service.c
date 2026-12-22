/*
 * The answer of OrderService: the order of a service.
 */

#include "tag_handlers.h"

static void enter_OrderService(char *text, XMLContext *ctx)
{
	EDOrderService *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->group_auth_status = -1;
		answer->order_status = -1;
		answer->card_security_flag = -1;
		answer->birth_md_flag = -1;
	}
}

static void leave_OrderService(char *text, XMLContext *ctx)
{
	EDOrderService *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
		END_STRING(answer, end_date);
		END_STRING(answer, order_no);
	}
}

ENTER_INT(GroupAuthStatus, EDOrderService, get_answer, group_auth_status)
ENTER_INT(OrderStatus, EDOrderService, get_answer, order_status)
ENTER_STRING(EndDate, EDOrderService, get_answer, end_date)
LEAVE_STRING(EndDate, EDOrderService, get_answer, end_date)
ENTER_STRING(OrderNo, EDOrderService, get_answer, order_no)
LEAVE_STRING(OrderNo, EDOrderService, get_answer, order_no)
ENTER_INT(CardSecurityFlag, EDOrderService, get_answer, card_security_flag)
ENTER_INT(BirthMDFlag, EDOrderService, get_answer, birth_md_flag)

const XMLTag xml_tag_OrderService[] = {
	{ _res_StrID_OrderService, 0, enter_OrderService, leave_OrderService },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_GroupAuthStatus, 0, enter_GroupAuthStatus, 0 },
	{ _res_StrID_OrderStatus, 0, enter_OrderStatus, 0 },
	{ _res_StrID_EndDate, 0, enter_EndDate, leave_EndDate },
	{ _res_StrID_OrderNo, 0, enter_OrderNo, leave_OrderNo },
	{ _res_StrID_CardSecurityFlag, 0, enter_CardSecurityFlag, 0 },
	{ _res_StrID_BirthMDFlag, 0, enter_BirthMDFlag, 0 },
	{ 0, 0, 0, 0 },
};
