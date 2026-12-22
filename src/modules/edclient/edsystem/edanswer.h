/*
 * The answers of the server, as the tag handlers (tags/) build them. A number not received is -1, except the
 * service_status of the services of GetGroup and GetQuitService, which is 0.
 */

#ifndef EDANSWER_H
#define EDANSWER_H

/* A string of the answer; it points into the text received. */
typedef struct {
	/* 0x00 */ char *text; /* 0: not received */
	/* 0x04 */ int len;
} EDString; /* size = 0x08 */

/* The start of every answer. */
#define ED_ANSWER_HEADER \
	/* 0x00 */ int server_status; \
	/* 0x04 */ EDString now_date

typedef struct {
	ED_ANSWER_HEADER;
} EDAnswer; /* size = 0x0C */

/* An entry of a list of services; each answer fills some of the fields. */
typedef struct {
	/* 0x00 */ int service_status;
	/* 0x04 */ EDString group_id;
	/* 0x0C */ EDString parent_service_id;
	/* 0x14 */ EDString service_id;
	/* 0x1C */ EDString name;
	/* 0x24 */ EDString start_date;
	/* 0x2C */ EDString end_date;
	/* 0x34 */ EDString ticket;
} EDService; /* size = 0x3C */

/* A purchase. */
typedef struct {
	/* 0x00 */ EDString order_no;
	/* 0x08 */ EDString group_id;
	/* 0x10 */ EDString service_id;
	/* 0x18 */ EDString name;
	/* 0x20 */ EDString sales_date;
	/* 0x28 */ EDString payment_name;
	/* 0x30 */ int price;
	/* 0x34 */ int tax_amount;
	/* 0x38 */ int tax_price;
} EDSale; /* size = 0x3C */

/* A way to pay a charge. */
typedef struct {
	/* 0x00 */ int payment_id;
	/* 0x04 */ EDString name;
} EDPayment; /* size = 0x0C */

/* A charge of a service. */
typedef struct {
	/* 0x00 */ EDString service_settlement_id;
	/* 0x08 */ EDString explanation;
	/* 0x10 */ int settlement_kind;
	/* 0x14 */ int end_term_setup;
	/* 0x18 */ EDString end_term_start_ym;
	/* 0x20 */ EDString end_term_end_ym;
	/* 0x28 */ int initial_free_term;
	/* 0x2C */ int term_validity;
	/* 0x30 */ int purchase_unit;
	/* 0x34 */ int price;
	/* 0x38 */ int tax_amount;
	/* 0x3C */ int tax_price;
	/* 0x40 */ int payment_count;
	/* 0x44 */ EDPayment *payments[1]; /* payment_count entries */
} EDSettlement; /* size = 0x48 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int group_auth_status;
	/* 0x10 */ int service_status;
	/* 0x14 */ EDString message;
	/* 0x1C */ EDString sg_message;
} EDGetGroupInfo; /* size = 0x24 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int service_count;
	/* 0x10 */ EDService *services[1]; /* service_count entries */
} EDGetGroup; /* size = 0x14 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int group_auth_status;
	/* 0x10 */ int service_status;
	/* 0x14 */ EDString msg_code;
	/* 0x1C */ EDString message;
	/* 0x24 */ int charge_status;
	/* 0x28 */ int purchase_status;
	/* 0x2C */ int auth_status;
	/* 0x30 */ EDString common_inq_id;
	/* 0x38 */ int service_count;
	/* 0x3C */ EDService *services[1]; /* service_count entries */
} EDAuthGroup; /* size = 0x40 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int auth_status;
	/* 0x10 */ int card_regist_status;
	/* 0x14 */ EDString end_date;
	/* 0x1C */ EDString ticket;
} EDAuthService; /* size = 0x24 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int group_auth_status;
	/* 0x10 */ int service_status;
	/* 0x14 */ EDString message;
	/* 0x1C */ EDString agreement;
} EDGetServiceInfo; /* size = 0x24 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int group_auth_status;
	/* 0x10 */ EDString card_valid_start_ym;
	/* 0x18 */ EDString card_valid_end_ym;
	/* 0x20 */ int card_regist_status;
	/* 0x24 */ int settlement_count;
	/* 0x28 */ EDSettlement *settlements[1]; /* settlement_count entries */
} EDGetServiceSettlement; /* size = 0x2C */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int group_auth_status;
	/* 0x10 */ int order_status;
	/* 0x14 */ EDString end_date;
	/* 0x1C */ EDString order_no;
	/* 0x24 */ int card_security_flag;
	/* 0x28 */ int birth_md_flag;
} EDOrderService; /* size = 0x2C */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int check_status;
	/* 0x10 */ int card_security_flag;
	/* 0x14 */ int birth_md_flag;
} EDCheckCard; /* size = 0x18 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int auth_status;
	/* 0x10 */ int purchase_status;
	/* 0x14 */ EDString common_inq_id;
	/* 0x1C */ EDString ticket;
} EDPurchaseService; /* size = 0x24 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int regist_status;
} EDRegistCardInfo; /* size = 0x10 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int service_status;
	/* 0x10 */ EDString message;
} EDGetQuitInfo; /* size = 0x18 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int auth_status;
	/* 0x10 */ int service_count;
	/* 0x14 */ EDService *services[1]; /* service_count entries */
} EDGetQuitService; /* size = 0x18 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int quit_status;
} EDQuitService; /* size = 0x10 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int service_status;
	/* 0x10 */ EDString message;
} EDGetHistoryInfo; /* size = 0x18 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int auth_status;
	/* 0x10 */ int real_sales_number; /* all the purchases, also those not in the list */
	/* 0x14 */ int sales_count;
	/* 0x18 */ EDSale *sales[1]; /* sales_count entries */
} EDGetHistory; /* size = 0x1C */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int service_status;
	/* 0x10 */ EDString message;
} EDGetMemberAdminInfo; /* size = 0x18 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int get_status;
	/* 0x10 */ EDString mail_address;
	/* 0x18 */ int mail_request_flag;
	/* 0x1C */ EDString family_name_kana;
	/* 0x24 */ EDString given_name_kana;
	/* 0x2C */ EDString zip_code;
	/* 0x34 */ EDString birth_ymd;
	/* 0x3C */ int sex;
	/* 0x40 */ EDString card_no;
	/* 0x48 */ EDString common_inq_id;
} EDGetMember; /* size = 0x50 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int regist_status;
	/* 0x10 */ EDString auth_id;
	/* 0x18 */ EDString common_inq_id;
} EDRegistMember; /* size = 0x20 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int change_status;
} EDChangeMember; /* size = 0x10 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int quit_status;
} EDQuitMember; /* size = 0x10 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ EDString agreement;
	/* 0x14 */ EDString agreement_u12; /* for a member under 12 */
} EDGetMemberAgreement; /* size = 0x1C */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int get_status;
	/* 0x10 */ EDString mail_address;
	/* 0x18 */ EDString family_name_kana;
	/* 0x20 */ EDString given_name_kana;
	/* 0x28 */ EDString birth_ymd;
	/* 0x30 */ int sex;
	/* 0x34 */ EDString card_no;
	/* 0x3C */ EDString card_valid_ym;
} EDGetECMember; /* size = 0x44 */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int auth_status;
	/* 0x10 */ int purchase_status;
	/* 0x14 */ EDString wm_session_id;
	/* 0x1C */ EDString wm_error_code;
	/* 0x24 */ EDString wm_message;
	/* 0x2C */ EDString common_inq_id;
	/* 0x34 */ EDString ticket;
} EDWMPurchaseService; /* size = 0x3C */

typedef struct {
	ED_ANSWER_HEADER;
} EDStopWebMoney; /* size = 0x0C */

typedef struct {
	ED_ANSWER_HEADER;
	/* 0x0C */ int group_auth_status;
	/* 0x10 */ int service_status;
	/* 0x14 */ EDString msg_code;
	/* 0x1C */ EDString message;
	/* 0x24 */ int charge_status;
} EDGetGroupChargeInfo; /* size = 0x28 */

#endif
