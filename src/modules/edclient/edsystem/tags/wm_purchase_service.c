/*
 * The answer of WMPurchaseService: the payment of an order with WebMoney.
 */

#include "tag_handlers.h"

static void enter_WMPurchaseService(char *text, XMLContext *ctx)
{
	EDWMPurchaseService *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->auth_status = -1;
		answer->purchase_status = -1;
	}
}

static void leave_WMPurchaseService(char *text, XMLContext *ctx)
{
	EDWMPurchaseService *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
		END_STRING(answer, wm_session_id);
		END_STRING(answer, wm_error_code);
		END_STRING(answer, wm_message);
		END_STRING(answer, common_inq_id);
		END_STRING(answer, ticket);
	}
}

ENTER_INT(AuthStatus, EDWMPurchaseService, get_answer, auth_status)
ENTER_INT(PurchaseStatus, EDWMPurchaseService, get_answer, purchase_status)
ENTER_STRING(WMSessionID, EDWMPurchaseService, get_answer, wm_session_id)
LEAVE_STRING(WMSessionID, EDWMPurchaseService, get_answer, wm_session_id)
ENTER_STRING(WMErrorCode, EDWMPurchaseService, get_answer, wm_error_code)
LEAVE_STRING(WMErrorCode, EDWMPurchaseService, get_answer, wm_error_code)
ENTER_STRING(WMMessage, EDWMPurchaseService, get_answer, wm_message)
LEAVE_STRING(WMMessage, EDWMPurchaseService, get_answer, wm_message)
ENTER_STRING(CommonInqID, EDWMPurchaseService, get_answer, common_inq_id)
LEAVE_STRING(CommonInqID, EDWMPurchaseService, get_answer, common_inq_id)
ENTER_STRING(Ticket, EDWMPurchaseService, get_answer, ticket)
LEAVE_STRING(Ticket, EDWMPurchaseService, get_answer, ticket)

const XMLTag xml_tag_WMPurchaseService[] = {
	{ _res_StrID_WMPurchaseService, 0, enter_WMPurchaseService, leave_WMPurchaseService },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_AuthStatus, 0, enter_AuthStatus, 0 },
	{ _res_StrID_PurchaseStatus, 0, enter_PurchaseStatus, 0 },
	{ _res_StrID_WMSessionID, 0, enter_WMSessionID, leave_WMSessionID },
	{ _res_StrID_WMErrorCode, 0, enter_WMErrorCode, leave_WMErrorCode },
	{ _res_StrID_WMMessage, 0, enter_WMMessage, leave_WMMessage },
	{ _res_StrID_CommonInqID, 0, enter_CommonInqID, leave_CommonInqID },
	{ _res_StrID_Ticket, 0, enter_Ticket, leave_Ticket },
	{ 0, 0, 0, 0 },
};
