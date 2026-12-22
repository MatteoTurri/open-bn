/*
 * The answer of PurchaseService: the payment of an order.
 */

#include "tag_handlers.h"

static void enter_PurchaseService(char *text, XMLContext *ctx)
{
	EDPurchaseService *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->auth_status = -1;
		answer->purchase_status = -1;
	}
}

static void leave_PurchaseService(char *text, XMLContext *ctx)
{
	EDPurchaseService *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
		END_STRING(answer, common_inq_id);
		END_STRING(answer, ticket);
	}
}

ENTER_INT(AuthStatus, EDPurchaseService, get_answer, auth_status)
ENTER_INT(PurchaseStatus, EDPurchaseService, get_answer, purchase_status)
ENTER_STRING(CommonInqID, EDPurchaseService, get_answer, common_inq_id)
LEAVE_STRING(CommonInqID, EDPurchaseService, get_answer, common_inq_id)
ENTER_STRING(Ticket, EDPurchaseService, get_answer, ticket)
LEAVE_STRING(Ticket, EDPurchaseService, get_answer, ticket)

const XMLTag xml_tag_PurchaseService[] = {
	{ _res_StrID_PurchaseService, 0, enter_PurchaseService, leave_PurchaseService },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_AuthStatus, 0, enter_AuthStatus, 0 },
	{ _res_StrID_PurchaseStatus, 0, enter_PurchaseStatus, 0 },
	{ _res_StrID_CommonInqID, 0, enter_CommonInqID, leave_CommonInqID },
	{ _res_StrID_Ticket, 0, enter_Ticket, leave_Ticket },
	{ 0, 0, 0, 0 },
};
