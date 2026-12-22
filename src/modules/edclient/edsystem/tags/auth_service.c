/*
 * The answer of AuthService: the access of a member to a service. No script sends it.
 */

#include "tag_handlers.h"

static void enter_AuthService(char *text, XMLContext *ctx)
{
	EDAuthService *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->auth_status = -1;
		answer->card_regist_status = -1;
	}
}

static void leave_AuthService(char *text, XMLContext *ctx)
{
	EDAuthService *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
		END_STRING(answer, end_date);
		END_STRING(answer, ticket);
	}
}

ENTER_INT(AuthStatus, EDAuthService, get_answer, auth_status)
ENTER_INT(CardRegistStatus, EDAuthService, get_answer, card_regist_status)
ENTER_STRING(EndDate, EDAuthService, get_answer, end_date)
LEAVE_STRING(EndDate, EDAuthService, get_answer, end_date)
ENTER_STRING(Ticket, EDAuthService, get_answer, ticket)
LEAVE_STRING(Ticket, EDAuthService, get_answer, ticket)

const XMLTag xml_tag_AuthService[] = {
	{ _res_StrID_AuthService, 0, enter_AuthService, leave_AuthService },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_AuthStatus, 0, enter_AuthStatus, 0 },
	{ _res_StrID_CardRegistStatus, 0, enter_CardRegistStatus, 0 },
	{ _res_StrID_EndDate, 0, enter_EndDate, leave_EndDate },
	{ _res_StrID_Ticket, 0, enter_Ticket, leave_Ticket },
	{ 0, 0, 0, 0 },
};
