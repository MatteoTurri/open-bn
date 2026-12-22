/*
 * The answer of GetServiceSettlement: the charges of a service and how each can be paid.
 */

#include "tag_handlers.h"

typedef struct {
	/* 0x00 */ XMLContext base;
	/* 0x0C */ int index; /* of the current charge */
	/* 0x10 */ int payment_index; /* of its current payment */
} SettlementContext; /* size = 0x14 */

static __inline__ EDSettlement *get_settlement(XMLContext *ctx)
{
	EDGetServiceSettlement *answer = get_answer(ctx);

	return GET_ENTRY(answer, settlements, ctx, SettlementContext, index);
}

static __inline__ EDPayment *get_payment(XMLContext *ctx)
{
	EDSettlement *settlement = get_settlement(ctx);

	return GET_ENTRY(settlement, payments, ctx, SettlementContext, payment_index);
}

static void enter_GetServiceSettlement(char *text, XMLContext *ctx_)
{
	SettlementContext *ctx = (SettlementContext *)ctx_;
	EDGetServiceSettlement *answer = create_answer(ctx_, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->group_auth_status = -1;
		answer->card_regist_status = -1;
		answer->settlement_count = -1;
	}
	ctx->index = 0;
}

static void leave_GetServiceSettlement(char *text, XMLContext *ctx)
{
	EDGetServiceSettlement *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
		END_STRING(answer, card_valid_start_ym);
		END_STRING(answer, card_valid_end_ym);
	}
}

ENTER_INT(GroupAuthStatus, EDGetServiceSettlement, get_answer, group_auth_status)
ENTER_STRING(CardValidStartYM, EDGetServiceSettlement, get_answer, card_valid_start_ym)
LEAVE_STRING(CardValidStartYM, EDGetServiceSettlement, get_answer, card_valid_start_ym)
ENTER_STRING(CardValidEndYM, EDGetServiceSettlement, get_answer, card_valid_end_ym)
LEAVE_STRING(CardValidEndYM, EDGetServiceSettlement, get_answer, card_valid_end_ym)
ENTER_INT(CardRegistStatus, EDGetServiceSettlement, get_answer, card_regist_status)

static void enter_ServiceSettlementNumber(char *text, XMLContext *ctx)
{
	EDGetServiceSettlement *answer = get_answer(ctx);

	answer->settlement_count = atoi(text);
	ctx->next = (char *)&answer->settlements[answer->settlement_count];
}

static void enter_ServiceSettlement(char *text, XMLContext *ctx_)
{
	SettlementContext *ctx = (SettlementContext *)ctx_;
	EDGetServiceSettlement *answer = get_answer(ctx_);
	EDSettlement *settlement = create_entry(ctx_, answer->settlements, ctx->index, sizeof(*settlement));

	if (settlement != 0) {
		settlement->settlement_kind = -1;
		settlement->end_term_setup = -1;
		settlement->initial_free_term = -1;
		settlement->term_validity = -1;
		settlement->purchase_unit = -1;
		settlement->price = -1;
		settlement->tax_amount = -1;
		settlement->tax_price = -1;
		settlement->payment_count = -1;
	}
	ctx->payment_index = 0;
}

static void leave_ServiceSettlement(char *text, XMLContext *ctx)
{
	EDSettlement *settlement = get_settlement(ctx);

	if (settlement != 0) {
		END_STRING(settlement, service_settlement_id);
		END_STRING(settlement, explanation);
		END_STRING(settlement, end_term_start_ym);
		END_STRING(settlement, end_term_end_ym);
	}
	((SettlementContext *)ctx)->index++;
}

ENTER_STRING(ServiceSettlementID, EDSettlement, get_settlement, service_settlement_id)
LEAVE_STRING(ServiceSettlementID, EDSettlement, get_settlement, service_settlement_id)
ENTER_STRING(Explanation, EDSettlement, get_settlement, explanation)
LEAVE_STRING(Explanation, EDSettlement, get_settlement, explanation)
ENTER_INT(SettlementKind, EDSettlement, get_settlement, settlement_kind)
ENTER_INT(EndTermSetup, EDSettlement, get_settlement, end_term_setup)
ENTER_STRING(EndTermStartYM, EDSettlement, get_settlement, end_term_start_ym)
LEAVE_STRING(EndTermStartYM, EDSettlement, get_settlement, end_term_start_ym)
ENTER_STRING(EndTermEndYM, EDSettlement, get_settlement, end_term_end_ym)
LEAVE_STRING(EndTermEndYM, EDSettlement, get_settlement, end_term_end_ym)
ENTER_INT(InitialFreeTerm, EDSettlement, get_settlement, initial_free_term)
ENTER_INT(TermValidity, EDSettlement, get_settlement, term_validity)
ENTER_INT(PurchaseUnit, EDSettlement, get_settlement, purchase_unit)
ENTER_INT(Price, EDSettlement, get_settlement, price)
ENTER_INT(TaxAmount, EDSettlement, get_settlement, tax_amount)
ENTER_INT(TaxPrice, EDSettlement, get_settlement, tax_price)

static void enter_PaymentNumber(char *text, XMLContext *ctx)
{
	EDSettlement *settlement = get_settlement(ctx);

	settlement->payment_count = atoi(text);
	ctx->next = (char *)&settlement->payments[settlement->payment_count];
}

static void enter_Payment(char *text, XMLContext *ctx_)
{
	SettlementContext *ctx = (SettlementContext *)ctx_;
	EDSettlement *settlement = get_settlement(ctx_);
	EDPayment *payment = create_entry(ctx_, settlement->payments, ctx->payment_index, sizeof(*payment));

	if (payment != 0) {
		payment->payment_id = -1;
	}
}

ENTER_INT(PaymentID, EDPayment, get_payment, payment_id)
ENTER_STRING(Name, EDPayment, get_payment, name)
LEAVE_STRING(Name, EDPayment, get_payment, name)

static void leave_Payment(char *text, XMLContext *ctx)
{
	EDPayment *payment = get_payment(ctx);

	if (payment != 0) {
		END_STRING(payment, name);
	}
	((SettlementContext *)ctx)->payment_index++;
}

const XMLTag xml_tag_GetServiceSettlement[] = {
	{ _res_StrID_GetServiceSettlement, 0, enter_GetServiceSettlement, leave_GetServiceSettlement },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_GroupAuthStatus, 0, enter_GroupAuthStatus, 0 },
	{ _res_StrID_CardValidStartYM, 0, enter_CardValidStartYM, leave_CardValidStartYM },
	{ _res_StrID_CardValidEndYM, 0, enter_CardValidEndYM, leave_CardValidEndYM },
	{ _res_StrID_CardRegistStatus, 0, enter_CardRegistStatus, 0 },
	{ _res_StrID_ServiceSettlementNumber, 0, enter_ServiceSettlementNumber, 0 },
	{ _res_StrID_ServiceSettlement, 0, enter_ServiceSettlement, leave_ServiceSettlement },
	{ _res_StrID_ServiceSettlementID, 0, enter_ServiceSettlementID, leave_ServiceSettlementID },
	{ _res_StrID_Explanation, 0, enter_Explanation, leave_Explanation },
	{ _res_StrID_SettlementKind, 0, enter_SettlementKind, 0 },
	{ _res_StrID_EndTermSetup, 0, enter_EndTermSetup, 0 },
	{ _res_StrID_EndTermStartYM, 0, enter_EndTermStartYM, leave_EndTermStartYM },
	{ _res_StrID_EndTermEndYM, 0, enter_EndTermEndYM, leave_EndTermEndYM },
	{ _res_StrID_InitialFreeTerm, 0, enter_InitialFreeTerm, 0 },
	{ _res_StrID_TermValidity, 0, enter_TermValidity, 0 },
	{ _res_StrID_PurchaseUnit, 0, enter_PurchaseUnit, 0 },
	{ _res_StrID_Price, 0, enter_Price, 0 },
	{ _res_StrID_TaxAmount, 0, enter_TaxAmount, 0 },
	{ _res_StrID_TaxPrice, 0, enter_TaxPrice, 0 },
	{ _res_StrID_PaymentNumber, 0, enter_PaymentNumber, 0 },
	{ _res_StrID_Payment, 0, enter_Payment, leave_Payment },
	{ _res_StrID_PaymentID, 0, enter_PaymentID, 0 },
	{ _res_StrID_Name, 0, enter_Name, leave_Name },
	{ 0, 0, 0, 0 },
};
