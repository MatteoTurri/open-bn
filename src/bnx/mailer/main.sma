// /opt0/bn/script/mailer/main.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The mail client: opens one page at a time and runs its menus, dialogs and transfers

#include <core>
#include <bn>

#pragma dynamic 50000

#include "mailer.inc"

#include "wait.inc"

#include "tag.inc"

#include <float>

// Values of g_iDialogType
const DLG_NONE = 0;
const DLG_YESNO = 1;
const DLG_START = 3;   // with a start button
const DLG_MESSAGE = 4; // without buttons
const DLG_PROGRESS = 5;
const DLG_CANCEL = 7;  // asks whether to stop the transfer

// Values of g_iSetEditFrom
const SEDIT_FROM_MENU = 0;
const SEDIT_FROM_PART = 1; // back from the editor of an item
const SEDIT_FROM_BOOT = 2; // at the start

// Results of AskSaveDraft
const DRAFT_SAVED = 0;
const DRAFT_DROPPED = 1;
const DRAFT_STAY = 2; // the user stays on the page

// Results of ConfirmTransfer and RunTransfer
const TRANSFER_NO = 0; // not started
const TRANSFER_ENDED = 1;
const TRANSFER_CANCELLED = -1;

// Result of ConfirmAction, besides ANSWER_*
const CONFIRM_NOSPACE = -2;

// Bits of GetBootFlags
const BOOT_NOSPACE = 0x02;
const BOOT_NOTSET = 0x04; // not set up yet
const BOOT_FATAL = 0x08;  // mx_Init or the account failed
const BOOT_NGPASS = 0x10; // a password cannot be decoded

const MAX_ADDR = 999; // entries of the address book

// Sleeps until msg arrives
wait_message(msg, &a=0, &b=0, &c=0, &d=0)
{
	while(!FindMessage(msg, a, b, c, d)) {
		sleep;
	}
}

is_packed(str[])
{
	return str[0] <= 0 || str[0] > 255; // a packed string has more in a cell
}

// maxlen is in cells
copy_string(dest[], src[], maxlen)
{
	new len = strlen(src) + 1;

	if(is_packed(src)) {
		len = (len + 3) / 4; // four characters in a cell
	}
	len = min(len, maxlen);
	for(new i; i < len; i++) {
		dest[i] = src[i];
	}
}

// dest stays packed or unpacked; maxlen is in cells
append_string(dest[], src[], maxlen)
{
	new dest_len;
	new src_len;
	new i;
	new room;

	dest_len = strlen(dest);
	src_len = strlen(src);
	if(is_packed(dest)) {
		room = maxlen * 4 - dest_len - 1;
		if(is_packed(src)) {
			for(i = 0; i < src_len && i < room; i++) {
				dest{dest_len + i} = src{i};
			}
		} else {
			for(i = 0; i < src_len && i < room; i++) {
				dest{dest_len + i} = src[i];
			}
		}
		new pad = 4 - (dest_len + i) % 4; // ends the last cell with zeros
		for(new j; j < pad; j++) {
			dest{dest_len + i + j} = 0;
		}
	} else {
		room = maxlen - dest_len - 1;
		if(is_packed(src)) {
			for(i = 0; i < src_len && i < room; i++) {
				dest[dest_len + i] = src{i};
			}
		} else {
			for(i = 0; i < src_len && i < room; i++) {
				dest[dest_len + i] = src[i];
			}
		}
		dest[dest_len + i] = 0;
	}

	return;
}

#include "text.inc"

// Copies src with every from replaced by to
replace_all(dest[], src[], from[], to[], maxlen)
{
	new count; // always 0
	new from_len = strlen(from);
	new to_len = strlen(to);
	new src_pos;
	new dest_pos;

	for(;;) {
		new found = find_substring(src, from, src_pos);
		if(found < 0) { // the rest of the text
			copy_substring(dest, dest_pos, src, src_pos, -1, maxlen);
			return count;
		}
		copy_substring(dest, dest_pos, src, src_pos, found - src_pos, maxlen);
		dest_pos = dest_pos + (found - src_pos);
		append_string(dest, to, maxlen);
		dest_pos = dest_pos + to_len;
		src_pos = found + from_len;
	}

	return 0;
}

// Returns the length of the attribute, 0 without the element
get_tag_attr(tag[], id[], attr[], value[], maxlen)
{
	if(0 == tag[0] || 0 == id[0]) {
		return 0;
	}
	new node = domFindTag(domRoot(), tag, id, 0);
	if(node) {
		new len = domGetData(node, attr, value, maxlen);
		if(0 == strcmp(attr, "src") || 0 == strcmp(attr, "href")) { // made full paths
			xmlMakeFullPath(value, maxlen);
		}
		return len;
	}
	return 0;
}

// Stops at a bad escape; maxlen is in cells
DecodeUrl(src[], dest[], maxlen)
{
	new len;

	for(new i; src{i}; i++) {
		new c = src{i};
		new out;
		if(c == '+') {
			out = ' ';
		} else if(c == '%') {
			new hex[2];
			for(new j; j < 2; j++) {
				i++;
				c = src{i};
				if('0' <= c <= '9') {
					hex[j] = c - '0';
				} else if('A' <= c <= 'F') {
					hex[j] = c - 'A' + 10;
				} else if('a' <= c <= 'f') {
					hex[j] = c - 'a' + 10;
				} else {
					return; // not a hexadecimal digit
				}
			}

			out = (hex[0] << 4) + hex[1];
		} else if('a' <= c <= 'z' || 'A' <= c <= 'Z' || '0' <= c <= '9' || c == '*' || c == '-' || c == '.' || c == '@'
				|| c == '_') { // redundant as written
			out = c;
		} else {
			out = c;
		}
		if(len >= maxlen * 4 - 1) { // dest is full
			return;
		}
		dest{len} = out;
		len++;
	}
}

#include "focus.inc"

#include "mailsync.inc"

// The color of the dimmer
new Float:g_flDimRed = 0.25;
new Float:g_flDimGreen = 0.25;
new Float:g_flDimBlue = 0.25;
new Float:g_flDimAlpha = 1.0;
new g_szAddrSep[3] = {',', ' '}; // between two addresses

// The bit of a SCREEN_* in g_iScreenHist
ScreenBit(screen)
{
	return 1 << screen;
}

// The bit of an item in the "flags" argument
OptBit(id[])
{
	new index = GetItemIndex("OPT_ITEM", id);
	return 1 << index;
}

LoadImage(id[], &tex, &Float:tex_w=32.0, &Float:tex_h=32.0)
{
	new url[256];
	get_tag_attr("IMG", id, "src", url, 256);
	DecodeTexture(url, tex, tex_w, tex_h);
}

new g_iItemCount;
new g_szAnyId[1]; // empty: the first element with the tag
new g_szItemId[64];

// On an error tex and its size stay as they are
DecodeTexture(url[], &tex, &Float:tex_w, &Float:tex_h)
{
	imgDecStart(url, 256, 256, 0, 100, 0); // 256x256, 32 bits
	new status = imgDecSync();
	while(IMG_DONE != status) {
		status = imgDecSync();
		if(status == IMG_FAILED) {
			return;
		}
		sleep;
	}
	tex = imgTexID();
	imgKeepTex(tex);
	tex_w = float(imgTexOrgWidth());
	tex_h = float(imgTexOrgHeight());
}

// Gets the ids of the items under tag; returns their number
GetItemIds(tag[], ids[][])
{
	g_iItemCount = 0;
	new node = domFindTag(domRoot(), tag, g_szAnyId, 0);
	CollectItemIds(node, ids);
	return g_iItemCount;
}

// Appends the ids of the leaves without a text to ids
CollectItemIds(node, ids[][])
{
	new tag_name[16];

	domGetTagName(node, tag_name, 16); // not read
	g_szItemId[0] = 0;
	domGetData(node, "id", g_szItemId, 64);
	static text[256];
	text[0] = 0;
	domGetData(node, _, text, 256);
	if(0 == domFirstChild(node)) {
		if(0 == strlen(text)) {
			sprintf(ids[g_iItemCount++], "%s", g_szItemId);
		}
	} else {
		for(new child = domFirstChild(node); child; child = domNext(child)) {
			CollectItemIds(child, ids);
		}
	}
}

new g_iItemIndex; // set by FindItemIndex
new g_szFindId[64];

// The place of item id under tag, 0 without it
GetItemIndex(tag[], id[])
{
	g_iItemCount = 0;
	g_iItemIndex = 0;
	new node = domFindTag(domRoot(), tag, g_szAnyId, 0);
	FindItemIndex(node, id);
	return g_iItemIndex;
}

// Sets g_iItemIndex to the place of id among those leaves
FindItemIndex(node, id[])
{
	new tag_name[16];

	domGetTagName(node, tag_name, 16); // not read
	g_szFindId[0] = 0;
	domGetData(node, "id", g_szFindId, 64);
	static text[256];
	text[0] = 0;
	domGetData(node, _, text, 256);
	if(0 == domFirstChild(node)) {
		if(0 == strlen(text)) {
			if(!strcmp(g_szFindId, id)) {
				g_iItemIndex = g_iItemCount;
			}
			g_iItemCount++;
		}
	} else {
		for(new child = domFirstChild(node); child; child = domNext(child)) {
			FindItemIndex(child, id);
		}
	}
}

#include "mailline.inc"

// The textures that the pages share, with their sizes in pixels
public g_txBg; // behind every page
public Float:g_BgWidth;
public Float:g_BgHeight;
public g_txArrow; // the folder arrows
public Float:g_ArrowWidth;
public Float:g_ArrowHeight;
public g_txArrowGlow; // over the arrow pressed
public Float:g_ArrowGlowWidth;
public Float:g_ArrowGlowHeight;
public g_txListFg; // the cursor of the list
public Float:g_ListFgWidth;
public Float:g_ListFgHeight;
public g_txListBg; // a line of the list
public Float:g_ListBgWidth;
public Float:g_ListBgHeight;
public g_txAddrGrid; // the IMG "addr_back"
public Float:g_AddrGridWidth;
public Float:g_AddrGridHeight;
public g_txAddrEdit; // the IMG "addr_focus"
public Float:g_AddrEditWidth;
public Float:g_AddrEditHeight;
public g_txAddrEditGrid; // the IMG "aedit_back"
public Float:g_AddrEdGridWidth;
public Float:g_AddrEdGridHeight;
public g_txAddrTop; // the IMG "addr_top"
public Float:g_AddrTopWidth;
public Float:g_AddrTopHeight;
public g_txBgOpt; // the option menu
public Float:g_BgOptWidth;
public Float:g_BgOptHeight;
public g_txSeparate; // the separator of the option menu
public Float:g_SeparateWidth;
public Float:g_SeparateHeight;
public g_txBgGbl; // the global menu
public Float:g_BgGblWidth;
public Float:g_BgGblHeight;
public g_txFromBack; // behind the sender
public Float:g_FromBackWidth;
public Float:g_FromBackHeight;
public g_txToBack; // behind the recipient
public Float:g_ToBackWidth;
public Float:g_ToBackHeight;
public g_txTitleBack; // behind the subject
public Float:g_TitleBackWidth;
public Float:g_TitleBackHeight;
public g_txDateBack; // behind the date
public Float:g_DateBackWidth;
public Float:g_DateBackHeight;

// The icons of a mail
public g_txA01; // unread
public g_txA03; // unread, partial
public g_txA05; // unread, locked
public g_txA07; // unread, locked, partial
public g_txA09; // read
public g_txA11; // read, partial
public g_txA13; // read, locked
public g_txA15; // read, locked, partial
public Float:g_AWidth; // size of each icon
public Float:g_AHeight;

// The icons of the folders
public g_txBoxInbox;
public Float:g_BoxInboxWidth;
public Float:g_BoxInboxHeight;
public g_txBoxOutbox;
public Float:g_BoxOutboxWidth;
public Float:g_BoxOutboxHeight;
public g_txBoxDraft;
public Float:g_BoxDraftWidth;
public Float:g_BoxDraftHeight;
public g_txBoxQueue;
public Float:g_BoxQueueWidth;
public Float:g_BoxQueueHeight;
public g_OptAddr; // the option menu can add an address
public g_OptLock; // and lock a mail
public g_OptDele; // the selected mail is not locked
public s_bSecondFlg; // not read
public g_blink; // not used
new g_objFocus;
new g_objPage; // the page shown
new g_objOpt;
new g_bOptShown;
new g_iOptMenu; // the item chosen
new g_objGbl;
new g_bGblShown;
new g_iGblMenu; // the item it opens on
new g_objList;
new g_bListShown;
new g_iFolder; // FOLDER_*
new g_iLine; // the mail selected is g_iLine + g_iTop
new g_iTop;
new g_iInboxMsgNo; // the mail selected, kept over a refresh
new g_iInboxLine;
new g_iInboxTop;
new g_iOutboxMsgNo; // as g_iInboxMsgNo
new g_iOutboxLine;
new g_iOutboxTop;
new g_iDraftLine;
new g_iDraftTop;
new g_iQueueMsgNo; // as g_iInboxMsgNo
new g_iQueueLine;
new g_iQueueTop;
new g_objRead;
new g_bReadShown;
new g_objWrite;
new g_bWriteShown;
new g_iWriteItem; // kept while the address book is open
new g_iWriteMode; // WRITE_*
new g_bWriteEdited; // the mail was changed
new g_szTo[246]; // the mail being written
new g_szSubject[246];
new g_szBody[32768];
new g_objAddr;
new g_bAddrShown;
new g_iAddrLine;
new g_iAddrTop;
new g_iAddrMode; // ADDR_MODE_*
new g_objAddrEdit;
new g_bAddrEditShown;
new g_iAddrEditMode; // AEDIT_*
new g_objSet;
new g_bSetShown;
new g_iSetMenu; // the setting chosen
new g_objSetEdit;
new g_bSetEditShown;
new g_iSetEditFrom; // SEDIT_FROM_*
new g_iSetEditItem; // the item chosen in it
new g_objPart;
new g_bPartShown;
new g_iPartSelect; // its new value
new g_objInterval;
new g_bIntervalShown;
new g_szPartArgs[64]; // to open the editor again
new g_objSort;
new g_bSortShown;
new g_iSortMenu; // the folder chosen
new g_objSortEdit;
new g_bSortEditShown;
new g_iSortError; // what the sort returned
new g_bSortApply; // closed with circle
new g_objRefresh;
new g_bRefreshShown;
new g_bTransferred; // mails were sent or received
new g_objInfo;
new g_bInfoShown;
new g_objBg;
new g_objDimmer;
new g_objDialog;
new g_iDialogType; // DLG_*

// Drops the other messages until msg
WaitRecvMessage(msg, &a, &b=0, &c=0)
{
	for(new recv_msg;;) {
		while(RecvMessage(recv_msg, a, b, c)) {
			if(recv_msg == msg) {
				return;
			}
		}
		sleep;
	}
}

WaitRecvMessageStr(msg, text[], maxlen)
{
	for(new recv_msg;;) {
		while(RecvMessageStr(recv_msg, text, maxlen)) {
			if(recv_msg == msg) {
				return;
			}
		}
		sleep;
	}
}

// Fades it out in fade_time ms, then destroys it
CloseDialog(dialog, fade_time)
{
	SendMessage(dialog, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
	SendMessage(dialog, TAG("FADE"), TAG("OUT"), float(fade_time), 0, 0);
	wait_ms(fade_time);
	Destroy(dialog);
	g_iDialogType = DLG_NONE;
	sleep;
}

// msg_id is the TEXT element of the question
OpenYesNoDialog(msg_id[], focus, select, fade_time, type)
{
	CreateDimmer();
	new text[128];
	new msg[128];
	new yes[8];
	new no[8];
	new args[256];
	get_tag_attr("TEXT", msg_id, "value", text, 128);

	// A "\n" in the page breaks the line
	replace_all(msg, text, "\\n", "\n", 128);
	get_tag_attr("TEXT", "msgmailer_common_yes", "value", yes, 8);
	get_tag_attr("TEXT", "msgmailer_common_no", "value", no, 8);
	sprintf(args, "msg=%s;yes=%s;no=%s;", msg, yes, no);
	new dialog = CreateNull(g_objDimmer);
	AttachScript(dialog, _, "maildlgyesno", args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", focus);
	SetPubVar(dialog, "select", select);
	SetPubVar(dialog, "dlg_active", 1);
	SetPos(dialog, 320.0, 224.0, 0.0, 0);
	wait_message(TAG("DGWT")); // the dialog is ready
	g_objDialog = dialog;
	g_iDialogType = type;
	SendMessage(dialog, TAG("FOCS"), TAG("IN"), 0, 0, 0);
	SendMessage(dialog, TAG("FADE"), TAG("IN"), float(fade_time), 0, 0);
	wait_ms(fade_time);
	return dialog;
}

OpenStartDialog(msg_id[], focus, fade_time, type)
{
	CreateDimmer();
	new text[128];
	new msg[128];
	new ok[8];
	new args[256];
	get_tag_attr("TEXT", msg_id, "value", text, 128);

	// A "\n" in the page breaks the line
	replace_all(msg, text, "\\n", "\n", 128);
	get_tag_attr("TEXT", "msgmailer_common_start", "value", ok, 8);
	sprintf(args, "msg=%s;ok=%s;", msg, ok);
	new dialog = CreateNull(g_objDimmer);
	AttachScript(dialog, _, "maildlgokstart", args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", focus);
	SetPubVar(dialog, "dlg_active", 1);
	SetPos(dialog, 320.0, 224.0, 0.0, 0);
	wait_message(TAG("DGWT")); // the dialog is ready
	g_objDialog = dialog;
	g_iDialogType = type;
	SendMessage(dialog, TAG("FOCS"), TAG("IN"), 0, 0, 0);
	SendMessage(dialog, TAG("FADE"), TAG("IN"), float(fade_time), 0, 0);
	wait_ms(fade_time);
	return dialog;
}

OpenMessageDialog(msg_id[], focus, fade_time, type)
{
	CreateDimmer();
	new text[128];
	new msg[128];
	new args[256];
	get_tag_attr("TEXT", msg_id, "value", text, 128);

	// A "\n" in the page breaks the line
	replace_all(msg, text, "\\n", "\n", 128);
	sprintf(args, "msg=%s;", msg);
	new dialog = CreateNull(g_objDimmer);
	AttachScript(dialog, _, "maildlgnobtn", args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", focus);
	SetPubVar(dialog, "dlg_active", 1);
	SetPos(dialog, 320.0, 224.0, 0.0, 0);
	wait_message(TAG("DGWT")); // the dialog is ready
	g_objDialog = dialog;
	g_iDialogType = type;
	SendMessage(dialog, TAG("FADE"), TAG("IN"), float(fade_time), 0, 0);
	SendMessage(dialog, TAG("FOCS"), TAG("IN"), 0, 0, 0);
	wait_ms(fade_time);
	return dialog;
}

// number takes the place of marker ("%ERRNO", "%MAILNO")
OpenNumberDialog(msg_id[], focus, number, marker[], fade_time, type)
{
	CreateDimmer();
	new text[128];
	new msg_fmt[128];
	new msg[128];
	new fmt[128];
	new args[256];
	get_tag_attr("TEXT", msg_id, "value", text, 128);
	replace_all(msg_fmt, text, "\\n", "\n", 128);

	// The number in the text
	replace_all(fmt, msg_fmt, marker, "%d", 128);
	sprintf(msg, fmt, number);
	sprintf(args, "msg=%s;", msg);
	new dialog = CreateNull(g_objDimmer);
	AttachScript(dialog, _, "maildlgnobtn", args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", focus);
	SetPubVar(dialog, "dlg_active", 1);
	SetPos(dialog, 320.0, 224.0, 0.0, 0);
	wait_message(TAG("DGWT"));
	g_objDialog = dialog;
	g_iDialogType = type;
	SendMessage(dialog, TAG("FADE"), TAG("IN"), float(fade_time), 0, 0);
	SendMessage(dialog, TAG("FOCS"), TAG("IN"), 0, 0, 0);
	wait_ms(fade_time);
	return dialog;
}

// The mails received, and those over the size limit
OpenSizeOverDialog(focus, count, over_count, fade_time, type)
{
	CreateDimmer();
	new text[128];
	new msg_fmt[128];
	new fmt1[128];
	new fmt[128];
	new msg[128];
	new args[128];
	get_tag_attr("TEXT", "msgmailer_dlg_recv_done_with_sizeover", "value", text, 128);
	replace_all(msg_fmt, text, "\\n", "\n", 128);

	// The two numbers in the text
	replace_all(fmt1, msg_fmt, "%MAILNO", "%d", 128);
	replace_all(fmt, fmt1, "%BIGMAILNO", "%d", 128);
	sprintf(msg, fmt, count, over_count);
	sprintf(args, "msg=%s;", msg);
	new dialog = CreateNull(g_objDimmer);
	AttachScript(dialog, _, "maildlgnobtn", args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", focus);
	SetPubVar(dialog, "dlg_active", 1);
	SetPos(dialog, 320.0, 224.0, 0.0, 0);
	wait_message(TAG("DGWT"));
	g_objDialog = dialog;
	g_iDialogType = type;
	SendMessage(dialog, TAG("FADE"), TAG("IN"), float(fade_time), 0, 0);
	SendMessage(dialog, TAG("FOCS"), TAG("IN"), 0, 0, 0);
	wait_ms(fade_time);
	return dialog;
}

// While a transfer stops: no focus, no pad help
OpenBusyDialog(msg_id[], focus, fade_time, type)
{
	CreateDimmer();
	new text[128];
	new msg[128];
	new args[256];
	get_tag_attr("TEXT", msg_id, "value", text, 128);
	replace_all(msg, text, "\\n", "\n", 128);
	sprintf(args, "msg=%s;", msg);
	new dialog = CreateNull(g_objDimmer);
	AttachScript(dialog, _, "maildlgnobtn", args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", focus);
	SetPubVar(dialog, "dlg_active", 1);
	SetPos(dialog, 320.0, 224.0, 0.0, 0);
	wait_message(TAG("DGWT"));
	g_objDialog = dialog;
	g_iDialogType = type;
	SendMessage(dialog, TAG("FADE"), TAG("IN2"), float(fade_time), 0, 0);
	SendMessage(dialog, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
	SetSystemParam(SYS_PADHELP, 0);
	wait_ms(fade_time);
	return dialog;
}

OpenProgressDialog(msg_id[], focus, fade_time, type)
{
	CreateDimmer();
	new text[128];
	new msg[128];
	new cancel[8];
	new args[256];
	get_tag_attr("TEXT", msg_id, "value", text, 128);
	replace_all(msg, text, "\\n", "\n", 128);
	get_tag_attr("TEXT", "msgmailer_common_cancel", "value", cancel, 8);
	sprintf(args, "msg=%s;cancel=%s;percent=%s;", msg, cancel, "%"); // a lone "%" prints nothing: no percentage
	new dialog = CreateNull(g_objDimmer);
	AttachScript(dialog, _, "mailprogresswindow", args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", focus);
	SetPubVar(dialog, "dlg_active", 1);
	SetPos(dialog, 320.0, 224.0, 0.0, 0);
	wait_message(TAG("DGWT"));
	g_objDialog = dialog;
	g_iDialogType = type;
	SendMessage(dialog, TAG("FADE"), TAG("IN"), float(fade_time), 0, 0);
	SendMessage(dialog, TAG("FOCS"), TAG("IN"), 0, 0, 0);
	wait_ms(fade_time);
	return dialog;
}

// Blurs and darkens the page behind the dialogs
CreateDimmer()
{
	if(!IsValidObject(g_objDimmer)) {
		g_objDimmer = CreateDefocus(Disp2D(0));
		SetOptionI(g_objDimmer, TAG("LEVL"), 3);
		SetOptionI(g_objDimmer, TAG("ZSRT"), ZSORT_OVERLAY);
		AnimColor(g_objDimmer, g_flDimRed, g_flDimGreen, g_flDimBlue, g_flDimAlpha, float(400), 0.0, ANIM_FUNC_LINEAR);
	}
}

FadeOutDimmer()
{
	if(IsValidObject(g_objDimmer)) {
		AnimColor(g_objDimmer, 0.35, 0.35, 0.35, 0.0, float(400), 0.0, ANIM_FUNC_LINEAR);
	}
}

UpdateProgress(state, done, total, dialog)
{
	new percent;

	if(state == SYNC_CONNECT) {
		percent = 10;
	} else if(state == SYNC_TRANSFER) {
		percent = floatround(80 * (float(done) / float(total)), 0) + 10; // 10 to 90, by the bytes
	} else if(state == SYNC_CLOSE) {
		percent = 90;
	}
	if(percent > 0) { // SYNC_DONE leaves the bar as it is
		SetPubVar(dialog, "progress", percent);
	}
}

// Sends a mail of the queue, or all for -1; returns 0 if cancelled
RunSend(&count, &mail_total, dialog, focus, queue_line, &new_no=-1)
{
	SystemCommand(SYSCMD_BUSY, 1);
	new completed = 1;
	new can_cancel = 1;
	new state;
	new done;
	new total;
	mx_RefreshSend(queue_line);
	do {
		state = mx_SyncSend(count, mail_total, done, total, new_no);
		UpdateProgress(state, done, total, dialog);
		if(state == SYNC_CLOSE && can_cancel) { // too late to cancel
			SendMessage(dialog, TAG("FOCS"), TAG("DIM"), 0, 0, 0);
			can_cancel = 0;
		} else if(!GetPubVar(dialog, "dlg_cancel")) { // cancel was pressed
			if(mx_SendCancel()) { // 0 if it is over
				sndSePlay(SE_DECIDE);
				CloseDialog(dialog, 50);
				new busy = OpenBusyDialog("msgmailer_dlg_send_cancel_prog", focus, 50, DLG_PROGRESS);

				// Wait for the end of the transfer
				do {
					sleep;
				} while(mx_SyncSend(count, mail_total, done, total, new_no));
				completed = 0;
				dialog = busy;
				break;
			}
		}

		sleep;
	} while(state);

	SendMessage(dialog, TAG("FOCS"), TAG("DIM"), 0, 0, 0); // the button is disabled
	if(completed) {
		SetPubVar(dialog, "progress", 100);
	}
	SetPubVar(dialog, "dlg_active", 0);
	SystemCommand(SYSCMD_BUSY, 0);
	return completed;
}

// As RunSend; over_count is the mails over the size limit
RunRecv(&count, &mail_total, dialog, focus, &over_count)
{
	SystemCommand(SYSCMD_BUSY, 1);
	new completed = 1;
	new can_cancel = 1;
	new state;
	new done;
	new total;
	mx_RefreshRecv();
	do {
		state = mx_SyncRecv(count, mail_total, done, total, over_count);
		UpdateProgress(state, done, total, dialog);
		if(state == SYNC_CLOSE && can_cancel) { // too late to cancel
			SendMessage(dialog, TAG("FOCS"), TAG("DIM"), 0, 0, 0);
			can_cancel = 0;
		} else if(!GetPubVar(dialog, "dlg_cancel")) { // cancel was pressed
			if(mx_RecvCancel()) { // 0 if it is over
				sndSePlay(SE_DECIDE);
				CloseDialog(dialog, 50);
				new busy = OpenBusyDialog("msgmailer_dlg_recv_cancel_prog", focus, 50, DLG_PROGRESS);

				// Wait for the end of the transfer
				do {
					sleep;
				} while(mx_SyncRecv(count, mail_total, done, total, over_count));
				completed = 0;
				dialog = busy;
				break;
			}
		}

		sleep;
	} while(state);
	if(completed) {
		SetPubVar(dialog, "progress", 100);
	}
	SetPubVar(dialog, "dlg_active", 0);
	SystemCommand(SYSCMD_BUSY, 0);
	return completed;
}

// On yes sends action to page and shows done_msg_id
ConfirmAction(action, msg_id[], done_msg_id[], select, focus, page)
{
	if(page != Self()) { // take the pad from the page
		SetPubVar(page, "g_active", 0);
		SendMessage(page, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(page, TAG("BLNK"), TAG("OUT"), 0, 0, 0);
	}

	OpenYesNoDialog(msg_id, focus, select, 400, DLG_YESNO);
	new result;
	new running = 1;
	while(running) {
		if(!GetPubVar(g_objDialog, "dlg_active")) { // the dialog was answered
			if(g_iDialogType == DLG_YESNO) {
				if(ANSWER_YES == GetPubVar(g_objDialog, "select")) {
					CloseDialog(g_objDialog, 50);
					SetSystemParam(SYS_PADHELP, 0);
					SendMessage(page, TAG("ACT"), action, 0, 0, 0);
					wait_message(TAG("ACWT"));
					if(action == TAG("DELE") && GetPubVar(page, "g_space") == ERR_NOSPACE) { // the disk is full
						OpenMessageDialog("msgmailer_dlg_delete_nospace", focus, 50, DLG_MESSAGE);
						result = CONFIRM_NOSPACE;
					} else {
						OpenMessageDialog(done_msg_id, focus, 50, DLG_MESSAGE);
						result = ANSWER_YES;
					}
				} else if(GetPubVar(g_objDialog, "select") == ANSWER_CANCEL) { // the cross button
					FadeOutDimmer();
					CloseDialog(g_objDialog, 400);
					result = ANSWER_CANCEL;
					running = 0;
				} else { // no
					FadeOutDimmer();
					CloseDialog(g_objDialog, 400);
					result = ANSWER_NO;
					running = 0;
				}
			} else if(g_iDialogType == DLG_MESSAGE) {
				FadeOutDimmer();
				CloseDialog(g_objDialog, 400);
				running = 0;
			}
		}

		sleep;
	}

	Destroy(g_objDimmer);
	if(page != Self()) { // and give it back
		SendMessage(page, TAG("BLNK"), TAG("IN"), 0, 0, 0);
		SendMessage(page, TAG("FOCS"), TAG("IN"), 0, 0, 0);
	}
	sleep;
	return result;
}

// Does not give the pad back to the page
AskYesNo(msg_id[], select, focus, page)
{
	if(page != Self()) {
		SetPubVar(page, "g_active", 0);
		SendMessage(page, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(page, TAG("BLNK"), TAG("OUT"), 0, 0, 0);
	}

	OpenYesNoDialog(msg_id, focus, select, 400, DLG_YESNO);
	new answer;
	new running = 1;

	// Wait for the answer
	while(running) {
		if(!GetPubVar(g_objDialog, "dlg_active")) {
			if(g_iDialogType == DLG_YESNO) {
				answer = GetPubVar(g_objDialog, "select");
				FadeOutDimmer();
				CloseDialog(g_objDialog, 400);
				running = 0;
			}
		}
		sleep;
	}

	Destroy(g_objDimmer);
	sleep;
	return answer;
}

// Two questions: leave the mail, then save it as a draft
AskSaveDraft(select, focus, page, &error, &index)
{
	if(page != Self()) {
		SetPubVar(page, "g_active", 0);
		SendMessage(page, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(page, TAG("BLNK"), TAG("OUT"), 0, 0, 0);
	}

	OpenYesNoDialog("msgmailer_dlg_write_draft_1", focus, select, 400, DLG_YESNO);
	new result;
	new first = 1; // the first question
	new running = 1;
	while(running) {
		if(!GetPubVar(g_objDialog, "dlg_active")) {
			if(g_iDialogType == DLG_YESNO) {
				if(ANSWER_YES == GetPubVar(g_objDialog, "select")) {
					CloseDialog(g_objDialog, 50);
					if(first) {
						select = ANSWER_YES;
						OpenYesNoDialog("msgmailer_dlg_write_draft_2", focus, select, 50, DLG_YESNO);
						first = 0;
					} else {
						new save_error;
						if(page == g_objWrite) {
							SendMessage(page, TAG("ACT"), TAG("DRFT"), 0, 0, 0);
							WaitRecvMessage(TAG("ACWT"), index, save_error);
						} else { // from the address book
							// NOTE: bug: a new mail deletes the selected draft too
							if(g_iFolder == FOLDER_DRAFT) {
								remove_message(g_iFolder, g_iLine + g_iTop);
							}
							index = save_message(FOLDER_DRAFT, -1, g_szTo, "", "", g_szSubject, g_szBody, g_iWriteMode,
									g_iFolder, g_iLine + g_iTop, save_error);
						}

						if(save_error == ERR_NOSPACE) {
							OpenMessageDialog("msgmailer_dlg_write_nospace", focus, 50, DLG_MESSAGE);
							error = ERR_NOSPACE;
						} else {
							OpenMessageDialog("msgmailer_dlg_write_draft_save_ok", focus, 50, DLG_MESSAGE);
						}
						result = DRAFT_SAVED;
					}
				} else if(GetPubVar(g_objDialog, "select") == ANSWER_CANCEL) { // back to the page
					FadeOutDimmer();
					CloseDialog(g_objDialog, 400);
					result = DRAFT_STAY;
					running = 0;
				} else {
					FadeOutDimmer();
					CloseDialog(g_objDialog, 400);
					if(first) { // no to leaving
						result = DRAFT_STAY;
						running = 0;
					} else { // no to the draft
						result = DRAFT_DROPPED;
						running = 0;
					}
				}
			} else if(g_iDialogType == DLG_MESSAGE) {
				FadeOutDimmer();
				CloseDialog(g_objDialog, 400);
				running = 0;
			}
		}

		sleep;
	}

	Destroy(g_objDimmer);
	sleep;
	return result;
}

// Always returns 1
ShowMessage(msg_id[], focus, page)
{
	if(page != Self()) {
		SetPubVar(page, "g_active", 0);
		SendMessage(page, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(page, TAG("BLNK"), TAG("OUT"), 0, 0, 0);
	}

	OpenMessageDialog(msg_id, focus, 400, DLG_MESSAGE);
	new running = 1;

	// Wait until it is closed
	while(running) {
		if(!GetPubVar(g_objDialog, "dlg_active")) {
			if(g_iDialogType == DLG_MESSAGE) {
				FadeOutDimmer();
				CloseDialog(g_objDialog, 400);
				running = 0;
			}
		}
		sleep;
	}

	Destroy(g_objDimmer);
	if(page != Self()) {
		SendMessage(page, TAG("BLNK"), TAG("IN"), 0, 0, 0);
		SendMessage(page, TAG("FOCS"), TAG("IN"), 0, 0, 0);
	}
	sleep;
	return 1;
}

// Returns 1 for the button, 0 for the cross
AskStart(msg_id[], focus, page)
{
	if(page != Self()) {
		SetPubVar(page, "g_active", 0);
		SendMessage(page, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(page, TAG("BLNK"), TAG("OUT"), 0, 0, 0);
	}

	OpenStartDialog(msg_id, focus, 400, DLG_START);
	new answer;
	new running = 1;

	// Wait for the answer
	while(running) {
		if(!GetPubVar(g_objDialog, "dlg_active")) {
			if(g_iDialogType == DLG_START) {
				FadeOutDimmer();
				answer = GetPubVar(g_objDialog, "select");
				CloseDialog(g_objDialog, 400);
				running = 0;
			}
		}
		sleep;
	}

	Destroy(g_objDimmer);
	if(page != Self()) {
		SendMessage(page, TAG("BLNK"), TAG("IN"), 0, 0, 0);
		SendMessage(page, TAG("FOCS"), TAG("IN"), 0, 0, 0);
	}
	sleep;
	return answer;
}

AskQuit(select, focus, page)
{
	if(page != Self()) {
		SetPubVar(page, "g_active", 0);
		SendMessage(page, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(page, TAG("BLNK"), TAG("OUT"), 0, 0, 0);
	}

	OpenYesNoDialog("msgmailer_dlg_quit", focus, select, 400, DLG_YESNO);
	new quit;
	new running = 1;

	// Wait for the answer
	while(running) {
		if(!GetPubVar(g_objDialog, "dlg_active")) {
			if(g_iDialogType == DLG_YESNO) {
				if(ANSWER_YES != GetPubVar(g_objDialog, "select")) {
					quit = 0;
				} else {
					quit = 1;
				}
				FadeOutDimmer();
				CloseDialog(g_objDialog, 400);
				running = 0;
			}
		}
		sleep;
	}

	Destroy(g_objDimmer);
	sleep;
	return quit;
}

AskAddAddress(select, focus, page)
{
	if(page != Self()) {
		SetPubVar(page, "g_active", 0);
		SendMessage(page, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(page, TAG("BLNK"), TAG("OUT"), 0, 0, 0);
	}

	OpenYesNoDialog("msgmailer_dlg_addredit_add", focus, select, 400, DLG_YESNO);
	new added;
	new running = 1;
	new check = 1; // the first question
	while(running) {
		if(!GetPubVar(g_objDialog, "dlg_active")) {
			if(g_iDialogType == DLG_YESNO) {
				if(ANSWER_YES != GetPubVar(g_objDialog, "select")) {
					FadeOutDimmer();
					CloseDialog(g_objDialog, 400);
					added = 0;
					running = 0;
				} else {
					CloseDialog(g_objDialog, 50);
					if(check) {
						new found;
						new too_long;
						SendMessage(page, TAG("ACT"), TAG("ACHK"), 0, 0, 0); // is it in the book already
						WaitRecvMessage(TAG("ACWT"), found, too_long);
						if(mx_CountAddr() >= MAX_ADDR) { // the book is full
							OpenMessageDialog("msgmailer_dlg_addredit_add_full", focus, 50, DLG_MESSAGE);
						} else if(too_long) {
							OpenMessageDialog("msgmailer_dlg_addredit_add_toolong", focus, 50, DLG_MESSAGE);
						} else if(found >= 0) { // it is there: asks to replace it
							OpenYesNoDialog("msgmailer_dlg_addredit_add_exist", focus, ANSWER_NO, 50, DLG_YESNO);
							check = 0;
						} else {
							OpenMessageDialog("msgmailer_dlg_addredit_add_ok", focus, 50, DLG_MESSAGE);
							SendMessage(page, TAG("ACT"), TAG("ADDR"), 0, 0, 0);
							wait_message(TAG("ACWT"));
							added = 1;
						}
					} else { // yes to replacing
						OpenMessageDialog("msgmailer_dlg_addredit_add_ok", focus, 50, DLG_MESSAGE);
						SendMessage(page, TAG("ACT"), TAG("AEXT"), 0, 0, 0);
						wait_message(TAG("ACWT"));
						added = 1;
					}
				}
			} else if(g_iDialogType == DLG_MESSAGE) {
				FadeOutDimmer();
				CloseDialog(g_objDialog, 400);
				running = 0;
			}
		}

		sleep;
	}

	Destroy(g_objDimmer);
	if(page != Self()) {
		SendMessage(page, TAG("BLNK"), TAG("IN"), 0, 0, 0);
		SendMessage(page, TAG("FOCS"), TAG("IN"), 0, 0, 0);
	}
	sleep;
	return added;
}

// Asks, then sends the mail of page or receives, and shows the result
ConfirmTransfer(action, ask_msg[], prog_msg[], ok_msg[], cancel_msg[], cancel_ok_msg[], select, focus, page, &error,
		&index, &count=0)
{
	if(page != Self()) {
		SetPubVar(page, "g_active", 0);
		SendMessage(page, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(page, TAG("BLNK"), TAG("OUT"), 0, 0, 0);
	}

	new mail_total = -1;
	new result;
	new start = 1; // a transfer has to start
	new completed;
	new queue_line = -1; // the mail to send
	new new_no = -1;
	new over_count;
	new running = 1;
	OpenYesNoDialog(ask_msg, focus, select, 400, DLG_YESNO);
	while(running) {
		if(g_iDialogType == DLG_PROGRESS && start) {
			if(action == TAG("SEND")) {
				completed = RunSend(count, mail_total, g_objDialog, focus, queue_line, new_no);
			} else if(action == TAG("RECV")) {
				completed = RunRecv(count, mail_total, g_objDialog, focus, over_count);
			}
			start = 0;
		}

		// An answer, or the end of the transfer
		if(!GetPubVar(g_objDialog, "dlg_active")) {
			if(g_iDialogType == DLG_YESNO) {
				if(ANSWER_YES != GetPubVar(g_objDialog, "select")) {
					FadeOutDimmer();
					CloseDialog(g_objDialog, 400);
					result = TRANSFER_NO;
					running = 0;
				} else {
					CloseDialog(g_objDialog, 50);
					new save_error;
					SendMessage(page, TAG("ACT"), TAG("SEND"), 0, 0, 0); // which mail to send
					WaitRecvMessage(TAG("ACWT"), index, save_error);
					if(action == TAG("SEND") && 0 != mx_IsReadySend()) { // not set up
						OpenMessageDialog("msgmailer_dlg_send_nodata", focus, 50, DLG_MESSAGE);
						error = ERR_NODATA;
						result = TRANSFER_ENDED;
					} else if(action == TAG("RECV") && 0 != mx_IsReadyRecv()) {
						OpenMessageDialog("msgmailer_dlg_recv_nodata", focus, 50, DLG_MESSAGE);
						error = ERR_NODATA;
						result = TRANSFER_ENDED;
					} else if(!mx_GetNetworkUp()) {
						OpenMessageDialog("msgmailer_dlg_network_noconn", focus, 50, DLG_MESSAGE);
						error = ERR_NOCONN;
						result = TRANSFER_ENDED;
					} else if(save_error == ERR_NOSPACE) {
						OpenMessageDialog("msgmailer_dlg_send_nospace", focus, 50, DLG_MESSAGE);
						error = ERR_NOSPACE;
						result = TRANSFER_ENDED;
					} else {
						OpenProgressDialog(prog_msg, focus, 50, DLG_PROGRESS);
						queue_line = index;
						start = 1;
					}
				}
			} else if(g_iDialogType == DLG_PROGRESS) {
				if(!completed) {
					CloseDialog(g_objDialog, 50);
					OpenYesNoDialog(cancel_msg, focus, select, 50, DLG_CANCEL);
					SetPubVar(g_objDialog, "dlg_active", 1);
				} else {
					wait_ms(200); // the full bar stays for a moment
					CloseDialog(g_objDialog, 50);
					if(action == TAG("SEND")) {
						error = mx_SyncSendError();
						if(0 == error) {
							if(new_no < 0) {
								new_no = 0;
							}
							index = mx_MsgNum2Line(FOLDER_OUTBOX, new_no); // the mail in the outbox
							OpenMessageDialog(ok_msg, focus, 50, DLG_MESSAGE);
						} else if(error == ERR_NOSPACE) {
							OpenMessageDialog("msgmailer_dlg_send_nospace", focus, 50, DLG_MESSAGE);
						} else {
							if(new_no < 0) {
								new_no = 0;
							}
							index = mx_MsgNum2Line(FOLDER_QUEUE, new_no);
							OpenNumberDialog("msgmailer_dlg_send_err", focus, -54099, "%ERRNO", 50, DLG_MESSAGE);
						}
					} else if(action == TAG("RECV")) {
						error = mx_SyncRecvError();
						if(0 == error) {
							SystemCommand(SYSCMD_CLEAR_BIFF); // clears the notice of new mail
							OpenMessageDialog(ok_msg, focus, 50, DLG_MESSAGE);
						} else if(error == ERR_NOSPACE) {
							OpenMessageDialog("msgmailer_dlg_recv_nospace", focus, 50, DLG_MESSAGE);
						} else if(error == PS_SOCKET) {
							OpenNumberDialog("msgmailer_dlg_recv_err", focus, -54501, "%ERRNO", 50, DLG_MESSAGE);
						} else if(error == PS_AUTHFAIL) {
							OpenNumberDialog("msgmailer_dlg_recv_err", focus, -54502, "%ERRNO", 50, DLG_MESSAGE);
						} else if(error == PS_PROTOCOL) {
							OpenNumberDialog("msgmailer_dlg_recv_err", focus, -54503, "%ERRNO", 50, DLG_MESSAGE);
						} else if(error == PS_IOERR) {
							OpenNumberDialog("msgmailer_dlg_recv_err", focus, -54504, "%ERRNO", 50, DLG_MESSAGE);
						} else if(error == PS_LOCKBUSY) {
							OpenNumberDialog("msgmailer_dlg_recv_err", focus, -54505, "%ERRNO", 50, DLG_MESSAGE);
						} else {
							OpenNumberDialog("msgmailer_dlg_recv_err", focus, -54599, "%ERRNO", 50, DLG_MESSAGE);
						}
					}

					result = TRANSFER_ENDED;
				}
			} else if(g_iDialogType == DLG_MESSAGE) {
				FadeOutDimmer();
				CloseDialog(g_objDialog, 400);
				running = 0;
			} else if(g_iDialogType == DLG_CANCEL) {
				if(ANSWER_YES != GetPubVar(g_objDialog, "select")) { // goes on
					CloseDialog(g_objDialog, 50);
					OpenProgressDialog(prog_msg, focus, 50, DLG_PROGRESS);
					SetPubVar(g_objDialog, "dlg_active", 1);
					start = 1;
				} else { // stopped
					result = TRANSFER_CANCELLED;
					CloseDialog(g_objDialog, 50);
					OpenNumberDialog(cancel_ok_msg, focus, count, "%MAILNO", 50, DLG_MESSAGE);
				}
			}
		}

		sleep;
	}

	Destroy(g_objDimmer);
	if(page != Self()) {
		SendMessage(page, TAG("BLNK"), TAG("IN"), 0, 0, 0);
		SendMessage(page, TAG("FOCS"), TAG("IN"), 0, 0, 0);
	}
	sleep;
	return result;
}

// Sends the whole queue, or receives
RunTransfer(action, prog_msg[], done_msg[], cancel_msg[], cancel_ok_msg[], select, focus, page, &error, &count)
{
	if(page != Self()) {
		SetPubVar(page, "g_active", 0);
		SendMessage(page, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(page, TAG("BLNK"), TAG("OUT"), 0, 0, 0);
	}

	new mail_total = -1;
	new result;
	new start = 1;
	new completed;
	new queue_line = -1; // the whole queue
	new over_count;
	new running = 1;
	new total; // of the transfers cancelled before

	// Can it start
	if(action == TAG("SEND") && 0 != mx_IsReadySend()) {
		OpenMessageDialog("msgmailer_dlg_send_nodata", focus, 400, DLG_MESSAGE);
		error = ERR_NODATA;
		result = TRANSFER_ENDED;
	} else if(action == TAG("RECV") && 0 != mx_IsReadyRecv()) {
		OpenMessageDialog("msgmailer_dlg_recv_nodata", focus, 400, DLG_MESSAGE);
		error = ERR_NODATA;
		result = TRANSFER_ENDED;
	} else if(!mx_GetNetworkUp()) {
		OpenMessageDialog("msgmailer_dlg_network_noconn", focus, 400, DLG_MESSAGE);
		error = ERR_NOCONN;
		result = TRANSFER_ENDED;
	} else {
		OpenProgressDialog(prog_msg, focus, 400, DLG_PROGRESS);
		start = 1;
	}
	while(running) {
		if(g_iDialogType == DLG_PROGRESS && start) {
			if(action == TAG("SEND")) {
				completed = RunSend(count, mail_total, g_objDialog, focus, queue_line);
			} else if(action == TAG("RECV")) {
				completed = RunRecv(count, mail_total, g_objDialog, focus, over_count);
			}
			start = 0;
		}

		// An answer, or the end of the transfer
		if(!GetPubVar(g_objDialog, "dlg_active")) {
			if(g_iDialogType == DLG_PROGRESS) {
				if(!completed) {
					CloseDialog(g_objDialog, 50);
					OpenYesNoDialog(cancel_msg, focus, select, 50, DLG_YESNO);
					SetPubVar(g_objDialog, "dlg_active", 1);
				} else {
					wait_ms(200); // the full bar stays for a moment
					CloseDialog(g_objDialog, 50);
					if(action == TAG("SEND")) {
						error = mx_SyncSendError();
						if(0 == error) {
							count = total + count;
							if(!count) {
								OpenMessageDialog("msgmailer_dlg_send_nomail", focus, 50, DLG_MESSAGE);
							} else {
								OpenNumberDialog(done_msg, focus, count, "%MAILNO", 50, DLG_MESSAGE);
							}
						} else if(error == ERR_NOSPACE) {
							OpenMessageDialog("msgmailer_dlg_send_nospace", focus, 50, DLG_MESSAGE);
						} else {
							OpenNumberDialog("msgmailer_dlg_send_err", focus, -54099, "%ERRNO", 50, DLG_MESSAGE);
						}
					} else if(action == TAG("RECV")) {
						error = mx_SyncRecvError();
						if(0 == error) {
							count = total + count;
							if(over_count <= 0) {
								SystemCommand(SYSCMD_CLEAR_BIFF); // clears the notice of new mail
								if(!count) {
									OpenMessageDialog("msgmailer_dlg_recv_done_nomail", focus, 50, DLG_MESSAGE);
								} else {
									OpenNumberDialog(done_msg, focus, count, "%MAILNO", 50, DLG_MESSAGE);
								}
							} else { // some were too large
								OpenSizeOverDialog(focus, count, over_count, 50, DLG_MESSAGE);
							}
						} else if(error == ERR_NOSPACE) {
							OpenMessageDialog("msgmailer_dlg_recv_nospace", focus, 50, DLG_MESSAGE);
						} else if(error == PS_SOCKET) {
							OpenNumberDialog("msgmailer_dlg_recv_err", focus, -54501, "%ERRNO", 50, DLG_MESSAGE);
						} else if(error == PS_AUTHFAIL) {
							OpenNumberDialog("msgmailer_dlg_recv_err", focus, -54502, "%ERRNO", 50, DLG_MESSAGE);
						} else if(error == PS_PROTOCOL) {
							OpenNumberDialog("msgmailer_dlg_recv_err", focus, -54503, "%ERRNO", 50, DLG_MESSAGE);
						} else if(error == PS_IOERR) {
							OpenNumberDialog("msgmailer_dlg_recv_err", focus, -54504, "%ERRNO", 50, DLG_MESSAGE);
						} else if(error == PS_LOCKBUSY) {
							OpenNumberDialog("msgmailer_dlg_recv_err", focus, -54505, "%ERRNO", 50, DLG_MESSAGE);
						} else {
							OpenNumberDialog("msgmailer_dlg_recv_err", focus, -54599, "%ERRNO", 50, DLG_MESSAGE);
						}
					}

					result = TRANSFER_ENDED;
				}
			} else if(g_iDialogType == DLG_MESSAGE) {
				FadeOutDimmer();
				CloseDialog(g_objDialog, 400);
				running = 0;
			} else if(g_iDialogType == DLG_YESNO) {
				if(ANSWER_YES != GetPubVar(g_objDialog, "select")) { // goes on
					total = total + count;
					CloseDialog(g_objDialog, 50);
					OpenProgressDialog(prog_msg, focus, 50, DLG_PROGRESS);
					SetPubVar(g_objDialog, "dlg_active", 1);
					start = 1;
				} else { // stopped
					count = total + count;
					result = TRANSFER_CANCELLED;
					CloseDialog(g_objDialog, 50);
					OpenNumberDialog(cancel_ok_msg, focus, count, "%MAILNO", 50, DLG_MESSAGE);
				}
			}
		}

		sleep;
	}

	Destroy(g_objDimmer);
	if(page != Self()) {
		SendMessage(page, TAG("BLNK"), TAG("IN"), 0, 0, 0);
		SendMessage(page, TAG("FOCS"), TAG("IN"), 0, 0, 0);
	}
	sleep;
	return result;
}

new g_iScreenHist; // bits of the screens opened since the list
new g_bQuit;

main()
{
	mx_Init();
	InitMailer();
	LoadImages();
	if(ReadArgs()) { // opened to write a mail
		if(CheckBootWrite()) {
			ShowWrite(WRITE_FROM_ARGS);
		}
	} else if(CheckBoot()) {
		ShowList(0, 1);
	}
	while(!g_bQuit) {
		new pressed;
		if(g_bOptShown || g_bGblShown || GetPubVar(g_objPage, "g_active")) {
			PadState(_, pressed, _, _, -1);
		}

		// Select opens the global menu
		if(!g_bGblShown) {
			if(pressed & PAD_SELECT) {
				sndSePlay(SE_DIALOG_OPEN);
				SetPubVar(g_objPage, "g_active", 0);
				if(g_bOptShown) {
					HideOpt();
					while(IsValidObject(g_objOpt)) {
						sleep;
					}
				}
				SendMessage(g_objPage, TAG("BLNK"), TAG("OUT"), 0, 0, 0);
				ShowGbl();
				pressed = 0;
			}
		} else {
			if(pressed & (PAD_CROSS | PAD_CIRCLE | PAD_SELECT)) {
				if(pressed & PAD_CIRCLE) {
					sndSePlay(SE_DECIDE);
					RunGblMenu();
				} else {
					sndSePlay(SE_CANCEL);
					HideGbl();
					SendMessage(g_objPage, TAG("FOCS"), TAG("IN"), 0, 0, 0);
					SendMessage(g_objPage, TAG("BLNK"), TAG("IN"), 0, 0, 0);
				}
			}
			pressed = 0;
		}

		// The option menu
		if(g_bOptShown) {
			if(pressed & PAD_CIRCLE) {
				sndSePlay(SE_DECIDE);
				HideOpt();
				RunOptMenu();
			} else if(pressed & PAD_CROSS) {
				sndSePlay(SE_CANCEL);
				HideOpt();
				SendMessage(g_objPage, TAG("FOCS"), TAG("IN"), 0, 0, 0);
			}
		} else if(pressed & PAD_CIRCLE) {
			OnCircle();
		} else if(pressed & PAD_CROSS) {
			OnCross();
		} else if(pressed & PAD_TRIANGLE) {
			OnTriangle();
		}
		new msg;
		new a;
		new b;
		new c;

		// "DLG" (question, sender); the others are ignored
		while(RecvMessage(msg, a, b, c)) {
			if(msg == TAG("FOCS")) {
				if(a == TAG("IN")) {
				} else if(a == TAG("OUT")) {
				}
			} else if(msg == TAG("FADE")) {
				if(a == TAG("IN")) {
				} else if(a == TAG("OUT")) {
				} else if(a == TAG("DIM")) {
				}
			} else if(msg == TAG("BLNK")) {
				if(a == TAG("IN")) {
				} else if(a == TAG("OUT")) {
				}
			} else if(msg == TAG("DLG")) {
				if(a == TAG("DDEF")) { // restore the default settings
					if(GetPubVar(g_objPage, "g_active")) {
						ConfirmAction(TAG("DEFT"), "msgmailer_dlg_set_default", "msgmailer_dlg_set_default_ok",
								ANSWER_NO, g_objFocus, g_objPage);
					}
				} else if(a == TAG("WEXT")) { // drop the body edited
					new answer = AskYesNo("msgmailer_dlg_write_body", ANSWER_NO, g_objFocus, g_objPage);
					SetPubVar(b, "g_bdwrite", answer); // the answer, for the keyboard
					SendMessage(b, TAG("ACWT"), 0, 0, 0, 0);
				}
			}
		}

		new text[32768];

		// The mail being written, from the write page
		while(RecvMessageStr(msg, text, 32768)) {
			if(msg == TAG("MTO")) {
				copy_string(g_szTo, text, 246);
			} else if(msg == TAG("MSUB")) {
				copy_string(g_szSubject, text, 246);
			} else if(msg == TAG("MBDY")) {
				copy_string(g_szBody, text, 32768);
			}
		}

		sleep;
	}

	Shutdown();
}

// Gets the folder and the place in each from the page
FetchLines()
{
	if(g_bListShown || g_bReadShown || g_bSortEditShown) {
		SendMessage(g_objPage, TAG("ACT"), TAG("LINE"), 0, 0, 0);
		new msg;
		new a;
		new b;
		for(;;) {
			// "FOL" (folder), "L0" to "L3" (top, line)
			while(RecvMessage(msg, a, b)) {
				if(msg == TAG("FOL")) {
					g_iFolder = a;
				}
				if(msg == TAG("L0")) {
					g_iInboxTop = a;
					g_iInboxLine = b;
				}
				if(msg == TAG("L1")) {
					g_iOutboxTop = a;
					g_iOutboxLine = b;
				}
				if(msg == TAG("L2")) {
					g_iDraftTop = a;
					g_iDraftLine = b;
				}
				if(msg == TAG("L3")) {
					g_iQueueTop = a;
					g_iQueueLine = b;
				}
				if(msg == TAG("ACWT")) {
					goto got_lines;
				}
			}

			sleep;
		}

		got_lines:
		SelectFolderLine();
	}
}

SelectFolderLine()
{
	if(FOLDER_INBOX == g_iFolder) {
		g_iTop = g_iInboxTop;
		g_iLine = g_iInboxLine;
	} else if(g_iFolder == FOLDER_OUTBOX) {
		g_iTop = g_iOutboxTop;
		g_iLine = g_iOutboxLine;
	} else if(g_iFolder == FOLDER_DRAFT) {
		g_iTop = g_iDraftTop;
		g_iLine = g_iDraftLine;
	} else if(g_iFolder == FOLDER_QUEUE) {
		g_iTop = g_iQueueTop;
		g_iLine = g_iQueueLine;
	}
}

SaveWriteState()
{
	if(g_bWriteShown) {
		g_iWriteItem = GetPubVar(g_objWrite, "g_iIndex");
		g_bWriteEdited = GetPubVar(g_objWrite, "g_revert");
	}
}

SaveAddrState()
{
	if(g_bAddrShown) {
		g_iAddrLine = GetPubVar(g_objAddr, "g_line");
		g_iAddrTop = GetPubVar(g_objAddr, "g_top");
	}
}

IsAddrPick()
{
	if(g_iAddrMode == ADDR_MODE_PICK) {
		return 1;
	}
	return 0;
}

// items are OptBit bits; hist is a SCREEN_*
ShowOpt(items, hist)
{
	SaveAddrState();
	HideOpt();
	if(!g_bOptShown) {
		SendMessage(g_objPage, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		new args[64];
		g_objOpt = CreateNull(Disp2D(0));
		SetPos(g_objOpt, 0.0, 0.0, 0.0, 0);
		SetOptionI(g_objOpt, TAG("ZSRT"), ZSORT_OVERLAY);
		sprintf(args, "flags=%d;hist=%d;", items, hist);
		AttachScript(g_objOpt, _, "mailopt", args);
		SetPubVar(g_objOpt, "g_manager", Self());
		SetPubVar(g_objOpt, "g_focus", g_objFocus);
		g_OptAddr = 1;
		g_OptLock = 1;
		mx_GetMsgLock(g_iFolder, g_iLine + g_iTop, args, 10); // args is reused for the lock
		g_OptDele = atoi(args) ^ 1;
		wait_message(TAG("SHWT"));
		wait_ms(400);
		g_bOptShown = 1;
	}
}

HideOpt()
{
	if(g_bOptShown) {
		SendMessage(g_objOpt, TAG("FADE"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objOpt, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		g_iOptMenu = GetPubVar(g_objOpt, "g_iOptMenu");
		wait_ms(400);
		Destroy(g_objOpt);
		g_bOptShown = 0;
	}
}

ShowGbl()
{
	FetchLines();
	SaveAddrState();
	HideGbl();
	if(!g_bGblShown) {
		SendMessage(g_objPage, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		g_objGbl = CreateNull(Disp2D(0));
		SetPos(g_objGbl, 0.0, 0.0, 0.0, 0);
		SetOptionI(g_objGbl, TAG("ZSRT"), ZSORT_OVERLAY);
		AttachScript(g_objGbl, _, "mailgbl", "");
		SetPubVar(g_objGbl, "g_manager", Self());
		SetPubVar(g_objGbl, "g_focus", g_objFocus);
		SetPubVar(g_objGbl, "g_iGblMenu", g_iGblMenu);
		wait_message(TAG("SHWT"));
		wait_ms(500);
		g_bGblShown = 1;
	}
}

HideGbl()
{
	if(g_bGblShown) {
		SendMessage(g_objGbl, TAG("FADE"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objGbl, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		wait_ms(500);
		Destroy(g_objGbl);
		g_bGblShown = 0;
	}
}

// folder 0 is the current one
ShowList(folder, focus_in)
{
	if(!g_bListShown) {
		if(0 != folder) {
			g_iFolder = folder;
			g_iLine = 0;
			g_iTop = 0;
		}

		new args[64];
		g_objList = CreateNull(Disp2D(0));
		SetPos(g_objList, 0.0, 0.0, 0.0, 0);
		SetOptionI(g_objList, TAG("ZSRT"), ZSORT_OVERLAY);
		sprintf(args, "folder=%d;line0=%d;top0=%d;line1=%d;top1=%d;line2=%d;top2=%d;line3=%d;top3=%d;", g_iFolder,
				g_iInboxLine, g_iInboxTop, g_iOutboxLine, g_iOutboxTop, g_iDraftLine, g_iDraftTop, g_iQueueLine,
				g_iQueueTop);
		AttachScript(g_objList, _, "maillist", args);
		SetPubVar(g_objList, "g_manager", Self());
		SetPubVar(g_objList, "g_focus", g_objFocus);
		if(focus_in) {
			SendMessage(g_objList, TAG("FOCS"), TAG("IN"), 0, 0, 0);
		}
		wait_message(TAG("SHWT"));
		wait_ms(400);
		g_iScreenHist = ScreenBit(SCREEN_LIST); // forget the others
		g_bListShown = 1;
		SendMessage(g_objList, TAG("BLNK"), TAG("IN"), 0, 0, 0);
	}

	g_objPage = g_objList;
}

HideList()
{
	if(g_bListShown) {
		FetchLines();
		SendMessage(g_objList, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objList, TAG("FADE"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objList, TAG("BLNK"), TAG("OUT"), 0, 0, 0);
		wait_ms(400);
		Destroy(g_objList);
		g_bListShown = 0;
		sleep;
	}
}

ShowRead(focus_in)
{
	if(!g_bReadShown) {
		new args[64];
		g_objRead = CreateNull(Disp2D(0));
		SetPos(g_objRead, 0.0, 0.0, 0.0, 0);
		SetOptionI(g_objRead, TAG("ZSRT"), ZSORT_OVERLAY);
		sprintf(args, "folder=%d;line0=%d;top0=%d;line1=%d;top1=%d;line2=%d;top2=%d;line3=%d;top3=%d;", g_iFolder,
				g_iInboxLine, g_iInboxTop, g_iOutboxLine, g_iOutboxTop, g_iDraftLine, g_iDraftTop, g_iQueueLine,
				g_iQueueTop);
		AttachScript(g_objRead, _, "mailread", args);
		SetPubVar(g_objRead, "g_manager", Self());
		SetPubVar(g_objRead, "g_focus", g_objFocus);
		if(focus_in) {
			SendMessage(g_objRead, TAG("FOCS"), TAG("IN"), 0, 0, 0);
		}
		wait_message(TAG("SHWT"));
		wait_ms(400);
		g_objPage = g_objRead;
		g_iScreenHist = g_iScreenHist | ScreenBit(SCREEN_READ);
		g_bReadShown = 1;
	}
}

HideRead()
{
	if(g_bReadShown) {
		FetchLines();
		SendMessage(g_objRead, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objRead, TAG("FADE"), TAG("OUT"), 0, 0, 0);
		wait_ms(400);
		Destroy(g_objRead);
		g_bReadShown = 0;
		sleep;
	}
}

// WRITE_ADD_ADDR and WRITE_RETURN go on with the mail kept here
ShowWrite(mode)
{
	if(!g_bWriteShown) {
		new args[64];
		new to_too_long;
		if(WRITE_ADD_ADDR != mode && WRITE_RETURN != mode) { // starts a mail
			g_iWriteItem = 0;
			g_iWriteMode = mode;
		}
		sprintf(args, "send=%d;old=%d;folder=%d;line=%d;", mode, g_iWriteMode, g_iFolder, g_iLine + g_iTop);
		g_objWrite = CreateNull(Disp2D(0));
		AttachScript(g_objWrite, _, "mailwrite", args);
		SetPubVar(g_objWrite, "g_manager", Self());
		SetPubVar(g_objWrite, "g_focus", g_objFocus);
		SetPubVar(g_objWrite, "g_iIndex", g_iWriteItem);
		g_objPage = g_objWrite;

		// Give the page the mail that is kept
		if(mode == WRITE_ADD_ADDR) {
			new addr[65];
			new to[246];
			mx_GetAddr2(g_iAddrLine + g_iAddrTop, addr, 259);
			if(strlen(g_szTo)) {
				if(strlen(g_szTo) < 984 - strlen(addr) - strlen(g_szAddrSep)) { // there is room
					sprintf(to, "%s%s%s", g_szTo, g_szAddrSep, addr);
				} else {
					sprintf(to, "%s", g_szTo);
					to_too_long = 1;
				}
			} else {
				sprintf(to, "%s", addr);
			}
			SendMessageStr(g_objPage, TAG("FROM"), to);
			SendMessageStr(g_objPage, TAG("SUBJ"), g_szSubject);
			SendMessageStr(g_objPage, TAG("BODY"), g_szBody);
		} else if(mode == WRITE_RETURN) {
			SendMessageStr(g_objPage, TAG("FROM"), g_szTo);
			SendMessageStr(g_objPage, TAG("SUBJ"), g_szSubject);
			SendMessageStr(g_objPage, TAG("BODY"), g_szBody);
		} else if(mode == WRITE_FROM_ARGS) {
			SendMessageStr(g_objPage, TAG("FROM"), g_szTo);
			SendMessageStr(g_objPage, TAG("SUBJ"), g_szSubject);
			SendMessageStr(g_objPage, TAG("BYCR"), g_szBody); // gets the signature
		}

		wait_message(TAG("SHWT"));
		wait_ms(400);
		g_iScreenHist = g_iScreenHist | ScreenBit(SCREEN_WRITE);
		g_bWriteShown = 1;
		if(mode == WRITE_RETURN) {
			SetPubVar(g_objWrite, "g_revert", g_bWriteEdited);
		}
		if(to_too_long) {
			ShowMessage("msgmailer_dlg_write_to_toolong", g_objFocus, g_objPage);
		}
		SendMessage(g_objWrite, TAG("BLNK"), TAG("IN"), 0, 0, 0);
	}
}

HideWrite()
{
	if(g_bWriteShown) {
		SendMessage(g_objWrite, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objWrite, TAG("FADE"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objWrite, TAG("BLNK"), TAG("OUT"), 0, 0, 0);
		wait_ms(400);
		Destroy(g_objWrite);
		g_bWriteShown = 0;
		sleep;
	}
}

ShowAddr(top, line, mode)
{
	if(!g_bAddrShown) {
		new args[64];
		if(g_iAddrLine != line) {
			g_iAddrLine = line;
		}
		if(g_iAddrTop != top) {
			g_iAddrTop = top;
		}
		g_iAddrMode = mode;
		g_objAddr = CreateNull(Disp2D(0));
		sprintf(args, "line=%d;top=%d;mode=%d;", g_iAddrLine, g_iAddrTop, mode);
		AttachScript(g_objAddr, _, "mailaddr", args);
		SetPubVar(g_objAddr, "g_manager", Self());
		SetPubVar(g_objAddr, "g_focus", g_objFocus);
		g_objPage = g_objAddr;
		wait_message(TAG("SHWT"));
		wait_ms(400);
		if(ADDR_MODE_BOOK == mode) {
			g_iScreenHist = g_iScreenHist | ScreenBit(SCREEN_ADDR);
		} else {
			g_iScreenHist = g_iScreenHist | ScreenBit(SCREEN_ADDR_PICK);
		}
		g_bAddrShown = 1;
		SendMessage(g_objAddr, TAG("BLNK"), TAG("IN"), 0, 0, 0);
	}
}

HideAddr()
{
	if(g_bAddrShown) {
		SaveAddrState();
		SendMessage(g_objAddr, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objAddr, TAG("FADE"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objAddr, TAG("BLNK"), TAG("OUT"), 0, 0, 0);
		wait_ms(400);
		wait_ms(120);
		Destroy(g_objAddr);
		g_bAddrShown = 0;
		sleep;
	}
}

ShowAddrEdit(mode)
{
	if(!g_bAddrEditShown) {
		new args[64];
		g_iAddrEditMode = mode;
		g_objAddrEdit = CreateNull(Disp2D(0));
		sprintf(args, "mode=%d;", g_iAddrEditMode);
		AttachScript(g_objAddrEdit, _, "mailaedit", args);
		SetPubVar(g_objAddrEdit, "g_manager", Self());
		SetPubVar(g_objAddrEdit, "g_focus", g_objFocus);
		if(AEDIT_CHANGE == mode) {
			SetPubVar(g_objAddrEdit, "g_select", g_iAddrTop + g_iAddrLine);
		} else {
			SetPubVar(g_objAddrEdit, "g_select", -1);
		}
		g_objPage = g_objAddrEdit;
		wait_message(TAG("SHWT"));
		wait_ms(400);
		g_iScreenHist = g_iScreenHist | ScreenBit(SCREEN_ADDR_EDIT);
		g_bAddrEditShown = 1;
		SendMessage(g_objAddrEdit, TAG("BLNK"), TAG("IN"), 0, 0, 0);
	}
}

HideAddrEdit()
{
	if(g_bAddrEditShown) {
		SendMessage(g_objAddrEdit, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objAddrEdit, TAG("FADE"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objAddrEdit, TAG("BLNK"), TAG("OUT"), 0, 0, 0);
		wait_ms(400);
		Destroy(g_objAddrEdit);
		g_bAddrEditShown = 0;
		sleep;
	}
}

ShowSet(reset)
{
	if(!g_bSetShown) {
		if(reset) {
			g_iSetMenu = 0;
		}
		g_objSet = CreateNull(Disp2D(0));
		AttachScript(g_objSet, _, "mailset", "");
		SetPubVar(g_objSet, "g_manager", Self());
		SetPubVar(g_objSet, "g_focus", g_objFocus);
		SetPubVar(g_objSet, "g_iSetMenu", g_iSetMenu);
		g_objPage = g_objSet;
		wait_message(TAG("SHWT"));
		wait_ms(400);
		g_iScreenHist = g_iScreenHist | ScreenBit(SCREEN_SET);
		g_bSetShown = 1;
	}
}

HideSet()
{
	if(g_bSetShown) {
		SendMessage(g_objSet, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objSet, TAG("FADE"), TAG("OUT"), 0, 0, 0);
		g_iSetMenu = GetPubVar(g_objSet, "g_iSetMenu");
		wait_ms(400);
		Destroy(g_objSet);
		g_bSetShown = 0;
		sleep;
	}
}

// part_value is the value chosen in the editor of edit_item
ShowSetEdit(set_item, from, edit_item, part_value)
{
	if(!g_bSetEditShown) {
		new args[64];
		g_iSetEditFrom = from;
		g_objSetEdit = CreateNull(Disp2D(0));

		// The page of the setting
		new items[4][16];
		GetItemIds("SET_ITEM", items);
		if(!strcmp(items[set_item], "MAILER_SET_FOUND")) {
			get_tag_attr("TEXT", "msgmailer_set_item_basic", "value", args, 64);
			sprintf(args, "top=%s;", args);
			AttachScript(g_objSetEdit, _, "mailseditfound", args);
		} else if(!strcmp(items[set_item], "MAILER_SET_RECEPT")) {
			get_tag_attr("TEXT", "msgmailer_set_item_recv", "value", args, 64);
			sprintf(args, "top=%s;", args);
			if(from == SEDIT_FROM_PART) { // an item was edited
				sprintf(args, "%sedit=%d;parts=%d;", args, edit_item, part_value);
			}
			AttachScript(g_objSetEdit, _, "mailseditrecept", args);
		} else if(!strcmp(items[set_item], "MAILER_SET_CREATE")) {
			get_tag_attr("TEXT", "msgmailer_set_item_write", "value", args, 64);
			sprintf(args, "top=%s;", args);
			if(from == SEDIT_FROM_PART) {
				sprintf(args, "%sedit=%d;parts=%d;", args, edit_item, part_value);
			}
			AttachScript(g_objSetEdit, _, "mailseditcreate", args);
		} else if(!strcmp(items[set_item], "MAILER_SET_DETAIL")) {
			get_tag_attr("TEXT", "msgmailer_set_item_detail", "value", args, 64);
			sprintf(args, "top=%s;", args);
			if(from == SEDIT_FROM_PART) {
				sprintf(args, "%sedit=%d;parts=%d;", args, edit_item, part_value);
			}
			AttachScript(g_objSetEdit, _, "mailseditdetail", args);
		}

		SetPubVar(g_objSetEdit, "g_manager", Self());
		SetPubVar(g_objSetEdit, "g_focus", g_objFocus);
		SetPubVar(g_objSetEdit, "g_iSetMenu", edit_item);
		g_objPage = g_objSetEdit;
		wait_message(TAG("SHWT"));
		wait_ms(400);
		g_iScreenHist = g_iScreenHist | ScreenBit(SCREEN_SET_EDIT);
		g_bSetEditShown = 1;
		SendMessage(g_objSetEdit, TAG("BLNK"), TAG("IN"), 0, 0, 0);
	}
}

HideSetEdit()
{
	if(g_bSetEditShown) {
		SendMessage(g_objSetEdit, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objSetEdit, TAG("FADE"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objSetEdit, TAG("BLNK"), TAG("OUT"), 0, 0, 0);
		wait_ms(400);
		Destroy(g_objSetEdit);
		g_bSetEditShown = 0;
		sleep;
	}
}

// Opens the editor of an item: a radio button or a number
ShowPart(args[], set_item, edit_item)
{
	if(!g_bPartShown) {
		g_objPart = CreateNull(Disp2D(0));

		// The editor of the item
		new items[10][16];
		GetItemIds("SET_ITEM", items);
		if(!strcmp(items[set_item], "MAILER_SET_RECEPT")) {
			GetItemIds("SEDIT_RECEPT_ITEM", items);
			if(!strcmp(items[edit_item], "MAILER_SEDIT_RECEPT_CHECK")) {
				AttachScript(g_objPart, _, "mailradiobutton", args);
				sprintf(g_szPartArgs, args); // to open it again
			}
			if(!strcmp(items[edit_item], "MAILER_SEDIT_RECEPT_SOUND")) {
				AttachScript(g_objPart, _, "mailradiobutton", args);
				sprintf(g_szPartArgs, args); // not read: only the check item is opened again
			} else if(!strcmp(items[edit_item], "MAILER_SEDIT_RECEPT_SIZE")) {
				AttachScript(g_objPart, _, "mailspinnumber", args);
			} else {
			}
		} else if(!strcmp(items[set_item], "MAILER_SET_CREATE")) {
			GetItemIds("SEDIT_CREATE_ITEM", items);
			if(!strcmp(items[edit_item], "MAILER_SEDIT_CREATE_SIGN")) {
				AttachScript(g_objPart, _, "mailradiobutton", args);
			} else if(!strcmp(items[edit_item], "MAILER_SEDIT_CREATE_MARK")) {
				AttachScript(g_objPart, _, "mailradiobutton", args);
			} else {
			}
		} else if(!strcmp(items[set_item], "MAILER_SET_DETAIL")) {
			GetItemIds("SEDIT_DETAIL_ITEM", items);
			if(!strcmp(items[edit_item], "MAILER_SEDIT_DETAIL_CERTIFY")) {
				AttachScript(g_objPart, _, "mailradiobutton", args);
			} else if(!strcmp(items[edit_item], "MAILER_SEDIT_DETAIL_MAIL")) {
				AttachScript(g_objPart, _, "mailradiobutton", args);
			} else if(!strcmp(items[edit_item], "MAILER_SEDIT_DETAIL_SMTP")) {
				AttachScript(g_objPart, _, "mailspinnumber", args);
			} else if(!strcmp(items[edit_item], "MAILER_SEDIT_DETAIL_POP3")) {
				AttachScript(g_objPart, _, "mailspinnumber", args);
			} else if(!strcmp(items[edit_item], "MAILER_SEDIT_DETAIL_POPSMTP")) {
				AttachScript(g_objPart, _, "mailradiobutton", args);
			} else if(!strcmp(items[edit_item], "MAILER_SEDIT_DETAIL_SMTPAUTH")) {
				AttachScript(g_objPart, _, "mailradiobutton", args);
			} else {
			}
		}

		SetPubVar(g_objPart, "g_manager", Self());
		SetPubVar(g_objPart, "g_focus", g_objFocus);
		g_objPage = g_objPart;
		wait_message(TAG("SHWT"));
		wait_ms(400);
		g_iScreenHist = g_iScreenHist | ScreenBit(SCREEN_SET_PART);
		g_bPartShown = 1;
	}
}

HidePart()
{
	if(g_bPartShown) {
		SendMessage(g_objPart, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objPart, TAG("FADE"), TAG("OUT"), 0, 0, 0);
		wait_ms(400);
		Destroy(g_objPart);
		g_bPartShown = 0;
		sleep;
	}
}

// The interval between two checks of the mail
ShowInterval()
{
	if(!g_bIntervalShown) {
		g_objInterval = CreateNull(Disp2D(0));
		new args[64];
		new end_fmt[8];
		new end_text[8];
		new label[8];
		new interval;
		mx_GetPref("INTERVAL", interval);
		get_tag_attr("TEXT", "msgmailer_set_item_recv_check_interval_2", "value", end_fmt, 8);
		get_tag_attr("TEXT", "msgmailer_set_item_recv_check_interval", "value", label, 8);
		replace_all(end_text, end_fmt, "%CHKINTV", "", 8);
		sprintf(args, "max=%d;min=%d;spd=%d;label=%s;end=%s;sel=%d;", 60, 3, 4, label, end_text, interval);
		AttachScript(g_objInterval, _, "mailspinnumber", args);
		SetPubVar(g_objInterval, "g_manager", Self());
		SetPubVar(g_objInterval, "g_focus", g_objFocus);
		g_objPage = g_objInterval;
		wait_message(TAG("SHWT"));
		wait_ms(400);
		g_bIntervalShown = 1;
	}
}

HideInterval()
{
	if(g_bIntervalShown) {
		SendMessage(g_objInterval, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objInterval, TAG("FADE"), TAG("OUT"), 0, 0, 0);
		wait_ms(400);
		Destroy(g_objInterval);
		g_bIntervalShown = 0;
		sleep;
	}
}

ShowSort(keep_item)
{
	if(!g_bSortShown) {
		if(0 == keep_item) {
			g_iSortMenu = 0;
		}
		g_objSort = CreateNull(Disp2D(0));
		AttachScript(g_objSort, _, "mailsort", "");
		SetPubVar(g_objSort, "g_manager", Self());
		SetPubVar(g_objSort, "g_focus", g_objFocus);
		SetPubVar(g_objSort, "g_iSortMenu", g_iSortMenu);
		g_objPage = g_objSort;
		wait_message(TAG("SHWT"));
		wait_ms(400);
		g_iScreenHist = g_iScreenHist | ScreenBit(SCREEN_SORT);
		g_bSortShown = 1;
	}
}

HideSort()
{
	if(g_bSortShown) {
		SendMessage(g_objSort, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objSort, TAG("FADE"), TAG("OUT"), 0, 0, 0);
		g_iSortMenu = GetPubVar(g_objSort, "g_iSortMenu");
		wait_ms(400);
		Destroy(g_objSort);
		g_bSortShown = 0;
		sleep;
	}
}

ShowSortEdit()
{
	if(!g_bSortEditShown) {
		new args[64];
		g_objSortEdit = CreateNull(Disp2D(0));
		sprintf(args, "mline=%d;folder=%d;line0=%d;top0=%d;line1=%d;top1=%d;line2=%d;top2=%d;line3=%d;top3=%d;",
				g_iSortMenu, g_iFolder, g_iInboxLine, g_iInboxTop, g_iOutboxLine, g_iOutboxTop, g_iDraftLine,
				g_iDraftTop, g_iQueueLine, g_iQueueTop);
		AttachScript(g_objSortEdit, _, "mailstedit", args);
		SetPubVar(g_objSortEdit, "g_manager", Self());
		SetPubVar(g_objSortEdit, "g_focus", g_objFocus);
		g_objPage = g_objSortEdit;
		wait_message(TAG("SHWT"));
		wait_ms(400);
		g_iScreenHist = g_iScreenHist | ScreenBit(SCREEN_SORT_EDIT);
		g_bSortEditShown = 1;
	}
}

// Sorts the folder first after a circle
HideSortEdit()
{
	if(g_bSortEditShown) {
		SendMessage(g_objSortEdit, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objSortEdit, TAG("FADE"), TAG("OUT"), 0, 0, 0);
		wait_ms(400);

		// NOTE: bug: an earlier circle still counts through the global menu
		if(g_bSortApply) {
			SendMessage(g_objSortEdit, TAG("ACT"), TAG("SSET"), 0, 0, 0);
			wait_message(TAG("ACWT"));
			g_iSortError = GetPubVar(g_objSortEdit, "g_space");
			FetchLines();
		}
		Destroy(g_objSortEdit);
		g_bSortEditShown = 0;
		sleep;
	}
}

ShowRefresh()
{
	if(!g_bRefreshShown) {
		g_objRefresh = CreateNull(Disp2D(0));
		AttachScript(g_objRefresh, _, "mailrefresh", "");
		SetPubVar(g_objRefresh, "g_manager", Self());
		SetPubVar(g_objRefresh, "g_focus", g_objFocus);
		g_objPage = g_objRefresh;
		wait_message(TAG("SHWT"));
		wait_ms(400);
		g_iScreenHist = g_iScreenHist | ScreenBit(SCREEN_REFRESH);
		g_bRefreshShown = 1;
		g_bTransferred = 0;
	}
}

HideRefresh()
{
	if(g_bRefreshShown) {
		SendMessage(g_objRefresh, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objRefresh, TAG("FADE"), TAG("OUT"), 0, 0, 0);
		wait_ms(400);
		Destroy(g_objRefresh);
		g_bRefreshShown = 0;
		sleep;
	}
}

ShowInfo()
{
	if(!g_bInfoShown) {
		new args[64];
		g_objInfo = CreateNull(Disp2D(0));
		sprintf(args, "folder=%d;line=%d;", g_iFolder, g_iLine + g_iTop);
		AttachScript(g_objInfo, _, "mailinfo", args);
		SetPubVar(g_objInfo, "g_manager", Self());
		SetPubVar(g_objInfo, "g_focus", g_objFocus);
		g_objPage = g_objInfo;
		wait_message(TAG("SHWT"));
		wait_ms(400);
		g_iScreenHist = g_iScreenHist | ScreenBit(SCREEN_INFO);
		g_bInfoShown = 1;
	}
}

HideInfo()
{
	if(g_bInfoShown) {
		SendMessage(g_objInfo, TAG("FOCS"), TAG("OUT"), 0, 0, 0);
		SendMessage(g_objInfo, TAG("FADE"), TAG("OUT"), 0, 0, 0);
		wait_ms(400);
		Destroy(g_objInfo);
		g_bInfoShown = 0;
		sleep;
	}
}

HideAll()
{
	HideOpt();
	HideGbl();
	HideList();
	HideRead();
	HideSort();
	HideSortEdit();
	HideSet();
	HideSetEdit();
	HidePart();
	HideInterval();
	HideRefresh();
	HideAddr();
	HideAddrEdit();
	HideWrite();
	HideInfo();
}

// Back to the mail being read, if there was one
ReturnToList(focus_in)
{
	if(g_iScreenHist & ScreenBit(SCREEN_READ)) {
		ShowRead(focus_in);
	} else {
		ShowList(g_iFolder, focus_in);
	}
}

// Returns 1 if there was a "to", "subject" or "body"
ReadArgs()
{
	new value[32768];
	new found;

	if(GetArg("to", value, 32768)) {
		// NOTE: bug: DecodeUrl takes cells: it may write past the buffer
		DecodeUrl(value, g_szTo, 984);
		found = 1;
	}

	if(GetArg("subject", value, 32768)) {
		DecodeUrl(value, g_szSubject, 984);
		found = 1;
	}
	if(GetArg("body", value, 32768)) {
		DecodeUrl(value, g_szBody, 131072);
		found = 1;
	}
	return found;
}

// Returns BOOT_* bits
GetBootFlags()
{
	new flags;
	new error;
	new result;

	mx_GetInitResult(error, result);
	if(!error) {
		if(result & INIT_NOACCOUNT) {
			flags = flags | BOOT_FATAL;
		} else if(result & INIT_BADPASS_SMTP || result & INIT_BADPASS_RECV) {
			flags = flags | BOOT_NGPASS;
		}
	} else {
		flags = flags | BOOT_FATAL;
	}
	if(mx_GetFree() < 0) {
		flags = flags | BOOT_NOSPACE;
	}
	if(mx_IsReadyRecv() == 1) {
		flags = flags | BOOT_NOTSET;
	}
	return flags;
}

// Returns 1 when the list can open
CheckBoot()
{
	new flags = GetBootFlags();

	// The mailer cannot start
	if(flags & BOOT_FATAL) {
		ShowMessage("msgmailer_dlg_boot_fatal", g_objFocus, Self());
		g_bQuit = 1;
		return 0;
	}

	if(flags & BOOT_NOSPACE) {
		ShowMessage("msgmailer_dlg_boot_nospace", g_objFocus, Self());
		g_bQuit = 1;
		return 0;
	}

	// The basic settings come first
	if(flags & BOOT_NOTSET) {
		if(AskStart("msgmailer_dlg_set_start", g_objFocus, Self())) {
			ShowSetEdit(0, SEDIT_FROM_BOOT, 0, 0);
		} else {
			g_bQuit = 1;
		}
		return 0;
	}

	if(flags & BOOT_NGPASS) {
		if(AskStart("msgmailer_dlg_boot_ngpass_quit", g_objFocus, Self())) {
			ShowSetEdit(0, SEDIT_FROM_BOOT, 0, 0);
		} else {
			g_bQuit = 1;
		}
		return 0;
	}

	return 1;
}

// As CheckBoot, but every problem quits
CheckBootWrite()
{
	new flags = GetBootFlags();

	// The mailer cannot start
	if(flags & BOOT_FATAL) {
		ShowMessage("msgmailer_dlg_boot_fatal", g_objFocus, Self());
		g_bQuit = 1;
		return 0;
	}

	if(flags & BOOT_NOSPACE) {
		ShowMessage("msgmailer_dlg_boot_nospace", g_objFocus, Self());
		g_bQuit = 1;
		return 0;
	}

	if(flags & BOOT_NOTSET) {
		ShowMessage("msgmailer_dlg_set_quit", g_objFocus, Self());
		g_bQuit = 1;
		return 0;
	}

	if(flags & BOOT_NGPASS) {
		ShowMessage("msgmailer_dlg_boot_ngpass_quit", g_objFocus, Self());
		g_bQuit = 1;
		return 0;
	}

	return 1;
}

InitMailer()
{
	SetPos(Camera(0), 0.0, 0.0, 300.0, 0);
	LookAt(Camera(0), Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);

	// The focus
	g_objFocus = create_focus_plane2("focus");
	SetOptionI(g_objFocus, TAG("ZSRT"), ZSORT_OVERLAY);

	// Nothing is open yet
	g_iInboxLine = g_iInboxTop = g_iOutboxLine = g_iOutboxTop = g_iDraftLine = g_iDraftTop = g_iQueueLine =
			g_iQueueTop = g_iFolder = g_iLine = g_iTop = g_iWriteItem = g_iWriteMode = g_iAddrLine = g_iAddrTop =
			g_iAddrMode = g_iAddrEditMode = g_iOptMenu = g_iGblMenu = g_iSetMenu = g_iSetEditItem = g_iSortMenu = 0;
	g_bListShown = g_bReadShown = g_bWriteShown = g_bAddrShown = g_bAddrEditShown = g_bSetShown = g_bSetEditShown =
			g_bPartShown = g_bIntervalShown = g_bSortShown = g_bSortEditShown = g_bRefreshShown = g_bInfoShown = 0;
	s_bSecondFlg = 1;
	g_iScreenHist = 0;
	g_bQuit = 0;
	copy_string(g_szTo, "", 984);
	copy_string(g_szSubject, "", 984);
	copy_string(g_szBody, "", 131072);

	// The background
	LoadImage("bg", g_txBg, g_BgWidth, g_BgHeight);
	g_objBg = CreatePlane(Disp2D(0));
	SetPos(g_objBg, 320.0, 240.0, 0.0, 0);
	SetScale(g_objBg, g_BgWidth, g_BgHeight, 0.0);
	SetColor(g_objBg, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_objBg, TAG("ZSRT"), ZSORT_BACKGROUND);
	SetOptionI(g_objBg, TAG("ALPH"), BLEND_ADD);
	SetTexture(g_objBg, g_txBg, 0, -1);
	AnimColor(g_objBg, 1.0, 1.0, 1.0, 1.0, float(400), 0.0, ANIM_FUNC_LINEAR);
}

LoadImages()
{
	SystemCommand(SYSCMD_BUSY, 1);
	LoadImage("arrow", g_txArrow, g_ArrowWidth, g_ArrowHeight);
	LoadImage("arrow_glow", g_txArrowGlow, g_ArrowGlowWidth, g_ArrowGlowHeight);
	LoadImage("list_focus", g_txListFg, g_ListFgWidth, g_ListFgHeight);
	LoadImage("list_back", g_txListBg, g_ListBgWidth, g_ListBgHeight);
	LoadImage("addr_back", g_txAddrGrid, g_AddrGridWidth, g_AddrGridHeight);
	LoadImage("addr_focus", g_txAddrEdit, g_AddrEditWidth, g_AddrEditHeight);
	LoadImage("aedit_back", g_txAddrEditGrid, g_AddrEdGridWidth, g_AddrEdGridHeight);
	LoadImage("addr_top", g_txAddrTop, g_AddrTopWidth, g_AddrTopHeight);
	LoadImage("opt_back", g_txBgOpt, g_BgOptWidth, g_BgOptHeight);
	LoadImage("separate", g_txSeparate, g_SeparateWidth, g_SeparateHeight);
	LoadImage("gbl_title", g_txBgGbl, g_BgGblWidth, g_BgGblHeight);
	LoadImage("from_back", g_txFromBack, g_FromBackWidth, g_FromBackHeight);
	LoadImage("to_back", g_txToBack, g_ToBackWidth, g_ToBackHeight);
	LoadImage("title_back", g_txTitleBack, g_TitleBackWidth, g_TitleBackHeight);
	LoadImage("date_back", g_txDateBack, g_DateBackWidth, g_DateBackHeight);
	LoadImage("box_inbox", g_txBoxInbox, g_BoxInboxWidth, g_BoxInboxHeight);
	LoadImage("box_outbox", g_txBoxOutbox, g_BoxOutboxWidth, g_BoxOutboxHeight);
	LoadImage("box_draft", g_txBoxDraft, g_BoxDraftWidth, g_BoxDraftHeight);
	LoadImage("box_queue", g_txBoxQueue, g_BoxQueueWidth, g_BoxQueueHeight);

	// The icons of a mail
	LoadImage("A01", g_txA01, g_AWidth, g_AHeight);
	LoadImage("A03", g_txA03);
	LoadImage("A05", g_txA05);
	LoadImage("A07", g_txA07);
	LoadImage("A09", g_txA09);
	LoadImage("A11", g_txA11);
	LoadImage("A13", g_txA13);
	LoadImage("A15", g_txA15);
	SystemCommand(SYSCMD_BUSY, 0);
}

Shutdown()
{
	SetSystemParam(SYS_PADHELP, 0);
	AnimColor(g_objBg, 1.0, 1.0, 1.0, 0.0, float(400), 0.0, ANIM_FUNC_LINEAR);

	// Wait for the fade
	for(;;) {
		sleep;
		if(ANIM_DONE == AnimGetState(g_objBg, ANIM_COLOR)) {
			break;
		}
	}

	// Wait for the page to go
	while(IsValidObject(g_objPage)) {
		sleep;
	}
	Destroy(Scene(0));
}

RunGblMenu()
{
	g_iGblMenu = GetPubVar(g_objGbl, "g_iGblMenu");
	HideGbl();

	// The page of the item, unless the current one stays
	if(g_iGblMenu == GetItemIndex("GBL_ITEM", "MAILER_GBL_NEW")) {
		if(ConfirmLeave(0)) {
			return;
		}
		HideAll();
		ShowWrite(WRITE_NEW);
	} else if(g_iGblMenu == GetItemIndex("GBL_ITEM", "MAILER_GBL_ADDR")) {
		if(ConfirmLeave(0)) {
			return;
		}
		HideAll();
		ShowAddr(0, 0, ADDR_MODE_BOOK);
	} else if(g_iGblMenu == GetItemIndex("GBL_ITEM", "MAILER_GBL_REFRESH")) {
		if(ConfirmLeave(0)) {
			return;
		}
		HideAll();
		ShowRefresh();
	} else if(g_iGblMenu == GetItemIndex("GBL_ITEM", "MAILER_GBL_SETTINGS")) {
		if(ConfirmLeave(0)) {
			return;
		}
		HideAll();
		ShowSet(1);
	} else if(g_iGblMenu == GetItemIndex("GBL_ITEM", "MAILER_GBL_SORT")) {
		if(ConfirmLeave(0)) {
			return;
		}
		HideAll();
		ShowSort(0);
	} else if(g_iGblMenu == GetItemIndex("GBL_ITEM", "MAILER_GBL_FINISH")) {
		if(ConfirmLeave(1)) {
			return;
		}
		if(AskQuit(ANSWER_NO, g_objFocus, g_objPage)) {
			HideAll();
			g_bQuit = 1;
		} else { // back to the page
			SendMessage(g_objPage, TAG("FOCS"), TAG("IN"), 0, 0, 0);
			SendMessage(g_objPage, TAG("BLNK"), TAG("IN"), 0, 0, 0);
		}
	}
}

// Asks about the mail being written; returns 1 if the page stays or the mailer quits
ConfirmLeave(reopen)
{
	if(g_objPage == g_objWrite) {
		if(GetPubVar(g_objPage, "g_revert")) { // the mail was changed
			new error;
			new index;
			new answer = AskSaveDraft(ANSWER_NO, g_objFocus, g_objPage, error, index);
			if(DRAFT_STAY != answer) {
				SendMessage(g_objPage, TAG("ACT"), TAG("BSET"), 0, 0, 0); // the page sends the mail here
				wait_message(TAG("ACWT"));
				if(error == ERR_NOSPACE) {
					HideAll();
					g_bQuit = 1;
					return 1;
				}

				if(reopen) { // a page for the question to quit
					if(answer == DRAFT_DROPPED) {
						HideAll();
						g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_WRITE);
						ReturnToList(0);
					} else { // the draft just saved
						HideAll();
						get_message_line(g_iDraftTop, g_iDraftLine, FOLDER_DRAFT, index, 0, 0);
						ShowList(FOLDER_DRAFT, 0);
					}
				}
			} else {
				SendMessage(g_objPage, TAG("BLNK"), TAG("IN"), 0, 0, 0);
				SendMessage(g_objPage, TAG("FOCS"), TAG("IN"), 0, 0, 0);
				return 1;
			}
		}
	} else if(g_objPage == g_objAddr && IsAddrPick()) { // picking an address for the mail
		if(g_bWriteEdited) {
			new error;
			new index;
			new answer = AskSaveDraft(ANSWER_NO, g_objFocus, g_objPage, error, index);
			if(DRAFT_STAY != answer) {
				if(error == ERR_NOSPACE) {
					HideAll();
					g_bQuit = 1;
					return 1;
				}

				if(reopen) {
					if(answer == DRAFT_DROPPED) {
						HideAll();
						g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_WRITE);
						ReturnToList(0);
					} else {
						HideAll();
						get_message_line(g_iDraftTop, g_iDraftLine, FOLDER_DRAFT, index, 0, 0);
						ShowList(FOLDER_DRAFT, 0);
					}
				}
			} else {
				SendMessage(g_objPage, TAG("BLNK"), TAG("IN"), 0, 0, 0);
				SendMessage(g_objPage, TAG("FOCS"), TAG("IN"), 0, 0, 0);
				return 1;
			}
		}
	} else if(g_objPage == g_objSetEdit) {
		if(g_iSetMenu == GetItemIndex("SET_ITEM", "MAILER_SET_FOUND")) {
			SendMessage(g_objPage, TAG("ACT"), TAG("SCHK"), 0, 0, 0);
			wait_message(TAG("ACWT"));
			if(GetPubVar(g_objPage, "g_setchk")) { // a basic setting is missing
				ShowMessage("msgmailer_dlg_set_basic_warn", g_objFocus, g_objPage);
			}
		}
	}

	return 0;
}

RunOptMenu()
{
	new items[12][16];

	GetItemIds("OPT_ITEM", items);
	if(!strcmp("MAILER_OPT_ADDR_ADD", items[g_iOptMenu])) {
		AskAddAddress(ANSWER_YES, g_objFocus, g_objPage);
	} else if(!strcmp("MAILER_OPT_ADDR_REF", items[g_iOptMenu])) {
		if(g_objPage == g_objWrite) {
			SaveWriteState();
			SendMessage(g_objPage, TAG("ACT"), TAG("BSET"), 0, 0, 0);
			wait_message(TAG("ACWT"));
		}
		HideAll();
		ShowAddr(0, 0, ADDR_MODE_PICK);
	} else if(!strcmp("MAILER_OPT_INFOMATION", items[g_iOptMenu])) {
		HideAll();
		ShowInfo();
	} else if(!strcmp("MAILER_OPT_LOCK", items[g_iOptMenu])) {
		if(!g_OptDele) { // locked: unlock it
			SendMessage(g_objPage, TAG("ACT"), TAG("LOCK"), 0, 0, 0);
			wait_message(TAG("ACWT"));
			ShowMessage("msgmailer_dlg_unlock", g_objFocus, g_objPage);
		} else {
			SendMessage(g_objPage, TAG("ACT"), TAG("LOCK"), 0, 0, 0);
			wait_message(TAG("ACWT"));
			ShowMessage("msgmailer_dlg_lock", g_objFocus, g_objPage);
		}
	} else if(!strcmp("MAILER_OPT_LOUPE", items[g_iOptMenu])) {
		SendMessage(g_objPage, TAG("ACT"), TAG("LOUP"), 0, 0, 0);
		wait_message(TAG("ACWT"));
		SetPubVar(g_objPage, "g_active", 1); // ToggleLoupe has taken it
	} else if(!strcmp("MAILER_OPT_DELE", items[g_iOptMenu])) {
		if(!g_OptDele) { // locked mails stay
			ShowMessage("msgmailer_dlg_delete_lock", g_objFocus, g_objPage);
		} else {
			new result = ConfirmAction(TAG("DELE"), "msgmailer_dlg_delete", "msgmailer_dlg_delete_ok", ANSWER_NO,
					g_objFocus, g_objPage);
			if(result == CONFIRM_NOSPACE) {
				HideAll();
				g_bQuit = 1;
				return;
			}
			if(ANSWER_YES == result) {
				if(g_objPage == g_objRead) {
					HideAll();
					ShowList(0, 1);
				}
			}
		}
	} else if(!strcmp("MAILER_OPT_REWRITE", items[g_iOptMenu])) {
		HideAll();
		ShowWrite(WRITE_REWRITE);
	} else if(!strcmp("MAILER_OPT_REPLY", items[g_iOptMenu])) {
		HideAll();
		ShowWrite(WRITE_REPLY);
	} else if(!strcmp("MAILER_OPT_FWD", items[g_iOptMenu])) {
		HideAll();
		ShowWrite(WRITE_FORWARD);
	} else if(!strcmp("MAILER_OPT_SEND", items[g_iOptMenu])) {
		SendMail();
	} else if(!strcmp("MAILER_OPT_ADDR_DELE", items[g_iOptMenu])) {
		ConfirmAction(TAG("ADEL"), "msgmailer_dlg_addredit_delete", "msgmailer_dlg_addredit_delete_ok", ANSWER_NO,
				g_objFocus, g_objPage);
	} else if(!strcmp("MAILER_OPT_ADDR_NEW", items[g_iOptMenu])) {
		if(mx_CountAddr() >= MAX_ADDR) {
			ShowMessage("msgmailer_dlg_addredit_add_full", g_objFocus, g_objPage);
		} else {
			HideAll();
			ShowAddrEdit(AEDIT_NEW);
		}
	}
}

// Opens what the selected item leads to
OnCircle()
{
	if(g_objPage == g_objList && GetPubVar(g_objPage, "g_count")) {
		sndSePlay(SE_DECIDE);
		HideAll();
		if(g_iFolder == FOLDER_DRAFT) { // drafts open for writing
			ShowWrite(WRITE_REWRITE);
		} else {
			ShowRead(1);
		}
	} else if(g_objPage == g_objAddr && GetPubVar(g_objPage, "g_count")) {
		sndSePlay(SE_DECIDE);
		HideAll();
		if(!IsAddrPick()) {
			if(mx_CountAddr()) {
				ShowAddrEdit(AEDIT_CHANGE);
			} else {
				ShowAddrEdit(AEDIT_NEW);
			}
		} else {
			g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_ADDR_PICK);
			ShowWrite(WRITE_ADD_ADDR);
		}
	} else if(g_objPage == g_objWrite && GetPubVar(g_objPage, "g_iIndex") == GetPubVar(g_objPage, "g_iSend")) {
		SendMail();
	} else if(g_objPage == g_objSet) {
		sndSePlay(SE_DECIDE);
		HideAll();
		ShowSetEdit(g_iSetMenu, SEDIT_FROM_MENU, 0, 0);
	} else if(g_objPage == g_objSetEdit && !GetPubVar(g_objPage, "g_chkskb")) { // not one the page edits itself
		g_iSetEditItem = GetPubVar(g_objPage, "g_iSetMenu");
		new part_args[64];
		SendMessage(g_objPage, TAG("ACT"), TAG("PART"), 0, 0, 0); // the arguments of its editor
		WaitRecvMessageStr(TAG("ACWT"), part_args, 64);
		sndSePlay(SE_DECIDE);
		HideAll();
		ShowPart(part_args, g_iSetMenu, g_iSetEditItem);
	} else if(g_objPage == g_objPart) {
		g_iPartSelect = GetPubVar(g_objPage, "g_select");
		sndSePlay(SE_DECIDE);
		HideAll();
		ShowSetEdit(g_iSetMenu, SEDIT_FROM_PART, g_iSetEditItem, g_iPartSelect);
	} else if(g_objPage == g_objInterval) {
		new part_args[64];
		{
			new label[8];
			new unit_text[8];
			new unit_fmt[8];
			new value_text[8];
			new new_text[8];
			new old_text[8];
			new old_interval;
			new new_interval = GetPubVar(g_objPage, "g_select");
			get_tag_attr("TEXT", "msgmailer_set_item_recv_check_interval", "value", label, 8);
			get_tag_attr("TEXT", "msgmailer_set_item_recv_check_interval_2", "value", unit_text, 8);
			replace_all(unit_fmt, unit_text, "%CHKINTV", "%d", 8);
			sprintf(value_text, unit_fmt, new_interval);
			sprintf(new_text, "%s %s", label, value_text);
			mx_GetPref("INTERVAL", old_interval);
			sprintf(value_text, unit_fmt, old_interval);
			sprintf(old_text, "%s %s", label, value_text);

			// The editor shows the new interval
			replace_all(part_args, g_szPartArgs, old_text, new_text, 64);
			mx_SetPref("INTERVAL", new_interval);
			mx_Restart(); // the checks start again
		}

		sndSePlay(SE_DECIDE);
		HideAll();
		ShowPart(part_args, g_iSetMenu, g_iSetEditItem);
	} else if(g_objPage == g_objSort) {
		sndSePlay(SE_DECIDE);
		HideAll();
		ShowSortEdit();
	} else if(g_objPage == g_objSortEdit) {
		sndSePlay(SE_DECIDE);
		g_bSortApply = 1;
		HideAll();
		if(g_iSortError == ERR_NOSPACE) {
			ShowMessage("msgmailer_dlg_sort_nospace", g_objFocus, Self());
			g_bQuit = 1;
			return;
		}
		g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_SORT_EDIT);
		ShowSort(1);
	} else if(g_objPage == g_objRefresh) {
		if(RunRefresh()) {
			return;
		}
	}
}

// Asks to quit on the list, goes back on the other pages
OnCross()
{
	if(g_objPage == g_objList) {
		if(AskQuit(ANSWER_NO, g_objFocus, g_objPage)) {
			HideAll();
			g_bQuit = 1;
		} else {
			SendMessage(g_objPage, TAG("FOCS"), TAG("IN"), 0, 0, 0);
			SendMessage(g_objPage, TAG("BLNK"), TAG("IN"), 0, 0, 0);
		}
	} else if(g_objPage == g_objRead) {
		sndSePlay(SE_CANCEL);
		HideAll();
		ShowList(0, 1);
	} else if(g_objPage == g_objWrite && GetPubVar(g_objPage, "g_active")) {
		LeaveWrite();
	} else if(g_objPage == g_objInfo) {
		sndSePlay(SE_CANCEL);
		HideAll();
		g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_INFO);
		ReturnToList(1);
	} else if(g_objPage == g_objAddr) {
		sndSePlay(SE_CANCEL);
		HideAll();
		if(g_iAddrMode == ADDR_MODE_PICK) {
			g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_ADDR);
			ShowWrite(WRITE_RETURN);
		} else {
			ShowList(0, 1);
		}
	} else if(g_objPage == g_objAddrEdit) {
		LeaveAddrEdit();
	} else if(g_objPage == g_objSet) {
		sndSePlay(SE_CANCEL);
		HideAll();
		g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_SET);
		ReturnToList(1);
	} else if(g_objPage == g_objSetEdit) {
		sndSePlay(SE_CANCEL);

		// Warn about missing basic settings
		if(g_iSetMenu == GetItemIndex("SET_ITEM", "MAILER_SET_FOUND")) {
			SendMessage(g_objPage, TAG("ACT"), TAG("SCHK"), 0, 0, 0);
			wait_message(TAG("ACWT"));
			if(GetPubVar(g_objPage, "g_setchk")) {
				ShowMessage("msgmailer_dlg_set_basic_warn", g_objFocus, g_objPage);
			}
		}

		HideAll();
		g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_SET_EDIT);
		if(g_iSetEditFrom == SEDIT_FROM_BOOT) {
			ShowList(0, 1);
		} else {
			ShowSet(0);
		}
	} else if(g_objPage == g_objPart) {
		sndSePlay(SE_CANCEL);
		HideAll();
		g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_SET_PART);
		ShowSetEdit(g_iSetMenu, SEDIT_FROM_MENU, g_iSetEditItem, 0);
	} else if(g_objPage == g_objInterval) {
		sndSePlay(SE_CANCEL);
		HideAll();
		ShowPart(g_szPartArgs, g_iSetMenu, g_iSetEditItem);
	} else if(g_objPage == g_objSort) {
		sndSePlay(SE_CANCEL);
		HideAll();
		g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_SORT);
		ReturnToList(1);
	} else if(g_objPage == g_objSortEdit) {
		sndSePlay(SE_CANCEL);
		g_bSortApply = 0;
		HideAll();
		g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_SORT_EDIT);
		ShowSort(1);
	} else if(g_objPage == g_objRefresh) {
		sndSePlay(SE_CANCEL);
		HideAll();
		g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_REFRESH);
		ReturnToList(1);
	}
}

// The options, or the interval of the mail check
OnTriangle()
{
	if(g_objPage == g_objAddr && !IsAddrPick()) {
		sndSePlay(SE_DIALOG_OPEN);
		SetPubVar(g_objPage, "g_active", 0);
		ShowOpt(OptBit("MAILER_OPT_ADDR_DELE") | OptBit("MAILER_OPT_ADDR_NEW"), SCREEN_ADDR);
	} else if(g_objPage == g_objWrite) {
		SaveWriteState();
		if(g_iWriteItem == GetItemIndex("WRITE_ITEM", "MAILER_WRITE_TO")) { // only on the recipients
			sndSePlay(SE_DIALOG_OPEN);
			SetPubVar(g_objPage, "g_active", 0);
			ShowOpt(OptBit("MAILER_OPT_ADDR_REF"), SCREEN_WRITE);
		}
	} else if(g_objPage == g_objList) {
		SetPubVar(g_objPage, "g_active", 0);
		FetchLines();
		if(GetPubVar(g_objPage, "g_count")) {
			sndSePlay(SE_DIALOG_OPEN);

			// The items of each folder
			if(FOLDER_INBOX == g_iFolder) {
				ShowOpt(OptBit("MAILER_OPT_ADDR_ADD") | OptBit("MAILER_OPT_LOCK") | OptBit("MAILER_OPT_REPLY")
						| OptBit("MAILER_OPT_FWD") | OptBit("MAILER_OPT_INFOMATION") | OptBit("MAILER_OPT_DELE"),
						SCREEN_LIST);
			} else if(g_iFolder == FOLDER_OUTBOX) {
				ShowOpt(OptBit("MAILER_OPT_REWRITE") | OptBit("MAILER_OPT_LOCK") | OptBit("MAILER_OPT_FWD")
						| OptBit("MAILER_OPT_INFOMATION") | OptBit("MAILER_OPT_DELE"),
						SCREEN_LIST);
			} else if(g_iFolder == FOLDER_DRAFT) {
				ShowOpt(OptBit("MAILER_OPT_LOCK") | OptBit("MAILER_OPT_INFOMATION") | OptBit("MAILER_OPT_DELE"),
						SCREEN_LIST);
			} else if(g_iFolder == FOLDER_QUEUE) {
				ShowOpt(OptBit("MAILER_OPT_SEND") | OptBit("MAILER_OPT_REWRITE") | OptBit("MAILER_OPT_LOCK")
						| OptBit("MAILER_OPT_INFOMATION") | OptBit("MAILER_OPT_DELE"),
						SCREEN_LIST);
			}
		} else { // an empty folder has no options
			SetPubVar(g_objPage, "g_active", 1);
		}
	} else if(g_objPage == g_objRead) {
		SetPubVar(g_objPage, "g_active", 0);
		FetchLines();
		if(GetPubVar(g_objPage, "g_count")) {
			sndSePlay(SE_DIALOG_OPEN);

			// The same, with the loupe
			if(FOLDER_INBOX == g_iFolder) {
				ShowOpt(OptBit("MAILER_OPT_ADDR_ADD") | OptBit("MAILER_OPT_LOCK") | OptBit("MAILER_OPT_LOUPE")
						| OptBit("MAILER_OPT_REPLY") | OptBit("MAILER_OPT_FWD") | OptBit("MAILER_OPT_INFOMATION")
						| OptBit("MAILER_OPT_DELE"),
						SCREEN_LIST);
			} else if(g_iFolder == FOLDER_OUTBOX) {
				ShowOpt(OptBit("MAILER_OPT_REWRITE") | OptBit("MAILER_OPT_LOCK") | OptBit("MAILER_OPT_LOUPE")
						| OptBit("MAILER_OPT_FWD") | OptBit("MAILER_OPT_INFOMATION") | OptBit("MAILER_OPT_DELE"),
						SCREEN_LIST);
			} else if(g_iFolder == FOLDER_DRAFT) {
				ShowOpt(OptBit("MAILER_OPT_LOCK") | OptBit("MAILER_OPT_LOUPE") | OptBit("MAILER_OPT_INFOMATION")
						| OptBit("MAILER_OPT_DELE"),
						SCREEN_LIST);
			} else if(g_iFolder == FOLDER_QUEUE) {
				ShowOpt(OptBit("MAILER_OPT_SEND") | OptBit("MAILER_OPT_REWRITE") | OptBit("MAILER_OPT_LOCK")
						| OptBit("MAILER_OPT_LOUPE") | OptBit("MAILER_OPT_INFOMATION") | OptBit("MAILER_OPT_DELE"),
						SCREEN_LIST);
			}
		} else {
			SetPubVar(g_objPage, "g_active", 1);
		}
	} else if(g_objPage == g_objPart) {
		if(g_iSetMenu == GetItemIndex("SET_ITEM", "MAILER_SET_RECEPT")) {
			if(g_iSetEditItem == GetItemIndex("SEDIT_RECEPT_ITEM", "MAILER_SEDIT_RECEPT_CHECK")) {
				g_iPartSelect = GetPubVar(g_objPage, "g_select");
				if(g_iPartSelect == GetItemIndex("SEDIT_RECEPT_CHECK_ITEM", "MAILER_SEDIT_RECEPT_INTERVAL")) {
					sndSePlay(SE_DECIDE);
					HideAll();
					ShowInterval();
					return;
				}
			}
		}
	}
}

// Saves the address and goes back to the book
LeaveAddrEdit()
{
	new result;

	// Check the address
	SendMessage(g_objPage, TAG("ACT"), TAG("ACHK"), 0, 0, 0);
	WaitRecvMessage(TAG("ACWT"), result);
	if(result == AEDIT_CHECK_EMPTY) {
		HideAll();
		g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_ADDR_EDIT);
		ShowAddr(g_iAddrTop, g_iAddrLine, ADDR_MODE_BOOK);
		return;
	}

	if(result == AEDIT_CHECK_NOADDR) {
		ShowMessage("msgmailer_dlg_addredit_add_noadd", g_objFocus, g_objPage);
		return;
	}
	if(result == AEDIT_CHECK_EXISTS) {
		new answer = AskYesNo("msgmailer_dlg_addredit_add_exist", ANSWER_NO, g_objFocus, g_objPage);
		if(ANSWER_YES == answer) {
			g_iAddrEditMode = AEDIT_OVERWRITE;
		} else {
			if(answer == ANSWER_NO) { // drop the new address
				HideAll();
				g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_ADDR_EDIT);
				ShowAddr(g_iAddrTop, g_iAddrLine, ADDR_MODE_BOOK);
				return;
			}

			// Cancelled: back to the editor
			SendMessage(g_objPage, TAG("BLNK"), TAG("IN"), 0, 0, 0);
			SendMessage(g_objPage, TAG("FOCS"), TAG("IN"), 0, 0, 0);
			return;
		}
	}

	new line;
	new top;

	// Save it, by the mode of the editor
	if(AEDIT_CHANGE == g_iAddrEditMode) {
		SendMessage(g_objPage, TAG("ACT"), TAG("AEDT"), 0, 0, 0);
		wait_message(TAG("ACWT"));
		line = g_iAddrLine;
		top = g_iAddrTop;
	} else if(g_iAddrEditMode == AEDIT_NEW) {
		SendMessage(g_objPage, TAG("ACT"), TAG("ANEW"), 0, 0, 0);
		wait_message(TAG("ACWT"));
		line = top = 0;
	} else if(g_iAddrEditMode == AEDIT_OVERWRITE) {
		new index;
		SendMessage(g_objPage, TAG("ACT"), TAG("AORW"), 0, 0, 0);
		WaitRecvMessage(TAG("ACWT"), index);
		get_address_line(top, line, index); // where it is now
	}

	sndSePlay(SE_CANCEL);
	HideAll();
	g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_ADDR_EDIT);
	ShowAddr(top, line, ADDR_MODE_BOOK);
}

LeaveWrite()
{
	if(GetPubVar(g_objPage, "g_revert")) { // the mail was changed
		new error;
		new index;
		new answer = AskSaveDraft(ANSWER_NO, g_objFocus, g_objPage, error, index);
		if(DRAFT_STAY != answer) {
			if(error == ERR_NOSPACE) {
				HideAll();
				g_bQuit = 1;
			} else if(answer == DRAFT_DROPPED) {
				HideAll();
				g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_WRITE);
				ReturnToList(1);
			} else {
				HideAll();
				get_message_line(g_iDraftTop, g_iDraftLine, FOLDER_DRAFT, index, 0, 0);
				ShowList(FOLDER_DRAFT, 1);
			}
		} else { // back to the page
			SendMessage(g_objPage, TAG("BLNK"), TAG("IN"), 0, 0, 0);
			SendMessage(g_objPage, TAG("FOCS"), TAG("IN"), 0, 0, 0);
		}
	} else {
		sndSePlay(SE_CANCEL);
		HideAll();
		g_iScreenHist = g_iScreenHist ^ ScreenBit(SCREEN_WRITE);
		ReturnToList(1);
	}
}

// Sends the mail, then opens the outbox, or the queue if it was not sent
SendMail()
{
	new ready;

	SendMessage(g_objPage, TAG("ACT"), TAG("SDCK"), 0, 0, 0);
	WaitRecvMessage(TAG("ACWT"), ready);
	if(ready) { // it has a recipient
		new error;
		new index;
		new result;
		result = ConfirmTransfer(TAG("SEND"), "msgmailer_dlg_send", "msgmailer_dlg_send_prog", "msgmailer_dlg_send_ok",
				"msgmailer_dlg_send_cancel", "msgmailer_dlg_send_cancel_ok", ANSWER_NO, g_objFocus, g_objPage, error,
				index);
		if(result == TRANSFER_ENDED) {
			if(0 == error) {
				HideAll();
				get_message_line(g_iOutboxTop, g_iOutboxLine, FOLDER_OUTBOX, index, 0, 0);
				ShowList(FOLDER_OUTBOX, 1);
			} else if(error == ERR_NOSPACE) {
				HideAll();
				g_bQuit = 1;
			} else { // not sent
				HideAll();
				get_message_line(g_iQueueTop, g_iQueueLine, FOLDER_QUEUE, index, 0, 0);
				ShowList(FOLDER_QUEUE, 1);
			}
		} else if(result == TRANSFER_CANCELLED) {
			HideAll();
			get_message_line(g_iQueueTop, g_iQueueLine, FOLDER_QUEUE, index, 0, 0);
			ShowList(FOLDER_QUEUE, 1);
		}
	} else {
		ShowMessage("msgmailer_dlg_send_noto", g_objFocus, g_objPage);
	}
}

// Returns 1 when the disk is full
RunRefresh()
{
	SendMessage(g_objPage, TAG("DLG"), TAG("IN"), 0, 0, 0); // a dialog is open
	new items[2][16];
	GetItemIds("REFRESH_ITEM", items);
	new item = GetPubVar(g_objPage, "g_iLine");
	if(!strcmp(items[item], "MAILER_REFRESH_RECV")) {
		g_iInboxMsgNo = mx_Line2MsgNum(FOLDER_INBOX, g_iInboxLine + g_iInboxTop); // to find it again after
		{
			new error;
			new count;
			RunTransfer(TAG("RECV"), "msgmailer_dlg_recv_prog", "msgmailer_dlg_recv_done", "msgmailer_dlg_recv_cancel",
					"msgmailer_dlg_recv_cancel_ok", ANSWER_NO, g_objFocus, g_objPage, error, count);
			if(count) {
				g_bTransferred = 1;
			}
			if(error == ERR_NOSPACE) {
				HideAll();
				g_bQuit = 1;
				return 1;
			}
		}

		if(g_bTransferred) {
			new index;
			{
				// The inbox stays on the same mail
				new old_line = g_iInboxLine;
				index = mx_MsgNum2Line(FOLDER_INBOX, g_iInboxMsgNo);
				get_message_line(g_iInboxTop, g_iInboxLine, FOLDER_INBOX, index, 1, old_line);
			}
			SelectFolderLine();
		}
	} else if(!strcmp(items[item], "MAILER_REFRESH_SEND")) {
		g_iOutboxMsgNo = mx_Line2MsgNum(FOLDER_OUTBOX, g_iOutboxLine + g_iOutboxTop); // to find it again after
		g_iQueueMsgNo = mx_Line2MsgNum(FOLDER_QUEUE, g_iQueueLine + g_iQueueTop);
		{
			new error;
			new count;
			RunTransfer(TAG("SEND"), "msgmailer_dlg_send_prog", "msgmailer_dlg_send_done", "msgmailer_dlg_send_cancel",
					"msgmailer_dlg_send_cancel_ok", ANSWER_NO, g_objFocus, g_objPage, error, count);
			if(count) {
				g_bTransferred = 1;
			}
			if(error == ERR_NOSPACE) {
				HideAll();
				g_bQuit = 1;
				return 1;
			}
		}

		if(g_bTransferred) {
			new index;
			{
				// The outbox and the queue stay on the same mails
				new old_line = g_iOutboxLine;
				index = mx_MsgNum2Line(FOLDER_OUTBOX, g_iOutboxMsgNo);
				get_message_line(g_iOutboxTop, g_iOutboxLine, FOLDER_OUTBOX, index, 1, old_line);
			}
			{
				new old_line = g_iQueueLine;
				index = mx_MsgNum2Line(FOLDER_QUEUE, g_iQueueMsgNo);
				get_message_line(g_iQueueTop, g_iQueueLine, FOLDER_QUEUE, index, 1, old_line);
			}
			SelectFolderLine();
		}
	}

	SendMessage(g_objPage, TAG("DLG"), TAG("OUT"), 0, 0, 0);
	return 0;
}
