/*
 * The answer of GetMemberAgreement: the agreement of the membership.
 */

#include "tag_handlers.h"

static void enter_GetMemberAgreement(char *text, XMLContext *ctx)
{
	create_answer(ctx, sizeof(*ctx), sizeof(EDGetMemberAgreement));
}

static void leave_GetMemberAgreement(char *text, XMLContext *ctx)
{
	EDGetMemberAgreement *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
		END_STRING(answer, agreement);
		END_STRING(answer, agreement_u12);
	}
}

ENTER_STRING(Agreement, EDGetMemberAgreement, get_answer, agreement)
LEAVE_STRING(Agreement, EDGetMemberAgreement, get_answer, agreement)
ENTER_STRING(Agreement_U12, EDGetMemberAgreement, get_answer, agreement_u12)
LEAVE_STRING(Agreement_U12, EDGetMemberAgreement, get_answer, agreement_u12)

const XMLTag xml_tag_GetMemberAgreement[] = {
	{ _res_StrID_GetMemberAgreement, 0, enter_GetMemberAgreement, leave_GetMemberAgreement },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_Agreement, 0, enter_Agreement, leave_Agreement },
	{ _res_StrID_Agreement_U12, 0, enter_Agreement_U12, leave_Agreement_U12 },
	{ 0, 0, 0, 0 },
};
