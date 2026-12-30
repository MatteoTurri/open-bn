// The natives of mailer.so, all variadic; a mail is its folder and its line in the list

// The mail folders
const FOLDER_INBOX = 0;
const FOLDER_OUTBOX = 1;
const FOLDER_DRAFT = 2;
const FOLDER_QUEUE = 3; // waiting to be sent

// States of mx_SetMsgStatus
const MSG_READ = 0;
const MSG_UNREAD = 1;
const MSG_LOCK = 2;
const MSG_UNLOCK = 3;

// Sort keys and orders
const SORT_KEY_UNSORTED = 0;
const SORT_KEY_NUMBER = 1; // the order of arrival, shown as no sort
const SORT_KEY_SIZE = 2;
const SORT_KEY_DATE = 3;
const SORT_KEY_FROM = 4;
const SORT_KEY_SUBJECT = 5;
const SORT_KEY_TO = 11;
const SORT_ASCEND = 0;
const SORT_DESCEND = 1;

// Errors of the folders and of the transfers
const ERR_NOSPACE = 28;
const ERR_NOCONN = 29;
const ERR_NODATA = 30;

// Errors of the POP3 client
const PS_SOCKET = 2;
const PS_AUTHFAIL = 3;
const PS_PROTOCOL = 4;
const PS_IOERR = 6;
const PS_LOCKBUSY = 9;

// The screens of the mailer; mailopt gets one as "hist"
enum
{
	SCREEN_LIST = 1,
	SCREEN_WRITE,
	SCREEN_READ,
	SCREEN_INFO,
	SCREEN_ADDR,
	SCREEN_ADDR_PICK,
	SCREEN_ADDR_EDIT,
	SCREEN_SET,
	SCREEN_SET_EDIT,
	SCREEN_SET_PART,
	SCREEN_SORT,
	SCREEN_SORT_EDIT,
	SCREEN_REFRESH,
};

// How the write page starts, its argument "send"
enum
{
	WRITE_NEW,
	WRITE_REPLY,
	WRITE_FORWARD,
	WRITE_ADD_ADDR,
	WRITE_REWRITE,
	WRITE_FROM_ARGS, // the to, subject and body of main
	WRITE_RETURN,
};

// Modes of the address book
const ADDR_MODE_BOOK = 0;
const ADDR_MODE_PICK = 1;

// States of a transfer
const SYNC_DONE = 0;
const SYNC_CONNECT = 1;
const SYNC_TRANSFER = 2;
const SYNC_CLOSE = 3;

// Bits of config of mx_GetInitResult
const INIT_BADPASS_RECV = 0x01; // the password cannot be decoded
const INIT_BADPASS_SMTP = 0x02;
const INIT_NOACCOUNT = 0x04;

// The select of maildlgyesno
const ANSWER_YES = 0;
const ANSWER_NO = 1;
const ANSWER_CANCEL = -1;

// Modes of the address editor
const AEDIT_CHANGE = 0;
const AEDIT_NEW = 1;
const AEDIT_OVERWRITE = 2;

// Results of "ACHK" in the address editor
const AEDIT_CHECK_OK = 0;
const AEDIT_CHECK_EMPTY = 1;
const AEDIT_CHECK_NOADDR = 2;
const AEDIT_CHECK_EXISTS = 3;

// SIG_TYPE, the signature of a new mail
const SIGNATURE_NONE = 0;
const SIGNATURE_ADDR = 1;
const SIGNATURE_NAME_ADDR = 2;
const SIGNATURE_TEXT = 3;

const LIST_LINES = 7;
enum
{
	SCROLL_NONE,
	SCROLL_DOWN,
	SCROLL_UP,
};

#pragma library "mailer"
native mlModuleCall(...); // does nothing
native mx_Init(...); // works the first time only
native mx_GetAddr2(...); // index, text[], maxlen (not applied): "name <address>"
native mx_GetAddrName(...); // index, name[], maxlen
native mx_GetAddrAddr(...); // index, addr[], maxlen
native mx_CheckAddr(...); // skip, addr[]: another entry with addr, or -1
native mx_SetAddr(...); // index (-1: a new entry), text[]; 0 even if it is not written
native mx_SetAddr2(...); // index, name[], addr[]; 1 even if it is not written
native mx_RemoveAddr(...);
native mx_CountAddr(...);
native mx_SetMsgBody(...); // text[], for the bodies read with index -1
native mx_GetMsgBodyBlock(...); // folder, index, body[], maxlen
native mx_GetMsgQBodyBlock(...); // as mx_GetMsgBodyStart
native mx_GetMsgBodyStart(...); // folder, index, body[], maxlen, quote_mark[] = "", head[] = "", tail[] = ""
native mx_SetMsgBlock(...); // as mx_SetMsgStart
native mx_SetMsgStart(...); // folder, index, to[], cc[], bcc[], subject[], body[], mode, src_folder, src_index, &error
native mx_CountMsg(...); // folder, &count, as the next
native mx_CountUnread(...);
native mx_RemoveMsgBlock(...); // folder, index, as the next
native mx_RemoveMsgStart(...);
native mx_RefreshSend(...); // line = -1: the whole queue
native mx_RefreshRecv(...);
native mx_GetPref(...); // name[], &value
native mx_GetPrefStr(...); // name[], text[], maxlen
native mx_SetPref(...); // name[], value
native mx_SetPrefStr(...); // name[], text[]
native mx_DefaultPref(...); // for the servers only
native mx_SyncRecv(...); // &count, &mail_total, &done, &total, &left; totals -1 at first; returns SYNC_*
native mx_SyncRecvError(...); // 0, ERR_NOSPACE or PS_*; PS_IOERR if stopped in a mail
native mx_SyncSend(...); // the same, with &last_no for &left
native mx_SyncSendError(...); // 0, -1, -2 if stopped, ERR_NOSPACE or PS_*
native mx_SetMsgStatus(...); // folder, index, MSG_*
native mx_SortMsgBlock(...); // as mx_SortMsgStart
native mx_SortMsgStart(...); // folder, key, order, &index
native mx_GetMsgOrder(...); // folder, &key, &order
native mx_Restart(...); // saves the preferences and restarts the check of new mail
native mx_IsReadySend(...); // 0 yes, 1 not set up, 2 a setting is missing; as the next
native mx_IsReadyRecv(...);
native mx_SendCancel(...);
native mx_RecvCancel(...);

// The text natives return 1 if it was cut, 0 if not, -1 on an error
native mx_GetMsgFrom(...); // folder, index, text[], maxlen, flags = 0
native mx_GetMsgFromAddr(...); // folder, index, text[], maxlen
native mx_GetMsgFromName(...);
native mx_GetMsgTo(...);
native mx_GetMsgToAddr(...);
native mx_GetMsgToName(...);
native mx_GetMsgCc(...);
native mx_GetMsgCcAddr(...);
native mx_GetMsgCcName(...);
native mx_GetMsgBcc(...);
native mx_GetMsgBccAddr(...);
native mx_GetMsgBccName(...);
native mx_GetMsgXMailer(...);
native mx_GetMsgSubject(...); // strip = 0: 1 takes off "Re:", 2 "Fw:" or "Fwd:"

// The date and the flags return 1, or 0 on an error
native mx_GetMsgDate(...); // format[] = "", as in strftime
native mx_GetMsgDateYMD(...);
native mx_GetMsgDateYMDHM(...);
native mx_GetMsgUnread(...); // "0" or "1", as the next
native mx_GetMsgLock(...);
native mx_GetMsgSize(...);
native mx_GetMsgReplyTo(...); // no_from = 0: From if there is no Reply-To
native mx_IsMultiPart(...);
native mx_GetFree(...); // in KB, below 0 if there is no room
native mx_GetInitResult(...); // &failed, &config: INIT_*; 0 if mx_Init did not work
native mx_GetNetworkUp(...);
native mx_CheckToCcBcc(...); // the account is in 0 To, 1 Cc, 2 neither
native mx_TrimString(...); // text[], length: ends with "..." if cut
native mx_Line2MsgNum(...); // folder, line; -1 if none
native mx_MsgNum2Line(...); // folder, msg_no; -1 if none
native mx_UpdateListStart(...); // folder, if it is not in memory yet
native mx_SyncFolder(...); // &result of a *Start native; returns 1 when it has ended
#pragma library
