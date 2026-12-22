/*
 * The strings of the EDSystem library: the names of the tags, of the parameters and of the requests, and the
 * texts of HTTP and XML. They are obfuscated: every word of a string, up to its terminator, is XORed with RES_KEY.
 */

#include "edres.h"

#define RES_KEY 0x49454353 /* "SCEI" */

#define RES1(a) (a) ^ 'S'
#define RES2(a, b) (a) ^ 'S', (b) ^ 'C'
#define RES3(a, b, c) (a) ^ 'S', (b) ^ 'C', (c) ^ 'E'
#define RES4(a, b, c, d) (a) ^ 'S', (b) ^ 'C', (c) ^ 'E', (d) ^ 'I'

char _res_StrID_GroupID[] = { RES4('G', 'r', 'o', 'u'), RES4('p', 'I', 'D', '\0'), 0 };
char _res_StrID_GroupPasswd[] = { RES4('G', 'r', 'o', 'u'), RES4('p', 'P', 'a', 's'), RES4('s', 'w', 'd', '\0'), 0 };
char _res_StrID_ServiceID[] = { RES4('S', 'e', 'r', 'v'), RES4('i', 'c', 'e', 'I'), RES2('D', '\0'), 0 };
char _res_StrID_AuthSystemID[] = { RES4('A', 'u', 't', 'h'), RES4('S', 'y', 's', 't'), RES4('e', 'm', 'I', 'D'),
	RES1('\0'), 0 };
char _res_StrID_AuthID[] = { RES4('A', 'u', 't', 'h'), RES3('I', 'D', '\0'), 0 };
char _res_StrID_AuthPasswd[] = { RES4('A', 'u', 't', 'h'), RES4('P', 'a', 's', 's'), RES3('w', 'd', '\0'), 0 };
char _res_StrID_ServiceSettlementID[] = { RES4('S', 'e', 'r', 'v'), RES4('i', 'c', 'e', 'S'), RES4('e', 't', 't', 'l'),
	RES4('e', 'm', 'e', 'n'), RES4('t', 'I', 'D', '\0'), 0 };
char _res_StrID_SettlementEndTerm[] = { RES4('S', 'e', 't', 't'), RES4('l', 'e', 'm', 'e'), RES4('n', 't', 'E', 'n'),
	RES4('d', 'T', 'e', 'r'), RES2('m', '\0'), 0 };
char _res_StrID_StoreID[] = { RES4('S', 't', 'o', 'r'), RES4('e', 'I', 'D', '\0'), 0 };
char _res_StrID_PaymentID[] = { RES4('P', 'a', 'y', 'm'), RES4('e', 'n', 't', 'I'), RES2('D', '\0'), 0 };
char _res_StrID_CardNo[] = { RES4('C', 'a', 'r', 'd'), RES3('N', 'o', '\0'), 0 };
char _res_StrID_CardValidYM[] = { RES4('C', 'a', 'r', 'd'), RES4('V', 'a', 'l', 'i'), RES4('d', 'Y', 'M', '\0'), 0 };
char _res_StrID_AccountID[] = { RES4('A', 'c', 'c', 'o'), RES4('u', 'n', 't', 'I'), RES2('D', '\0'), 0 };
char _res_StrID_AccountPasswd[] = { RES4('A', 'c', 'c', 'o'), RES4('u', 'n', 't', 'P'), RES4('a', 's', 's', 'w'),
	RES2('d', '\0'), 0 };
char _res_StrID_OrderNo[] = { RES4('O', 'r', 'd', 'e'), RES4('r', 'N', 'o', '\0'), 0 };
char _res_StrID_SecurityCode[] = { RES4('S', 'e', 'c', 'u'), RES4('r', 'i', 't', 'y'), RES4('C', 'o', 'd', 'e'),
	RES1('\0'), 0 };
char _res_StrID_BirthMD[] = { RES4('B', 'i', 'r', 't'), RES4('h', 'M', 'D', '\0'), 0 };
char _res_StrID_MailAddress[] = { RES4('M', 'a', 'i', 'l'), RES4('A', 'd', 'd', 'r'), RES4('e', 's', 's', '\0'), 0 };
char _res_StrID_MailRequestFlag[] = { RES4('M', 'a', 'i', 'l'), RES4('R', 'e', 'q', 'u'), RES4('e', 's', 't', 'F'),
	RES4('l', 'a', 'g', '\0'), 0 };
char _res_StrID_FamilyNameKana[] = { RES4('F', 'a', 'm', 'i'), RES4('l', 'y', 'N', 'a'), RES4('m', 'e', 'K', 'a'),
	RES3('n', 'a', '\0'), 0 };
char _res_StrID_GivenNameKana[] = { RES4('G', 'i', 'v', 'e'), RES4('n', 'N', 'a', 'm'), RES4('e', 'K', 'a', 'n'),
	RES2('a', '\0'), 0 };
char _res_StrID_BirthYMD[] = { RES4('B', 'i', 'r', 't'), RES4('h', 'Y', 'M', 'D'), RES1('\0'), 0 };
char _res_StrID_Sex[] = { RES4('S', 'e', 'x', '\0'), 0 };
char _res_StrID_DomainCheckFlag[] = { RES4('D', 'o', 'm', 'a'), RES4('i', 'n', 'C', 'h'), RES4('e', 'c', 'k', 'F'),
	RES4('l', 'a', 'g', '\0'), 0 };
char _res_StrID_NewAuthPasswd[] = { RES4('N', 'e', 'w', 'A'), RES4('u', 't', 'h', 'P'), RES4('a', 's', 's', 'w'),
	RES2('d', '\0'), 0 };
char _res_StrID_NewMailAddress[] = { RES4('N', 'e', 'w', 'M'), RES4('a', 'i', 'l', 'A'), RES4('d', 'd', 'r', 'e'),
	RES3('s', 's', '\0'), 0 };
char _res_StrID_NewMailRequestFlag[] = { RES4('N', 'e', 'w', 'M'), RES4('a', 'i', 'l', 'R'), RES4('e', 'q', 'u', 'e'),
	RES4('s', 't', 'F', 'l'), RES3('a', 'g', '\0'), 0 };
char _res_StrID_NewBirthYMD[] = { RES4('N', 'e', 'w', 'B'), RES4('i', 'r', 't', 'h'), RES4('Y', 'M', 'D', '\0'), 0 };
char _res_StrID_NewSex[] = { RES4('N', 'e', 'w', 'S'), RES3('e', 'x', '\0'), 0 };
char _res_StrID_NewCardNo[] = { RES4('N', 'e', 'w', 'C'), RES4('a', 'r', 'd', 'N'), RES2('o', '\0'), 0 };
char _res_StrID_NewCardValidYM[] = { RES4('N', 'e', 'w', 'C'), RES4('a', 'r', 'd', 'V'), RES4('a', 'l', 'i', 'd'),
	RES3('Y', 'M', '\0'), 0 };
char _res_StrID_ECAuthID[] = { RES4('E', 'C', 'A', 'u'), RES4('t', 'h', 'I', 'D'), RES1('\0'), 0 };
char _res_StrID_ECAuthPasswd[] = { RES4('E', 'C', 'A', 'u'), RES4('t', 'h', 'P', 'a'), RES4('s', 's', 'w', 'd'),
	RES1('\0'), 0 };
char _res_StrID_MemberStatus[] = { RES4('M', 'e', 'm', 'b'), RES4('e', 'r', 'S', 't'), RES4('a', 't', 'u', 's'),
	RES1('\0'), 0 };
char _res_StrID_GetGroupInfo[] = { RES4('G', 'e', 't', 'G'), RES4('r', 'o', 'u', 'p'), RES4('I', 'n', 'f', 'o'),
	RES1('\0'), 0 };
char _res_StrID_GetGroup[] = { RES4('G', 'e', 't', 'G'), RES4('r', 'o', 'u', 'p'), RES1('\0'), 0 };
char _res_StrID_AuthGroup[] = { RES4('A', 'u', 't', 'h'), RES4('G', 'r', 'o', 'u'), RES2('p', '\0'), 0 };
char _res_StrID_AuthService[] = { RES4('A', 'u', 't', 'h'), RES4('S', 'e', 'r', 'v'), RES4('i', 'c', 'e', '\0'), 0 };
char _res_StrID_GetServiceInfo[] = { RES4('G', 'e', 't', 'S'), RES4('e', 'r', 'v', 'i'), RES4('c', 'e', 'I', 'n'),
	RES3('f', 'o', '\0'), 0 };
char _res_StrID_GetServiceSettlement[] = { RES4('G', 'e', 't', 'S'), RES4('e', 'r', 'v', 'i'), RES4('c', 'e', 'S', 'e'),
	RES4('t', 't', 'l', 'e'), RES4('m', 'e', 'n', 't'), RES1('\0'), 0 };
char _res_StrID_OrderService[] = { RES4('O', 'r', 'd', 'e'), RES4('r', 'S', 'e', 'r'), RES4('v', 'i', 'c', 'e'),
	RES1('\0'), 0 };
char _res_StrID_CheckCard[] = { RES4('C', 'h', 'e', 'c'), RES4('k', 'C', 'a', 'r'), RES2('d', '\0'), 0 };
char _res_StrID_PurchaseService[] = { RES4('P', 'u', 'r', 'c'), RES4('h', 'a', 's', 'e'), RES4('S', 'e', 'r', 'v'),
	RES4('i', 'c', 'e', '\0'), 0 };
char _res_StrID_RegistCardInfo[] = { RES4('R', 'e', 'g', 'i'), RES4('s', 't', 'C', 'a'), RES4('r', 'd', 'I', 'n'),
	RES3('f', 'o', '\0'), 0 };
char _res_StrID_GetQuitInfo[] = { RES4('G', 'e', 't', 'Q'), RES4('u', 'i', 't', 'I'), RES4('n', 'f', 'o', '\0'), 0 };
char _res_StrID_GetQuitService[] = { RES4('G', 'e', 't', 'Q'), RES4('u', 'i', 't', 'S'), RES4('e', 'r', 'v', 'i'),
	RES3('c', 'e', '\0'), 0 };
char _res_StrID_QuitService[] = { RES4('Q', 'u', 'i', 't'), RES4('S', 'e', 'r', 'v'), RES4('i', 'c', 'e', '\0'), 0 };
char _res_StrID_GetHistoryInfo[] = { RES4('G', 'e', 't', 'H'), RES4('i', 's', 't', 'o'), RES4('r', 'y', 'I', 'n'),
	RES3('f', 'o', '\0'), 0 };
char _res_StrID_GetHistory[] = { RES4('G', 'e', 't', 'H'), RES4('i', 's', 't', 'o'), RES3('r', 'y', '\0'), 0 };
char _res_StrID_GetMemberAdminInfo[] = { RES4('G', 'e', 't', 'M'), RES4('e', 'm', 'b', 'e'), RES4('r', 'A', 'd', 'm'),
	RES4('i', 'n', 'I', 'n'), RES3('f', 'o', '\0'), 0 };
char _res_StrID_GetMember[] = { RES4('G', 'e', 't', 'M'), RES4('e', 'm', 'b', 'e'), RES2('r', '\0'), 0 };
char _res_StrID_RegistMember[] = { RES4('R', 'e', 'g', 'i'), RES4('s', 't', 'M', 'e'), RES4('m', 'b', 'e', 'r'),
	RES1('\0'), 0 };
char _res_StrID_ChangeMember[] = { RES4('C', 'h', 'a', 'n'), RES4('g', 'e', 'M', 'e'), RES4('m', 'b', 'e', 'r'),
	RES1('\0'), 0 };
char _res_StrID_QuitMember[] = { RES4('Q', 'u', 'i', 't'), RES4('M', 'e', 'm', 'b'), RES3('e', 'r', '\0'), 0 };
char _res_StrID_GetMemberAgreement[] = { RES4('G', 'e', 't', 'M'), RES4('e', 'm', 'b', 'e'), RES4('r', 'A', 'g', 'r'),
	RES4('e', 'e', 'm', 'e'), RES3('n', 't', '\0'), 0 };
char _res_StrID_GetECMember[] = { RES4('G', 'e', 't', 'E'), RES4('C', 'M', 'e', 'm'), RES4('b', 'e', 'r', '\0'), 0 };
char _res_StrID_WMPurchaseService[] = { RES4('W', 'M', 'P', 'u'), RES4('r', 'c', 'h', 'a'), RES4('s', 'e', 'S', 'e'),
	RES4('r', 'v', 'i', 'c'), RES2('e', '\0'), 0 };
char _res_StrID_StopWebMoney[] = { RES4('S', 't', 'o', 'p'), RES4('W', 'e', 'b', 'M'), RES4('o', 'n', 'e', 'y'),
	RES1('\0'), 0 };
char _res_StrID_GetGroupChargeInfo[] = { RES4('G', 'e', 't', 'G'), RES4('r', 'o', 'u', 'p'), RES4('C', 'h', 'a', 'r'),
	RES4('g', 'e', 'I', 'n'), RES3('f', 'o', '\0'), 0 };
char _res_StrID_ServerStatus[] = { RES4('S', 'e', 'r', 'v'), RES4('e', 'r', 'S', 't'), RES4('a', 't', 'u', 's'),
	RES1('\0'), 0 };
char _res_StrID_NowDate[] = { RES4('N', 'o', 'w', 'D'), RES4('a', 't', 'e', '\0'), 0 };
char _res_StrID_ServiceIDNumber[] = { RES4('S', 'e', 'r', 'v'), RES4('i', 'c', 'e', 'I'), RES4('D', 'N', 'u', 'm'),
	RES4('b', 'e', 'r', '\0'), 0 };
char _res_StrID_Service[] = { RES4('S', 'e', 'r', 'v'), RES4('i', 'c', 'e', '\0'), 0 };
char _res_StrID_Name[] = { RES4('N', 'a', 'm', 'e'), RES1('\0'), 0 };
char _res_StrID_AuthStatus[] = { RES4('A', 'u', 't', 'h'), RES4('S', 't', 'a', 't'), RES3('u', 's', '\0'), 0 };
char _res_StrID_EndDate[] = { RES4('E', 'n', 'd', 'D'), RES4('a', 't', 'e', '\0'), 0 };
char _res_StrID_ChangeStatus[] = { RES4('C', 'h', 'a', 'n'), RES4('g', 'e', 'S', 't'), RES4('a', 't', 'u', 's'),
	RES1('\0'), 0 };
char _res_StrID_CheckStatus[] = { RES4('C', 'h', 'e', 'c'), RES4('k', 'S', 't', 'a'), RES4('t', 'u', 's', '\0'), 0 };
char _res_StrID_CardSecurityFlag[] = { RES4('C', 'a', 'r', 'd'), RES4('S', 'e', 'c', 'u'), RES4('r', 'i', 't', 'y'),
	RES4('F', 'l', 'a', 'g'), RES1('\0'), 0 };
char _res_StrID_BirthMDFlag[] = { RES4('B', 'i', 'r', 't'), RES4('h', 'M', 'D', 'F'), RES4('l', 'a', 'g', '\0'), 0 };
char _res_StrID_GetStatus[] = { RES4('G', 'e', 't', 'S'), RES4('t', 'a', 't', 'u'), RES2('s', '\0'), 0 };
char _res_StrID_ServiceStatus[] = { RES4('S', 'e', 'r', 'v'), RES4('i', 'c', 'e', 'S'), RES4('t', 'a', 't', 'u'),
	RES2('s', '\0'), 0 };
char _res_StrID_Message[] = { RES4('M', 'e', 's', 's'), RES4('a', 'g', 'e', '\0'), 0 };
char _res_StrID_Agreement[] = { RES4('A', 'g', 'r', 'e'), RES4('e', 'm', 'e', 'n'), RES2('t', '\0'), 0 };
char _res_StrID_RealSalesNumber[] = { RES4('R', 'e', 'a', 'l'), RES4('S', 'a', 'l', 'e'), RES4('s', 'N', 'u', 'm'),
	RES4('b', 'e', 'r', '\0'), 0 };
char _res_StrID_SalesNumber[] = { RES4('S', 'a', 'l', 'e'), RES4('s', 'N', 'u', 'm'), RES4('b', 'e', 'r', '\0'), 0 };
char _res_StrID_Sales[] = { RES4('S', 'a', 'l', 'e'), RES2('s', '\0'), 0 };
char _res_StrID_SalesDate[] = { RES4('S', 'a', 'l', 'e'), RES4('s', 'D', 'a', 't'), RES2('e', '\0'), 0 };
char _res_StrID_Price[] = { RES4('P', 'r', 'i', 'c'), RES2('e', '\0'), 0 };
char _res_StrID_TaxAmount[] = { RES4('T', 'a', 'x', 'A'), RES4('m', 'o', 'u', 'n'), RES2('t', '\0'), 0 };
char _res_StrID_TaxPrice[] = { RES4('T', 'a', 'x', 'P'), RES4('r', 'i', 'c', 'e'), RES1('\0'), 0 };
char _res_StrID_StartDate[] = { RES4('S', 't', 'a', 'r'), RES4('t', 'D', 'a', 't'), RES2('e', '\0'), 0 };
char _res_StrID_CardValidStartYM[] = { RES4('C', 'a', 'r', 'd'), RES4('V', 'a', 'l', 'i'), RES4('d', 'S', 't', 'a'),
	RES4('r', 't', 'Y', 'M'), RES1('\0'), 0 };
char _res_StrID_CardValidEndYM[] = { RES4('C', 'a', 'r', 'd'), RES4('V', 'a', 'l', 'i'), RES4('d', 'E', 'n', 'd'),
	RES3('Y', 'M', '\0'), 0 };
char _res_StrID_ServiceSettlementNumber[] = { RES4('S', 'e', 'r', 'v'), RES4('i', 'c', 'e', 'S'),
	RES4('e', 't', 't', 'l'), RES4('e', 'm', 'e', 'n'), RES4('t', 'N', 'u', 'm'), RES4('b', 'e', 'r', '\0'), 0 };
char _res_StrID_ServiceSettlement[] = { RES4('S', 'e', 'r', 'v'), RES4('i', 'c', 'e', 'S'), RES4('e', 't', 't', 'l'),
	RES4('e', 'm', 'e', 'n'), RES2('t', '\0'), 0 };
char _res_StrID_SettlementKind[] = { RES4('S', 'e', 't', 't'), RES4('l', 'e', 'm', 'e'), RES4('n', 't', 'K', 'i'),
	RES3('n', 'd', '\0'), 0 };
char _res_StrID_Explanation[] = { RES4('E', 'x', 'p', 'l'), RES4('a', 'n', 'a', 't'), RES4('i', 'o', 'n', '\0'), 0 };
char _res_StrID_EndTermSetup[] = { RES4('E', 'n', 'd', 'T'), RES4('e', 'r', 'm', 'S'), RES4('e', 't', 'u', 'p'),
	RES1('\0'), 0 };
char _res_StrID_EndTermStartYM[] = { RES4('E', 'n', 'd', 'T'), RES4('e', 'r', 'm', 'S'), RES4('t', 'a', 'r', 't'),
	RES3('Y', 'M', '\0'), 0 };
char _res_StrID_EndTermEndYM[] = { RES4('E', 'n', 'd', 'T'), RES4('e', 'r', 'm', 'E'), RES4('n', 'd', 'Y', 'M'),
	RES1('\0'), 0 };
char _res_StrID_InitialFreeTerm[] = { RES4('I', 'n', 'i', 't'), RES4('i', 'a', 'l', 'F'), RES4('r', 'e', 'e', 'T'),
	RES4('e', 'r', 'm', '\0'), 0 };
char _res_StrID_TermValidity[] = { RES4('T', 'e', 'r', 'm'), RES4('V', 'a', 'l', 'i'), RES4('d', 'i', 't', 'y'),
	RES1('\0'), 0 };
char _res_StrID_PurchaseUnit[] = { RES4('P', 'u', 'r', 'c'), RES4('h', 'a', 's', 'e'), RES4('U', 'n', 'i', 't'),
	RES1('\0'), 0 };
char _res_StrID_PaymentNumber[] = { RES4('P', 'a', 'y', 'm'), RES4('e', 'n', 't', 'N'), RES4('u', 'm', 'b', 'e'),
	RES2('r', '\0'), 0 };
char _res_StrID_Payment[] = { RES4('P', 'a', 'y', 'm'), RES4('e', 'n', 't', '\0'), 0 };
char _res_StrID_PaymentName[] = { RES4('P', 'a', 'y', 'm'), RES4('e', 'n', 't', 'N'), RES4('a', 'm', 'e', '\0'), 0 };
char _res_StrID_OrderStatus[] = { RES4('O', 'r', 'd', 'e'), RES4('r', 'S', 't', 'a'), RES4('t', 'u', 's', '\0'), 0 };
char _res_StrID_PurchaseStatus[] = { RES4('P', 'u', 'r', 'c'), RES4('h', 'a', 's', 'e'), RES4('S', 't', 'a', 't'),
	RES3('u', 's', '\0'), 0 };
char _res_StrID_QuitStatus[] = { RES4('Q', 'u', 'i', 't'), RES4('S', 't', 'a', 't'), RES3('u', 's', '\0'), 0 };
char _res_StrID_RegistStatus[] = { RES4('R', 'e', 'g', 'i'), RES4('s', 't', 'S', 't'), RES4('a', 't', 'u', 's'),
	RES1('\0'), 0 };
char _res_StrID_ScratchNo[] = { RES4('S', 'c', 'r', 'a'), RES4('t', 'c', 'h', 'N'), RES2('o', '\0'), 0 };
char _res_StrID_WMSessionID[] = { RES4('W', 'M', 'S', 'e'), RES4('s', 's', 'i', 'o'), RES4('n', 'I', 'D', '\0'), 0 };
char _res_StrID_WMErrorCode[] = { RES4('W', 'M', 'E', 'r'), RES4('r', 'o', 'r', 'C'), RES4('o', 'd', 'e', '\0'), 0 };
char _res_StrID_WMMessage[] = { RES4('W', 'M', 'M', 'e'), RES4('s', 's', 'a', 'g'), RES2('e', '\0'), 0 };
char _res_StrID_Ticket[] = { RES4('T', 'i', 'c', 'k'), RES3('e', 't', '\0'), 0 };
char _res_StrID_MsgCode[] = { RES4('M', 's', 'g', 'C'), RES4('o', 'd', 'e', '\0'), 0 };
char _res_StrID_ChargeStatus[] = { RES4('C', 'h', 'a', 'r'), RES4('g', 'e', 'S', 't'), RES4('a', 't', 'u', 's'),
	RES1('\0'), 0 };
char _res_StrID_CardRegistStatus[] = { RES4('C', 'a', 'r', 'd'), RES4('R', 'e', 'g', 'i'), RES4('s', 't', 'S', 't'),
	RES4('a', 't', 'u', 's'), RES1('\0'), 0 };
char _res_StrID_ParentServiceID[] = { RES4('P', 'a', 'r', 'e'), RES4('n', 't', 'S', 'e'), RES4('r', 'v', 'i', 'c'),
	RES4('e', 'I', 'D', '\0'), 0 };
char _res_StrID_CommonInqID[] = { RES4('C', 'o', 'm', 'm'), RES4('o', 'n', 'I', 'n'), RES4('q', 'I', 'D', '\0'), 0 };
char _res_StrID_ZipCode[] = { RES4('Z', 'i', 'p', 'C'), RES4('o', 'd', 'e', '\0'), 0 };
char _res_StrID_NewZipCode[] = { RES4('N', 'e', 'w', 'Z'), RES4('i', 'p', 'C', 'o'), RES3('d', 'e', '\0'), 0 };
char _res_StrID_Agreement_U12[] = { RES4('A', 'g', 'r', 'e'), RES4('e', 'm', 'e', 'n'), RES4('t', '_', 'U', '1'),
	RES2('2', '\0'), 0 };
char _res_StrID_GroupAuthStatus[] = { RES4('G', 'r', 'o', 'u'), RES4('p', 'A', 'u', 't'), RES4('h', 'S', 't', 'a'),
	RES4('t', 'u', 's', '\0'), 0 };
char _res_StrID_SGMessage[] = { RES4('S', 'G', 'M', 'e'), RES4('s', 's', 'a', 'g'), RES2('e', '\0'), 0 };
char _res_StrID_ItoA[] = { RES3('%', 'd', '\0'), 0 };
char _res_StrID_HttpScheme[] = { RES4('h', 't', 't', 'p'), RES2('s', '\0'), 0 };
char _res_StrID_HttpFile[] = { RES4('/', 'E', 'D', 'S'), RES4('y', 's', 't', 'e'), RES4('m', 'L', 'i', 'b'),
	RES4('/', '%', 's', '.'), RES4('l', 'i', 'b', '\0'), 0 };
char _res_StrID_HttpUserAgent[] = { RES4('P', 'S', 'a', 'c'), RES4('c', 'o', 'u', 'n'), RES4('t', 'L', 'i', 'b'),
	RES4(';', '1', '.', '1'), RES4('.', '2', ';', '%'), RES4('s', ';', '%', 's'), RES1('\0'), 0 };
char _res_StrID_HttpContentType[] = { RES4('C', 'o', 'n', 't'), RES4('e', 'n', 't', '-'), RES4('T', 'y', 'p', 'e'),
	RES1('\0'), 0 };
char _res_StrID_ContentType[] = { RES4('a', 'p', 'p', 'l'), RES4('i', 'c', 'a', 't'), RES4('i', 'o', 'n', '/'),
	RES4('x', '-', 'w', 'w'), RES4('w', '-', 'f', 'o'), RES4('r', 'm', '-', 'u'), RES4('r', 'l', 'e', 'n'),
	RES4('c', 'o', 'd', 'e'), RES2('d', '\0'), 0 };
char _res_StrID_XmlTagStart[] = { RES3('<', '?', '\0'), 0 };
char _res_StrID_XmlTag[] = { RES4('x', 'm', 'l', '\0'), 0 };
char _res_StrID_XmlTagEnd[] = { RES3('?', '>', '\0'), 0 };
char _res_StrID_XmlTagAmp[] = { RES4('a', 'm', 'p', '\0'), 0 };
char _res_StrID_XmlTagLt[] = { RES3('l', 't', '\0'), 0 };
char _res_StrID_XmlTagGt[] = { RES3('g', 't', '\0'), 0 };
char _res_StrID_XmlTagApos[] = { RES4('a', 'p', 'o', 's'), RES1('\0'), 0 };
char _res_StrID_XmlTagQuot[] = { RES4('q', 'u', 'o', 't'), RES1('\0'), 0 };
char _res_StrID_XmlTagVersion[] = { RES4('v', 'e', 'r', 's'), RES4('i', 'o', 'n', '\0'), 0 };
char _res_StrID_XmlTagEncoding[] = { RES4('e', 'n', 'c', 'o'), RES4('d', 'i', 'n', 'g'), RES1('\0'), 0 };
char _res_StrID_XmlVersion[] = { RES4('1', '.', '0', '\0'), 0 };
char _res_StrID_XmlEncoding[] = { RES4('S', 'h', 'i', 'f'), RES4('t', '_', 'J', 'I'), RES2('S', '\0'), 0 };

char *res_string[] = {
	_res_StrID_GroupID,
	_res_StrID_GroupPasswd,
	_res_StrID_ServiceID,
	_res_StrID_AuthSystemID,
	_res_StrID_AuthID,
	_res_StrID_AuthPasswd,
	_res_StrID_ServiceSettlementID,
	_res_StrID_SettlementEndTerm,
	_res_StrID_StoreID,
	_res_StrID_PaymentID,
	_res_StrID_CardNo,
	_res_StrID_CardValidYM,
	_res_StrID_AccountID,
	_res_StrID_AccountPasswd,
	_res_StrID_OrderNo,
	_res_StrID_SecurityCode,
	_res_StrID_BirthMD,
	_res_StrID_MailAddress,
	_res_StrID_MailRequestFlag,
	_res_StrID_FamilyNameKana,
	_res_StrID_GivenNameKana,
	_res_StrID_BirthYMD,
	_res_StrID_Sex,
	_res_StrID_DomainCheckFlag,
	_res_StrID_NewAuthPasswd,
	_res_StrID_NewMailAddress,
	_res_StrID_NewMailRequestFlag,
	_res_StrID_NewBirthYMD,
	_res_StrID_NewSex,
	_res_StrID_NewCardNo,
	_res_StrID_NewCardValidYM,
	_res_StrID_ECAuthID,
	_res_StrID_ECAuthPasswd,
	_res_StrID_MemberStatus,
	_res_StrID_GetGroupInfo,
	_res_StrID_GetGroup,
	_res_StrID_AuthGroup,
	_res_StrID_AuthService,
	_res_StrID_GetServiceInfo,
	_res_StrID_GetServiceSettlement,
	_res_StrID_OrderService,
	_res_StrID_CheckCard,
	_res_StrID_PurchaseService,
	_res_StrID_RegistCardInfo,
	_res_StrID_GetQuitInfo,
	_res_StrID_GetQuitService,
	_res_StrID_QuitService,
	_res_StrID_GetHistoryInfo,
	_res_StrID_GetHistory,
	_res_StrID_GetMemberAdminInfo,
	_res_StrID_GetMember,
	_res_StrID_RegistMember,
	_res_StrID_ChangeMember,
	_res_StrID_QuitMember,
	_res_StrID_GetMemberAgreement,
	_res_StrID_GetECMember,
	_res_StrID_WMPurchaseService,
	_res_StrID_StopWebMoney,
	_res_StrID_GetGroupChargeInfo,
	_res_StrID_ServerStatus,
	_res_StrID_NowDate,
	_res_StrID_ServiceIDNumber,
	_res_StrID_Service,
	_res_StrID_Name,
	_res_StrID_AuthStatus,
	_res_StrID_EndDate,
	_res_StrID_ChangeStatus,
	_res_StrID_CheckStatus,
	_res_StrID_CardSecurityFlag,
	_res_StrID_BirthMDFlag,
	_res_StrID_GetStatus,
	_res_StrID_ServiceStatus,
	_res_StrID_Message,
	_res_StrID_Agreement,
	_res_StrID_RealSalesNumber,
	_res_StrID_SalesNumber,
	_res_StrID_Sales,
	_res_StrID_SalesDate,
	_res_StrID_Price,
	_res_StrID_TaxAmount,
	_res_StrID_TaxPrice,
	_res_StrID_StartDate,
	_res_StrID_CardValidStartYM,
	_res_StrID_CardValidEndYM,
	_res_StrID_ServiceSettlementNumber,
	_res_StrID_ServiceSettlement,
	_res_StrID_SettlementKind,
	_res_StrID_Explanation,
	_res_StrID_EndTermSetup,
	_res_StrID_EndTermStartYM,
	_res_StrID_EndTermEndYM,
	_res_StrID_InitialFreeTerm,
	_res_StrID_TermValidity,
	_res_StrID_PurchaseUnit,
	_res_StrID_PaymentNumber,
	_res_StrID_Payment,
	_res_StrID_PaymentName,
	_res_StrID_OrderStatus,
	_res_StrID_PurchaseStatus,
	_res_StrID_QuitStatus,
	_res_StrID_RegistStatus,
	_res_StrID_ScratchNo,
	_res_StrID_WMSessionID,
	_res_StrID_WMErrorCode,
	_res_StrID_WMMessage,
	_res_StrID_Ticket,
	_res_StrID_MsgCode,
	_res_StrID_ChargeStatus,
	_res_StrID_CardRegistStatus,
	_res_StrID_ParentServiceID,
	_res_StrID_CommonInqID,
	_res_StrID_ZipCode,
	_res_StrID_NewZipCode,
	_res_StrID_Agreement_U12,
	_res_StrID_GroupAuthStatus,
	_res_StrID_SGMessage,
	_res_StrID_ItoA,
	_res_StrID_HttpScheme,
	_res_StrID_HttpFile,
	_res_StrID_HttpUserAgent,
	_res_StrID_HttpContentType,
	_res_StrID_ContentType,
	_res_StrID_XmlTagStart,
	_res_StrID_XmlTag,
	_res_StrID_XmlTagEnd,
	_res_StrID_XmlTagAmp,
	_res_StrID_XmlTagLt,
	_res_StrID_XmlTagGt,
	_res_StrID_XmlTagApos,
	_res_StrID_XmlTagQuot,
	_res_StrID_XmlTagVersion,
	_res_StrID_XmlTagEncoding,
	_res_StrID_XmlVersion,
	_res_StrID_XmlEncoding,
};

#define NUM_RES_STRINGS ((int)(sizeof(res_string) / sizeof(res_string[0])))

static int decrypted = 0;

static void decrypt_string(char *str)
{
	unsigned char *p = (unsigned char *)str;
	unsigned int word;
	unsigned char *bytes = (unsigned char *)&word;
	int i;

	while (1) {
		word = p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24);
		word ^= RES_KEY;
		for (i = 0; i < 4; i++) {
			*p = bytes[i];
			if (*p++ == '\0') {
				return;
			}
		}
	}
}

/* Decrypts all the strings, the first time it is called. */
void sceDecryptResources(void)
{
	int i;

	if (decrypted) {
		return;
	}
	decrypted = 1;
	for (i = 0; i < NUM_RES_STRINGS; i++) {
		decrypt_string(res_string[i]);
	}
}
