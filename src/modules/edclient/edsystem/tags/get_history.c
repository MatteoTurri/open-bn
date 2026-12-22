/*
 * The answer of GetHistory: the purchases of a member.
 */

#include "tag_handlers.h"

static __inline__ EDSale *get_sale(XMLContext *ctx)
{
	EDGetHistory *answer = get_answer(ctx);

	return GET_ENTRY(answer, sales, ctx, ListContext, index);
}

static void enter_GetHistory(char *text, XMLContext *ctx_)
{
	ListContext *ctx = (ListContext *)ctx_;
	EDGetHistory *answer = create_answer(ctx_, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->auth_status = -1;
		answer->real_sales_number = -1;
		answer->sales_count = -1;
	}
	ctx->index = 0;
}

static void leave_GetHistory(char *text, XMLContext *ctx)
{
	EDGetHistory *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
	}
}

ENTER_INT(AuthStatus, EDGetHistory, get_answer, auth_status)
ENTER_INT(RealSalesNumber, EDGetHistory, get_answer, real_sales_number)

static void enter_SalesNumber(char *text, XMLContext *ctx)
{
	EDGetHistory *answer = get_answer(ctx);

	answer->sales_count = atoi(text);
	ctx->next = (char *)&answer->sales[answer->sales_count];
}

static void enter_Sales(char *text, XMLContext *ctx_)
{
	ListContext *ctx = (ListContext *)ctx_;
	EDGetHistory *answer = get_answer(ctx_);
	EDSale *sale = create_entry(ctx_, answer->sales, ctx->index, sizeof(*sale));

	if (sale != 0) {
		sale->price = -1;
		sale->tax_amount = -1;
		sale->tax_price = -1;
	}
}

static void leave_Sales(char *text, XMLContext *ctx)
{
	EDSale *sale = get_sale(ctx);

	if (sale != 0) {
		END_STRING(sale, order_no);
		END_STRING(sale, group_id);
		END_STRING(sale, service_id);
		END_STRING(sale, name);
		END_STRING(sale, sales_date);
		END_STRING(sale, payment_name);
	}
	((ListContext *)ctx)->index++;
}

ENTER_STRING(OrderNo, EDSale, get_sale, order_no)
LEAVE_STRING(OrderNo, EDSale, get_sale, order_no)
ENTER_STRING(GroupID, EDSale, get_sale, group_id)
LEAVE_STRING(GroupID, EDSale, get_sale, group_id)
ENTER_STRING(ServiceID, EDSale, get_sale, service_id)
LEAVE_STRING(ServiceID, EDSale, get_sale, service_id)
ENTER_STRING(Name, EDSale, get_sale, name)
LEAVE_STRING(Name, EDSale, get_sale, name)
ENTER_STRING(SalesDate, EDSale, get_sale, sales_date)
LEAVE_STRING(SalesDate, EDSale, get_sale, sales_date)
ENTER_STRING(PaymentName, EDSale, get_sale, payment_name)
LEAVE_STRING(PaymentName, EDSale, get_sale, payment_name)
ENTER_INT(Price, EDSale, get_sale, price)
ENTER_INT(TaxAmount, EDSale, get_sale, tax_amount)
ENTER_INT(TaxPrice, EDSale, get_sale, tax_price)

const XMLTag xml_tag_GetHistory[] = {
	{ _res_StrID_GetHistory, 0, enter_GetHistory, leave_GetHistory },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_AuthStatus, 0, enter_AuthStatus, 0 },
	{ _res_StrID_RealSalesNumber, 0, enter_RealSalesNumber, 0 },
	{ _res_StrID_SalesNumber, 0, enter_SalesNumber, 0 },
	{ _res_StrID_Sales, 0, enter_Sales, leave_Sales },
	{ _res_StrID_OrderNo, 0, enter_OrderNo, leave_OrderNo },
	{ _res_StrID_GroupID, 0, enter_GroupID, leave_GroupID },
	{ _res_StrID_ServiceID, 0, enter_ServiceID, leave_ServiceID },
	{ _res_StrID_Name, 0, enter_Name, leave_Name },
	{ _res_StrID_SalesDate, 0, enter_SalesDate, leave_SalesDate },
	{ _res_StrID_PaymentName, 0, enter_PaymentName, leave_PaymentName },
	{ _res_StrID_Price, 0, enter_Price, 0 },
	{ _res_StrID_TaxAmount, 0, enter_TaxAmount, 0 },
	{ _res_StrID_TaxPrice, 0, enter_TaxPrice, 0 },
	{ 0, 0, 0, 0 },
};
