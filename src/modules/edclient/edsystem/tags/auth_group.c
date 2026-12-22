/*
 * The answer of AuthGroup: the access of a member to a group, and its services.
 */

#include "tag_handlers.h"

typedef struct {
	/* 0x00 */ XMLContext base;
	/* 0x0C */ int index; /* of the current service */
	/* 0x10 */ int in_service; /* ServiceStatus is a tag of the group and of a service */
} AuthGroupContext; /* size = 0x14 */

static __inline__ EDService *find_service(EDAuthGroup *answer, XMLContext *ctx)
{
	return GET_ENTRY(answer, services, ctx, AuthGroupContext, index);
}

static __inline__ EDService *get_service(XMLContext *ctx)
{
	return find_service(get_answer(ctx), ctx);
}

static void enter_AuthGroup(char *text, XMLContext *ctx_)
{
	AuthGroupContext *ctx = (AuthGroupContext *)ctx_;
	EDAuthGroup *answer = create_answer(ctx_, sizeof(*ctx), sizeof(*answer));

	if (answer != 0) {
		answer->group_auth_status = -1;
		answer->service_status = -1;
		answer->purchase_status = -1;
		answer->charge_status = -1;
		answer->auth_status = -1;
		answer->service_count = -1;
	}
	ctx->index = 0;
	ctx->in_service = 0;
}

static void leave_AuthGroup(char *text, XMLContext *ctx)
{
	EDAuthGroup *answer = get_answer(ctx);

	if (answer != 0) {
		END_STRING(answer, now_date);
		END_STRING(answer, msg_code);
		END_STRING(answer, message);
		END_STRING(answer, common_inq_id);
	}
}

ENTER_INT(GroupAuthStatus, EDAuthGroup, get_answer, group_auth_status)
ENTER_STRING(MsgCode, EDAuthGroup, get_answer, msg_code)
LEAVE_STRING(MsgCode, EDAuthGroup, get_answer, msg_code)
ENTER_STRING(Message, EDAuthGroup, get_answer, message)
LEAVE_STRING(Message, EDAuthGroup, get_answer, message)
ENTER_INT(PurchaseStatus, EDAuthGroup, get_answer, purchase_status)
ENTER_INT(ChargeStatus, EDAuthGroup, get_answer, charge_status)
ENTER_INT(AuthStatus, EDAuthGroup, get_answer, auth_status)
ENTER_STRING(CommonInqID, EDAuthGroup, get_answer, common_inq_id)
LEAVE_STRING(CommonInqID, EDAuthGroup, get_answer, common_inq_id)

static void enter_ServiceIDNumber(char *text, XMLContext *ctx)
{
	EDAuthGroup *answer = get_answer(ctx);

	answer->service_count = atoi(text);
	ctx->next = (char *)&answer->services[answer->service_count];
}

static void enter_Service(char *text, XMLContext *ctx_)
{
	AuthGroupContext *ctx = (AuthGroupContext *)ctx_;
	EDAuthGroup *answer = get_answer(ctx_);
	EDService *service = create_entry(ctx_, answer->services, ctx->index, sizeof(*service));

	if (service != 0) {
		service->service_status = -1;
	}
	ctx->in_service = 1;
}

static void leave_Service(char *text, XMLContext *ctx)
{
	EDService *service = get_service(ctx);

	if (service != 0) {
		END_STRING(service, service_id);
		END_STRING(service, name);
		END_STRING(service, parent_service_id);
		END_STRING(service, end_date);
		END_STRING(service, ticket);
	}
	((AuthGroupContext *)ctx)->index++;
	((AuthGroupContext *)ctx)->in_service = 0;
}

static void enter_ServiceStatus(char *text, XMLContext *ctx)
{
	EDAuthGroup *answer = get_answer(ctx);
	EDService *service = find_service(answer, ctx);

	if (((AuthGroupContext *)ctx)->in_service) {
		if (service != 0) {
			service->service_status = atoi(text);
		}
	} else if (answer != 0) {
		answer->service_status = atoi(text);
	}
}

ENTER_STRING(ServiceID, EDService, get_service, service_id)
LEAVE_STRING(ServiceID, EDService, get_service, service_id)
ENTER_STRING(Name, EDService, get_service, name)
LEAVE_STRING(Name, EDService, get_service, name)
ENTER_STRING(ParentServiceID, EDService, get_service, parent_service_id)
LEAVE_STRING(ParentServiceID, EDService, get_service, parent_service_id)
ENTER_STRING(EndDate, EDService, get_service, end_date)
LEAVE_STRING(EndDate, EDService, get_service, end_date)
ENTER_STRING(Ticket, EDService, get_service, ticket)
LEAVE_STRING(Ticket, EDService, get_service, ticket)

const XMLTag xml_tag_AuthGroup[] = {
	{ _res_StrID_AuthGroup, 0, enter_AuthGroup, leave_AuthGroup },
	{ _res_StrID_NowDate, 0, _enter_NowDate, _leave_NowDate },
	{ _res_StrID_ServerStatus, 0, _enter_ServerStatus, 0 },
	{ _res_StrID_GroupAuthStatus, 0, enter_GroupAuthStatus, 0 },
	{ _res_StrID_ServiceStatus, 0, enter_ServiceStatus, 0 },
	{ _res_StrID_PurchaseStatus, 0, enter_PurchaseStatus, 0 },
	{ _res_StrID_MsgCode, 0, enter_MsgCode, leave_MsgCode },
	{ _res_StrID_Message, 0, enter_Message, leave_Message },
	{ _res_StrID_ChargeStatus, 0, enter_ChargeStatus, 0 },
	{ _res_StrID_AuthStatus, 0, enter_AuthStatus, 0 },
	{ _res_StrID_CommonInqID, 0, enter_CommonInqID, leave_CommonInqID },
	{ _res_StrID_ServiceIDNumber, 0, enter_ServiceIDNumber, 0 },
	{ _res_StrID_Service, 0, enter_Service, leave_Service },
	{ _res_StrID_ServiceID, 0, enter_ServiceID, leave_ServiceID },
	{ _res_StrID_Name, 0, enter_Name, leave_Name },
	{ _res_StrID_ParentServiceID, 0, enter_ParentServiceID, leave_ParentServiceID },
	{ _res_StrID_EndDate, 0, enter_EndDate, leave_EndDate },
	{ _res_StrID_Ticket, 0, enter_Ticket, leave_Ticket },
	{ 0, 0, 0, 0 },
};
