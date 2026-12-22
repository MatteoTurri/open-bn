/*
 * The answer of CheckCard: the check of a credit card.
 */

#include "tag_handlers.h"

static void enter_CheckCard(char *text, XMLContext *ctx)
{
	EDCheckCard *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->check_status = -1;
		answer->card_security_flag = -1;
		answer->birth_md_flag = -1;
	}
}

static void leave_CheckCard(char *text, XMLContext *ctx)
{
	EDCheckCard *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
	}
}

ENTER_INT(CheckStatus, EDCheckCard, get_answer, check_status)
ENTER_INT(CardSecurityFlag, EDCheckCard, get_answer, card_security_flag)
ENTER_INT(BirthMDFlag, EDCheckCard, get_answer, birth_md_flag)

const XMLTag xml_tag_CheckCard[] = {
	{ _res_StrID_CheckCard, 0, enter_CheckCard, leave_CheckCard },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_CheckStatus, 0, enter_CheckStatus, 0 },
	{ _res_StrID_CardSecurityFlag, 0, enter_CardSecurityFlag, 0 },
	{ _res_StrID_BirthMDFlag, 0, enter_BirthMDFlag, 0 },
	{ 0, 0, 0, 0 },
};
