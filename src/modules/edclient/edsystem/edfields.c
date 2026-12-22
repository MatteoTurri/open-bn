/*
 * The fields of the answers, for those who read them by index: the natives edsClientGetInt, edsClientGetStr and
 * edsClientEnter. The order is that of the enums of the scripts (src/bnx/include/edpage.inc).
 */

#include <stddef.h>

#include "edanswer.h"
#include "sceedsystem.h"

#define INT_FIELD(type, field) { SCE_ED_FIELD_INT, offsetof(type, field) }
#define STRING_FIELD(type, field) { SCE_ED_FIELD_STRING, offsetof(type, field) }
#define LIST_FIELD(type, field) { SCE_ED_FIELD_LIST, offsetof(type, field) }

/* A record without a list, and one whose last field is a list. */
#define NUM_FIELDS(fields) (sizeof(fields) / sizeof((fields)[0]))
#define RECORD(fields) { NUM_FIELDS(fields), fields, 0, 0 }
#define LIST_RECORD(fields, entry) { NUM_FIELDS(fields) - 1, fields, NUM_FIELDS(fields) - 2, &(entry) }

static sceEDField service_fields[] = {
	INT_FIELD(EDService, service_status),
	STRING_FIELD(EDService, group_id),
	STRING_FIELD(EDService, parent_service_id),
	STRING_FIELD(EDService, service_id),
	STRING_FIELD(EDService, name),
	STRING_FIELD(EDService, start_date),
	STRING_FIELD(EDService, end_date),
	STRING_FIELD(EDService, ticket),
};

static sceEDField payment_fields[] = {
	INT_FIELD(EDPayment, payment_id),
	STRING_FIELD(EDPayment, name),
};

static sceEDField settlement_fields[] = {
	STRING_FIELD(EDSettlement, service_settlement_id),
	STRING_FIELD(EDSettlement, explanation),
	INT_FIELD(EDSettlement, settlement_kind),
	INT_FIELD(EDSettlement, end_term_setup),
	STRING_FIELD(EDSettlement, end_term_start_ym),
	STRING_FIELD(EDSettlement, end_term_end_ym),
	INT_FIELD(EDSettlement, initial_free_term),
	INT_FIELD(EDSettlement, term_validity),
	INT_FIELD(EDSettlement, purchase_unit),
	INT_FIELD(EDSettlement, price),
	INT_FIELD(EDSettlement, tax_amount),
	INT_FIELD(EDSettlement, tax_price),
	INT_FIELD(EDSettlement, payment_count),
	LIST_FIELD(EDSettlement, payments),
};

static sceEDField sale_fields[] = {
	STRING_FIELD(EDSale, order_no),
	STRING_FIELD(EDSale, group_id),
	STRING_FIELD(EDSale, service_id),
	STRING_FIELD(EDSale, name),
	STRING_FIELD(EDSale, sales_date),
	STRING_FIELD(EDSale, payment_name),
	INT_FIELD(EDSale, price),
	INT_FIELD(EDSale, tax_amount),
	INT_FIELD(EDSale, tax_price),
};

static sceEDField get_group_info_fields[] = {
	INT_FIELD(EDGetGroupInfo, group_auth_status),
	INT_FIELD(EDGetGroupInfo, service_status),
	STRING_FIELD(EDGetGroupInfo, message),
	STRING_FIELD(EDGetGroupInfo, sg_message),
};

/* Also of GetHistoryInfo and GetMemberAdminInfo. */
static sceEDField get_quit_info_fields[] = {
	INT_FIELD(EDGetQuitInfo, service_status),
	STRING_FIELD(EDGetQuitInfo, message),
};

static sceEDField get_service_info_fields[] = {
	INT_FIELD(EDGetServiceInfo, group_auth_status),
	INT_FIELD(EDGetServiceInfo, service_status),
	STRING_FIELD(EDGetServiceInfo, message),
	STRING_FIELD(EDGetServiceInfo, agreement),
};

static sceEDField get_group_fields[] = {
	INT_FIELD(EDGetGroup, service_count),
	LIST_FIELD(EDGetGroup, services),
};

static sceEDField auth_group_fields[] = {
	INT_FIELD(EDAuthGroup, group_auth_status),
	INT_FIELD(EDAuthGroup, service_status),
	STRING_FIELD(EDAuthGroup, msg_code),
	STRING_FIELD(EDAuthGroup, message),
	INT_FIELD(EDAuthGroup, charge_status),
	INT_FIELD(EDAuthGroup, purchase_status),
	INT_FIELD(EDAuthGroup, auth_status),
	STRING_FIELD(EDAuthGroup, common_inq_id),
	INT_FIELD(EDAuthGroup, service_count),
	LIST_FIELD(EDAuthGroup, services),
};

static sceEDField get_quit_service_fields[] = {
	INT_FIELD(EDGetQuitService, auth_status),
	INT_FIELD(EDGetQuitService, service_count),
	LIST_FIELD(EDGetQuitService, services),
};

static sceEDField auth_service_fields[] = {
	INT_FIELD(EDAuthService, auth_status),
	INT_FIELD(EDAuthService, card_regist_status),
	STRING_FIELD(EDAuthService, end_date),
	STRING_FIELD(EDAuthService, ticket),
};

static sceEDField get_service_settlement_fields[] = {
	INT_FIELD(EDGetServiceSettlement, group_auth_status),
	STRING_FIELD(EDGetServiceSettlement, card_valid_start_ym),
	STRING_FIELD(EDGetServiceSettlement, card_valid_end_ym),
	INT_FIELD(EDGetServiceSettlement, card_regist_status),
	INT_FIELD(EDGetServiceSettlement, settlement_count),
	LIST_FIELD(EDGetServiceSettlement, settlements),
};

static sceEDField order_service_fields[] = {
	INT_FIELD(EDOrderService, group_auth_status),
	INT_FIELD(EDOrderService, order_status),
	STRING_FIELD(EDOrderService, end_date),
	STRING_FIELD(EDOrderService, order_no),
	INT_FIELD(EDOrderService, card_security_flag),
	INT_FIELD(EDOrderService, birth_md_flag),
};

static sceEDField check_card_fields[] = {
	INT_FIELD(EDCheckCard, check_status),
	INT_FIELD(EDCheckCard, card_security_flag),
	INT_FIELD(EDCheckCard, birth_md_flag),
};

static sceEDField purchase_service_fields[] = {
	INT_FIELD(EDPurchaseService, auth_status),
	INT_FIELD(EDPurchaseService, purchase_status),
	STRING_FIELD(EDPurchaseService, common_inq_id),
	STRING_FIELD(EDPurchaseService, ticket),
};

static sceEDField regist_card_info_fields[] = {
	INT_FIELD(EDRegistCardInfo, regist_status),
};

/* Also of QuitMember. */
static sceEDField quit_service_fields[] = {
	INT_FIELD(EDQuitService, quit_status),
};

static sceEDField get_history_fields[] = {
	INT_FIELD(EDGetHistory, auth_status),
	INT_FIELD(EDGetHistory, real_sales_number),
	INT_FIELD(EDGetHistory, sales_count),
	LIST_FIELD(EDGetHistory, sales),
};

static sceEDField get_member_fields[] = {
	INT_FIELD(EDGetMember, get_status),
	STRING_FIELD(EDGetMember, mail_address),
	INT_FIELD(EDGetMember, mail_request_flag),
	STRING_FIELD(EDGetMember, family_name_kana),
	STRING_FIELD(EDGetMember, given_name_kana),
	STRING_FIELD(EDGetMember, zip_code),
	STRING_FIELD(EDGetMember, birth_ymd),
	INT_FIELD(EDGetMember, sex),
	STRING_FIELD(EDGetMember, card_no),
	STRING_FIELD(EDGetMember, common_inq_id),
};

static sceEDField regist_member_fields[] = {
	INT_FIELD(EDRegistMember, regist_status),
	STRING_FIELD(EDRegistMember, auth_id),
	STRING_FIELD(EDRegistMember, common_inq_id),
};

static sceEDField change_member_fields[] = {
	INT_FIELD(EDChangeMember, change_status),
};

static sceEDField get_member_agreement_fields[] = {
	STRING_FIELD(EDGetMemberAgreement, agreement),
	STRING_FIELD(EDGetMemberAgreement, agreement_u12),
};

static sceEDField get_ec_member_fields[] = {
	INT_FIELD(EDGetECMember, get_status),
	STRING_FIELD(EDGetECMember, mail_address),
	STRING_FIELD(EDGetECMember, family_name_kana),
	STRING_FIELD(EDGetECMember, given_name_kana),
	STRING_FIELD(EDGetECMember, birth_ymd),
	INT_FIELD(EDGetECMember, sex),
	STRING_FIELD(EDGetECMember, card_no),
	STRING_FIELD(EDGetECMember, card_valid_ym),
};

static sceEDField wm_purchase_service_fields[] = {
	INT_FIELD(EDWMPurchaseService, auth_status),
	INT_FIELD(EDWMPurchaseService, purchase_status),
	STRING_FIELD(EDWMPurchaseService, wm_session_id),
	STRING_FIELD(EDWMPurchaseService, wm_error_code),
	STRING_FIELD(EDWMPurchaseService, wm_message),
	STRING_FIELD(EDWMPurchaseService, common_inq_id),
	STRING_FIELD(EDWMPurchaseService, ticket),
};

static sceEDField get_group_charge_info_fields[] = {
	INT_FIELD(EDGetGroupChargeInfo, group_auth_status),
	INT_FIELD(EDGetGroupChargeInfo, service_status),
	STRING_FIELD(EDGetGroupChargeInfo, msg_code),
	STRING_FIELD(EDGetGroupChargeInfo, message),
	INT_FIELD(EDGetGroupChargeInfo, charge_status),
};

/* NOTE: bug: the services have 8 fields; the ninth is the first of payment_fields */
static sceEDRecord service_record = { 9, service_fields, 0, 0 };
static sceEDRecord payment_record = RECORD(payment_fields);
static sceEDRecord settlement_record = LIST_RECORD(settlement_fields, payment_record);
static sceEDRecord sale_record = RECORD(sale_fields);

sceEDRecord _tag_cmd[SCE_ED_REQUEST_MAX] = {
	RECORD(get_group_info_fields), /* GetGroupInfo */
	LIST_RECORD(get_group_fields, service_record), /* GetGroup */
	LIST_RECORD(auth_group_fields, service_record), /* AuthGroup */
	RECORD(auth_service_fields), /* AuthService */
	RECORD(get_service_info_fields), /* GetServiceInfo */
	LIST_RECORD(get_service_settlement_fields, settlement_record), /* GetServiceSettlement */
	RECORD(order_service_fields), /* OrderService */
	RECORD(check_card_fields), /* CheckCard */
	RECORD(purchase_service_fields), /* PurchaseService */
	RECORD(regist_card_info_fields), /* RegistCardInfo */
	RECORD(get_quit_info_fields), /* GetQuitInfo */
	LIST_RECORD(get_quit_service_fields, service_record), /* GetQuitService */
	RECORD(quit_service_fields), /* QuitService */
	RECORD(get_quit_info_fields), /* GetHistoryInfo */
	LIST_RECORD(get_history_fields, sale_record), /* GetHistory */
	RECORD(get_quit_info_fields), /* GetMemberAdminInfo */
	RECORD(get_member_fields), /* GetMember */
	RECORD(regist_member_fields), /* RegistMember */
	RECORD(change_member_fields), /* ChangeMember */
	RECORD(quit_service_fields), /* QuitMember */
	RECORD(get_member_agreement_fields), /* GetMemberAgreement */
	RECORD(get_ec_member_fields), /* GetECMember */
	RECORD(wm_purchase_service_fields), /* WMPurchaseService */
	{ 0, 0, 0, 0 }, /* StopWebMoney */
	RECORD(get_group_charge_info_fields), /* GetGroupChargeInfo */
};
