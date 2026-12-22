/*
 * The tag tables of the answers, one for each request (tags/), and the handlers of the tags they share.
 */

#ifndef TAG_TABLES_H
#define TAG_TABLES_H

#include "edxml.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const XMLTag xml_tag_GetGroupInfo[];
extern const XMLTag xml_tag_GetGroup[];
extern const XMLTag xml_tag_AuthGroup[];
extern const XMLTag xml_tag_AuthService[];
extern const XMLTag xml_tag_GetServiceInfo[];
extern const XMLTag xml_tag_GetServiceSettlement[];
extern const XMLTag xml_tag_OrderService[];
extern const XMLTag xml_tag_CheckCard[];
extern const XMLTag xml_tag_PurchaseService[];
extern const XMLTag xml_tag_RegistCardInfo[];
extern const XMLTag xml_tag_GetQuitInfo[];
extern const XMLTag xml_tag_GetQuitService[];
extern const XMLTag xml_tag_QuitService[];
extern const XMLTag xml_tag_GetHistoryInfo[];
extern const XMLTag xml_tag_GetHistory[];
extern const XMLTag xml_tag_GetMemberAdminInfo[];
extern const XMLTag xml_tag_GetMember[];
extern const XMLTag xml_tag_RegistMember[];
extern const XMLTag xml_tag_ChangeMember[];
extern const XMLTag xml_tag_QuitMember[];
extern const XMLTag xml_tag_GetMemberAgreement[];
extern const XMLTag xml_tag_GetECMember[];
extern const XMLTag xml_tag_WMPurchaseService[];
extern const XMLTag xml_tag_StopWebMoney[];
extern const XMLTag xml_tag_GetGroupChargeInfo[];

void _enter_ServerStatus(char *text, XMLContext *ctx);
void _enter_NowDate(char *text, XMLContext *ctx);
void _leave_NowDate(char *text, XMLContext *ctx);

#ifdef __cplusplus
}
#endif

#endif
