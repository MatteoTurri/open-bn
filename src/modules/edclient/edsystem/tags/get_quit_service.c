/*
 * The answer of GetQuitService: the services of a member, for the page that ends one.
 */

#include "tag_handlers.h"

static __inline__ EDService *get_service(XMLContext *ctx)
{
	EDGetQuitService *answer = get_answer(ctx);

	return GET_ENTRY(answer, services, ctx, ListContext, index);
}

static void enter_GetQuitService(char *text, XMLContext *ctx_)
{
	ListContext *ctx = (ListContext *)ctx_;
	EDGetQuitService *answer = create_answer(ctx_, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->auth_status = -1;
		answer->service_count = -1;
	}
	ctx->index = 0;
}

static void leave_GetQuitService(char *text, XMLContext *ctx)
{
	EDGetQuitService *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
	}
}

ENTER_INT(AuthStatus, EDGetQuitService, get_answer, auth_status)

static void enter_ServiceIDNumber(char *text, XMLContext *ctx)
{
	EDGetQuitService *answer = get_answer(ctx);

	answer->service_count = atoi(text);
	ctx->next = (char *)&answer->services[answer->service_count];
}

static void enter_Service(char *text, XMLContext *ctx_)
{
	ListContext *ctx = (ListContext *)ctx_;
	EDGetQuitService *answer = get_answer(ctx_);

	create_entry(ctx_, answer->services, ctx->index, sizeof(EDService));
}

static void leave_Service(char *text, XMLContext *ctx)
{
	EDService *service = get_service(ctx);

	if (service != 0) {
		END_STRING(service, group_id);
		END_STRING(service, service_id);
		END_STRING(service, name);
		END_STRING(service, parent_service_id);
		END_STRING(service, start_date);
		END_STRING(service, end_date);
	}
	((ListContext *)ctx)->index++;
}

ENTER_STRING(GroupID, EDService, get_service, group_id)
LEAVE_STRING(GroupID, EDService, get_service, group_id)
ENTER_STRING(ServiceID, EDService, get_service, service_id)
LEAVE_STRING(ServiceID, EDService, get_service, service_id)
ENTER_STRING(Name, EDService, get_service, name)
LEAVE_STRING(Name, EDService, get_service, name)
ENTER_STRING(ParentServiceID, EDService, get_service, parent_service_id)
LEAVE_STRING(ParentServiceID, EDService, get_service, parent_service_id)
ENTER_STRING(StartDate, EDService, get_service, start_date)
LEAVE_STRING(StartDate, EDService, get_service, start_date)
ENTER_STRING(EndDate, EDService, get_service, end_date)
LEAVE_STRING(EndDate, EDService, get_service, end_date)

const XMLTag xml_tag_GetQuitService[] = {
	{ _res_StrID_GetQuitService, 0, enter_GetQuitService, leave_GetQuitService },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_AuthStatus, 0, enter_AuthStatus, 0 },
	{ _res_StrID_ServiceIDNumber, 0, enter_ServiceIDNumber, 0 },
	{ _res_StrID_Service, 0, enter_Service, leave_Service },
	{ _res_StrID_GroupID, 0, enter_GroupID, leave_GroupID },
	{ _res_StrID_ServiceID, 0, enter_ServiceID, leave_ServiceID },
	{ _res_StrID_Name, 0, enter_Name, leave_Name },
	{ _res_StrID_ParentServiceID, 0, enter_ParentServiceID, leave_ParentServiceID },
	{ _res_StrID_StartDate, 0, enter_StartDate, leave_StartDate },
	{ _res_StrID_EndDate, 0, enter_EndDate, leave_EndDate },
	{ 0, 0, 0, 0 },
};
