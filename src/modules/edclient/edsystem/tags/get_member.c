/*
 * The answer of GetMember: the data of a member.
 */

#include "tag_handlers.h"

static void enter_GetMember(char *text, XMLContext *ctx)
{
	EDGetMember *answer = create_answer(ctx, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->get_status = -1;
		answer->mail_request_flag = -1;
		answer->sex = -1;
	}
}

static void leave_GetMember(char *text, XMLContext *ctx)
{
	EDGetMember *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
		END_STRING(answer, mail_address);
		END_STRING(answer, family_name_kana);
		END_STRING(answer, given_name_kana);
		END_STRING(answer, zip_code);
		END_STRING(answer, birth_ymd);
		END_STRING(answer, card_no);
		END_STRING(answer, common_inq_id);
	}
}

ENTER_INT(GetStatus, EDGetMember, get_answer, get_status)
ENTER_STRING(MailAddress, EDGetMember, get_answer, mail_address)
LEAVE_STRING(MailAddress, EDGetMember, get_answer, mail_address)
ENTER_INT(MailRequestFlag, EDGetMember, get_answer, mail_request_flag)
ENTER_STRING(FamilyNameKana, EDGetMember, get_answer, family_name_kana)
LEAVE_STRING(FamilyNameKana, EDGetMember, get_answer, family_name_kana)
ENTER_STRING(GivenNameKana, EDGetMember, get_answer, given_name_kana)
LEAVE_STRING(GivenNameKana, EDGetMember, get_answer, given_name_kana)
ENTER_STRING(ZipCode, EDGetMember, get_answer, zip_code)
LEAVE_STRING(ZipCode, EDGetMember, get_answer, zip_code)
ENTER_STRING(BirthYMD, EDGetMember, get_answer, birth_ymd)
LEAVE_STRING(BirthYMD, EDGetMember, get_answer, birth_ymd)
ENTER_INT(Sex, EDGetMember, get_answer, sex)
ENTER_STRING(CardNo, EDGetMember, get_answer, card_no)
LEAVE_STRING(CardNo, EDGetMember, get_answer, card_no)
ENTER_STRING(CommonInqID, EDGetMember, get_answer, common_inq_id)
LEAVE_STRING(CommonInqID, EDGetMember, get_answer, common_inq_id)

const XMLTag xml_tag_GetMember[] = {
	{ _res_StrID_GetMember, 0, enter_GetMember, leave_GetMember },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_GetStatus, 0, enter_GetStatus, 0 },
	{ _res_StrID_MailAddress, 0, enter_MailAddress, leave_MailAddress },
	{ _res_StrID_MailRequestFlag, 0, enter_MailRequestFlag, 0 },
	{ _res_StrID_FamilyNameKana, 0, enter_FamilyNameKana, leave_FamilyNameKana },
	{ _res_StrID_GivenNameKana, 0, enter_GivenNameKana, leave_GivenNameKana },
	{ _res_StrID_ZipCode, 0, enter_ZipCode, leave_ZipCode },
	{ _res_StrID_BirthYMD, 0, enter_BirthYMD, leave_BirthYMD },
	{ _res_StrID_Sex, 0, enter_Sex, 0 },
	{ _res_StrID_CardNo, 0, enter_CardNo, leave_CardNo },
	{ _res_StrID_CommonInqID, 0, enter_CommonInqID, leave_CommonInqID },
	{ 0, 0, 0, 0 },
};
