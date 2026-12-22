/*
 * The answer of GetECMember: the data of the member that ECAuthID and ECAuthPasswd identify. No script sends it.
 */

#include "tag_handlers.h"

static void enter_GetECMember(char *text, XMLContext *ctx)
{
	EDGetECMember *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->get_status = -1;
		answer->sex = -1;
	}
}

static void leave_GetECMember(char *text, XMLContext *ctx)
{
	EDGetECMember *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
		END_STRING(answer, mail_address);
		END_STRING(answer, family_name_kana);
		END_STRING(answer, given_name_kana);
		END_STRING(answer, birth_ymd);
		END_STRING(answer, card_no);
		END_STRING(answer, card_valid_ym);
	}
}

ENTER_INT(GetStatus, EDGetECMember, get_answer, get_status)
ENTER_STRING(MailAddress, EDGetECMember, get_answer, mail_address)
LEAVE_STRING(MailAddress, EDGetECMember, get_answer, mail_address)
ENTER_STRING(FamilyNameKana, EDGetECMember, get_answer, family_name_kana)
LEAVE_STRING(FamilyNameKana, EDGetECMember, get_answer, family_name_kana)
ENTER_STRING(GivenNameKana, EDGetECMember, get_answer, given_name_kana)
LEAVE_STRING(GivenNameKana, EDGetECMember, get_answer, given_name_kana)
ENTER_STRING(BirthYMD, EDGetECMember, get_answer, birth_ymd)
LEAVE_STRING(BirthYMD, EDGetECMember, get_answer, birth_ymd)
ENTER_INT(Sex, EDGetECMember, get_answer, sex)
ENTER_STRING(CardNo, EDGetECMember, get_answer, card_no)
LEAVE_STRING(CardNo, EDGetECMember, get_answer, card_no)
ENTER_STRING(CardValidYM, EDGetECMember, get_answer, card_valid_ym)
LEAVE_STRING(CardValidYM, EDGetECMember, get_answer, card_valid_ym)

const XMLTag xml_tag_GetECMember[] = {
	{ _res_StrID_GetECMember, 0, enter_GetECMember, leave_GetECMember },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_GetStatus, 0, enter_GetStatus, 0 },
	{ _res_StrID_MailAddress, 0, enter_MailAddress, leave_MailAddress },
	{ _res_StrID_FamilyNameKana, 0, enter_FamilyNameKana, leave_FamilyNameKana },
	{ _res_StrID_GivenNameKana, 0, enter_GivenNameKana, leave_GivenNameKana },
	{ _res_StrID_BirthYMD, 0, enter_BirthYMD, leave_BirthYMD },
	{ _res_StrID_Sex, 0, enter_Sex, 0 },
	{ _res_StrID_CardNo, 0, enter_CardNo, leave_CardNo },
	{ _res_StrID_CardValidYM, 0, enter_CardValidYM, leave_CardValidYM },
	{ 0, 0, 0, 0 },
};
