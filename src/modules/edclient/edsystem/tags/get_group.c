/*
 * The answer of GetGroup: the services of a group. No script sends it.
 */

#include "tag_handlers.h"

static __inline__ EDService *get_service(XMLContext *ctx)
{
	EDGetGroup *answer = get_answer(ctx);

	return GET_ENTRY(answer, services, ctx, ListContext, index);
}

static void enter_GetGroup(char *text, XMLContext *ctx_)
{
	ListContext *ctx = (ListContext *)ctx_;
	EDGetGroup *answer = create_answer(ctx_, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->service_count = -1;
	}
	ctx->index = 0;
}

static void leave_GetGroup(char *text, XMLContext *ctx)
{
	EDGetGroup *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
	}
}

static void enter_ServiceIDNumber(char *text, XMLContext *ctx)
{
	EDGetGroup *answer = get_answer(ctx);

	answer->service_count = atoi(text);
	ctx->next = (char *)&answer->services[answer->service_count];
}

static void enter_Service(char *text, XMLContext *ctx_)
{
	ListContext *ctx = (ListContext *)ctx_;
	EDGetGroup *answer = get_answer(ctx_);

	create_entry(ctx_, answer->services, ctx->index, sizeof(EDService));
}

static void leave_Service(char *text, XMLContext *ctx)
{
	EDService *service = get_service(ctx);

	if (service != 0) {
		END_STRING(service, service_id);
		END_STRING(service, name);
	}
	((ListContext *)ctx)->index++;
}

ENTER_STRING(ServiceID, EDService, get_service, service_id)
LEAVE_STRING(ServiceID, EDService, get_service, service_id)
ENTER_STRING(Name, EDService, get_service, name)
LEAVE_STRING(Name, EDService, get_service, name)

const XMLTag xml_tag_GetGroup[] = {
	{ _res_StrID_GetGroup, 0, enter_GetGroup, leave_GetGroup },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_ServiceIDNumber, 0, enter_ServiceIDNumber, 0 },
	{ _res_StrID_Service, 0, enter_Service, leave_Service },
	{ _res_StrID_ServiceID, 0, enter_ServiceID, leave_ServiceID },
	{ _res_StrID_Name, 0, enter_Name, leave_Name },
	{ 0, 0, 0, 0 },
};
