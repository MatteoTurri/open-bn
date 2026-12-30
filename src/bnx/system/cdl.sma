// /opt0/bn/script/system/cdl.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The DNAS download page: downloads, installs and authenticates the first entry of the queue

#include <core>
#include <bn>

#pragma dynamic 1280

// Fields of a queue entry
const CDL_TITLE = 3;
const CDL_NEXTREF = 14;
const CDL_PAT_NAME = 20; // where it is installed
const CDL_THUMBNAIL = 22;
const CDL_JUMP_FLAG = 24;

// What follows the install, the jump flag
const JUMP_GAME_CHANNEL = 0;
const JUMP_MOVIE_CHANNEL = 1;
const JUMP_BOOT = 2; // starts the game
const JUMP_NONE = 3;

// States of instGetStatus
const INST_DONE = 3;
const INST_ERROR = 4;

// Results of cdlCheckSync, 0 while it runs
const CHECK_OK = 1;
const CHECK_SAME_VERSION = -100;  // already installed
const CHECK_LOWER_VERSION = -101; // a newer one is installed
const CHECK_SAME_INSTALL = -200;  // never set, as the next
const CHECK_LOWER_INSTALL = -201;
const CHECK_NO_SPACE_DL = -300;   // no room to download
const CHECK_NO_SPACE_PAT = -301;  // no room for its partition
const CHECK_NO_SPACE_INST = -302; // no room to install

// States of cdlGetStatus, 1 while it downloads; below 0 an error
const DL_DONE = 5;
const DL_ABORTED = 6;
const DL_ERR_LENGTH = -10004;     // not as long as its Content-Length
const DL_ERR_HTTP_LENGTH = -1015; // the same, from the HTTP library

const AUTH_NO_DATA = -27951; // the title has no DNAS data

// Units of format_size
const UNIT_KB = 0;
const UNIT_MB = 1;

forward Float:get_install_progress(size, done_size, trailer, trailer_done);

#include "wait.inc"

#include "tag.inc"

#include <float>

#include "imgsync.inc"

is_packed(str[])
{
	return str[0] <= 0 || str[0] > 255; // a packed string has more in a cell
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

#include "xmlsync.inc"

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

// In KB or, from 10000 KB, in MB
format_size(dest[], bytes, kb_id[], mb_id[])
{
	new kb = bytes / 1024;
	new mb = bytes / 1048576;
	new unit;
	new amount;

	if(0 == bytes) {
		unit = UNIT_KB;
		amount = 0;
	} else if(0 < bytes && kb < 1) { // less than 1 KB counts as 1
		unit = UNIT_KB;
		amount = 1;
	} else if(kb < 10000) {
		unit = UNIT_KB;
		amount = kb;
	} else {
		unit = UNIT_MB;
		amount = mb;
	}
	new unit_text[32];
	switch(unit) {
		case UNIT_KB: {
			get_tag_attr("TEXT", kb_id, "value", unit_text, 32);
		}
		case UNIT_MB: {
			get_tag_attr("TEXT", mb_id, "value", unit_text, 32);
		}
	}

	sprintf(dest, "%d %s", amount, unit_text);
}

#include "focus.inc"

#include "misc.inc"

#include "dom.inc"

#include "sysconf.inc"

new g_dialog_args[128];
new g_msg[128];

// Texts for g_msg and the buttons
new g_text1[32];
new g_text2[32];
new g_text3[32];
new g_text4[32];
new g_text5[32];

show_message_nofocus(msg[])
{
	sprintf(g_dialog_args, "msg=%s", msg);
	new dialog = CreateNull(Disp2D(0));
	SetPos(dialog, 320.0, 224.0, 0.0, 0);
	SetOptionI(dialog, TAG("ZSRT"), ZSORT_OVERLAY);
	AttachScript(dialog, _, "confirm_d", g_dialog_args);
	SetPubVar(dialog, "manager", Self());
	while(SCRIPT_FINISHED != ScriptState(dialog)) {
		sleep;
	}
	Destroy(dialog);
}

// Leaves msg on the screen
show_moment(msg[])
{
	sprintf(g_dialog_args, "msg=%s", msg);
	new dialog = CreateNull(Disp2D(0));
	SetPos(dialog, 320.0, 224.0, 0.0, 0);
	AttachScript(dialog, _, "confirm_moment", g_dialog_args);
	SetPubVar(dialog, "manager", Self());
	while(SCRIPT_FINISHED != ScriptState(dialog)) {
		sleep;
	}
}

// Asks with an image; 0 is yes
ask_yes_no_notice(msg[], yes[], no[], focus)
{
	new dialog = CreateNull(Disp2D(0));

	SetPos(dialog, 320.0, 224.0, 0.0, 0);
	sprintf(g_dialog_args, "msg=%s;yes=%s;no=%s", msg, yes, no);
	AttachScript(dialog, _, "confirm_yesno2", g_dialog_args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", focus);
	SetPubVar(dialog, "select", 0);
	while(SCRIPT_FINISHED != ScriptState(dialog)) {
		sleep;
	}
	new answer = GetPubVar(dialog, "select");
	Destroy(dialog);
	switch(answer) {
		case -1: { // cross
			answer = 1;
		}
		case 0: {
			answer = 0;
		}
		case 1: {
			answer = 1;
		}
	}

	return answer;
}

#include "string.inc"

// Reboots into the disc of an installed game
boot_game_disc(path[], boot[])
{
	new plain[4][32]; // keys, command, disc path, game path
	new encoded[4][64];
	new len;
	new cipher[256];
	new i;
	new result = -1;
	new disc_type;

	sprintf(plain[3], path);

	// Which disc is in the drive
	disc_type = get_cdvd_type();
	switch(disc_type) {
		case CDVD_NO_DISC: {
			get_tag_attr("TEXT", "msggame_exechdd_disc", "value", g_text1, 32);
			get_tag_attr("TEXT", "msggame_execdisc_insertdisc", "value", g_text2, 32);
			sprintf(g_msg, "%s\n%s", g_text1, g_text2);
			show_message_nofocus(g_msg);
			return -1;
		}
		case CDVD_DETECTING: {
			get_tag_attr("TEXT", "msggame_detecting_disc1", "value", g_text1, 32);
			get_tag_attr("TEXT", "msggame_detecting_disc2", "value", g_text2, 32);
			get_tag_attr("TEXT", "msggame_detecting_disc3", "value", g_text3, 32);
			sprintf(g_msg, "%s\n%s\n%s", g_text1, g_text2, g_text3);
			show_message_nofocus(g_msg);
			return -1;
		}
		case CDVD_PS2_CD: {
			plain[1] = "BootPs2Cd";
			result = err10003(plain[2]); // reads the boot path of the disc
		}
		case CDVD_PS2_CDDA: {
			plain[1] = "BootPs2Cd";
			result = err10003(plain[2]);
		}
		case CDVD_PS2_DVD: {
			plain[1] = "BootPs2Dvd";
			result = err10004(plain[2]);
		}
		default: {
			get_tag_attr("TEXT", "msggame_execdisc_wrongdisc", "value", g_text1, 32);
			sprintf(g_msg, "%s", g_text1);
			show_message_nofocus(g_msg);
			return -1;
		}
	}

	// The drive again, after the reading
	disc_type = get_cdvd_type();
	switch(disc_type) {
		case CDVD_NO_DISC: {
			get_tag_attr("TEXT", "msggame_exechdd_disc", "value", g_text1, 32);
			get_tag_attr("TEXT", "msggame_execdisc_insertdisc", "value", g_text2, 32);
			sprintf(g_msg, "%s\n%s", g_text1, g_text2);
			show_message_nofocus(g_msg);
			return -1;
		}
		case CDVD_DETECTING: {
			get_tag_attr("TEXT", "msggame_detecting_disc1", "value", g_text1, 32);
			get_tag_attr("TEXT", "msggame_detecting_disc2", "value", g_text2, 32);
			get_tag_attr("TEXT", "msggame_detecting_disc3", "value", g_text3, 32);
			sprintf(g_msg, "%s\n%s\n%s", g_text1, g_text2, g_text3);
			show_message_nofocus(g_msg);
			return -1;
		}
		case CDVD_PS2_CD: {
			if(result < 0) { // not readable
				if(0 != err10034()) { // an update disc
					get_tag_attr("TEXT", "msggame_execdisc_wrongdisc", "value", g_text1, 32);
					sprintf(g_msg, "%s", g_text1);
					show_message_nofocus(g_msg);
					return -1;
				}
				get_tag_attr("TEXT", "msggame_execdisc_loadingfail", "value", g_text1, 32);
				sprintf(g_msg, "%s", g_text1);
				show_message_nofocus(g_msg);
				return -1;
			}
		}
		case CDVD_PS2_CDDA: {
			if(result < 0) {
				get_tag_attr("TEXT", "msggame_execdisc_loadingfail", "value", g_text1, 32);
				sprintf(g_msg, "%s", g_text1);
				show_message_nofocus(g_msg);
				return -1;
			}
		}
		case CDVD_PS2_DVD: {
			if(result < 0) {
				get_tag_attr("TEXT", "msggame_execdisc_loadingfail", "value", g_text1, 32);
				sprintf(g_msg, "%s", g_text1);
				show_message_nofocus(g_msg);
				return -1;
			}
		}
		default: {
			get_tag_attr("TEXT", "msggame_execdisc_wrongdisc", "value", g_text1, 32);
			sprintf(g_msg, "%s", g_text1);
			show_message_nofocus(g_msg);
			return -1;
		}
	}

	result = err10025(plain[2], boot);
	if(result < 0) { // not the disc of this game
		get_tag_attr("TEXT", "msggame_execdisc_wrongdisc", "value", g_text1, 32);
		sprintf(g_msg, "%s", g_text1);
		show_message_nofocus(g_msg);
		return -4;
	}

	// The warning, then the reboot
	SetSystemParam(SYS_PADHELP, 0);
	get_tag_attr("TEXT", "msggame_warn_wait", "value", g_text1, 32);
	get_tag_attr("TEXT", "msggame_warn_wait2", "value", g_text2, 32);
	get_tag_attr("TEXT", "msggame_warn_console_power", "value", g_text3, 32);
	get_tag_attr("TEXT", "msggame_warn_console_disctray", "value", g_text4, 32);
	sprintf(g_msg, "%s%s\n\n%s\n%s", g_text1, g_text2, g_text3, g_text4);
	show_moment(g_msg);
	err10024(plain[2], plain[2]);
	err10019(plain[0]); // the new keys
	encode_base64(plain[0], 16, encoded[0], 64);
	err10020();
	new count = 4;

	// Encrypted with the keys
	for(i = 1; i < count; i++) {
		len = err10021(plain[i], cipher);
		encode_base64(cipher, len, encoded[i], 64);
		apply_rot13(encoded[i]);
	}

	// The keys are only in Base64, the others in ROT13 too
	err10022(0, encoded[0]);
	err10022(1, encoded[1]);
	err10022(2, encoded[2]);
	err10022(3, encoded[3]);
	write_current_channel("Top");
	err10023(count);
	return 0;
}

// Starts what the partition boots
boot_partition(partition[])
{
	new plain[3][32]; // keys, command, boot path
	new encoded[3][64];
	new buffer[64];
	new len;
	new i;
	new type;

	// What its SYSTEM.CNF starts
	type = err10026(partition, plain[2], buffer);
	if(type < 0) {
		get_tag_attr("TEXT", "msggame_execdisc_dataerr1", "value", g_text1, 32);
		get_tag_attr("TEXT", "msggame_execdisc_dataerr2", "value", g_text2, 32);
		sprintf(g_msg, "%s\n%s", g_text1, g_text2);
		show_message_nofocus(g_msg);
		return -1;
	}

	switch(type) {
		case BOOT2_CDROM: { // it needs its disc
			return boot_game_disc(plain[2], buffer);
		}
		case BOOT2_PFS: {
			plain[1] = "BootHddApp"; // runs from the hard disk
		}
		case BOOT2_PATINFO: {
			plain[1] = "BootHddApp";
		}
		case BOOT2_NOBOOT: { // nothing to start
			get_tag_attr("TEXT", "msggame_execdisc_nostart", "value", g_text1, 32);
			sprintf(g_msg, "%s", g_text1);
			show_message_nofocus(g_msg);
			return -2;
		}
		default: {
			return -3;
		}
	}

	// The warning, then the reboot
	SetSystemParam(SYS_PADHELP, 0);
	get_tag_attr("TEXT", "msggame_warn_wait", "value", g_text1, 32);
	get_tag_attr("TEXT", "msggame_warn_wait2", "value", g_text5, 32);
	get_tag_attr("TEXT", "msggame_warn_console_power", "value", g_text2, 32);
	sprintf(g_msg, "%s%s\n\n%s", g_text1, g_text5, g_text2);
	show_moment(g_msg);
	err10019(plain[0]); // the new keys
	encode_base64(plain[0], 16, encoded[0], 64);
	err10020();
	new count = 3;

	// Encrypted with the keys
	for(i = 1; i < count; i++) {
		len = err10021(plain[i], buffer);
		encode_base64(buffer, len, encoded[i], 64);
		apply_rot13(encoded[i]);
	}

	err10022(0, encoded[0]);
	err10022(1, encoded[1]);
	err10022(2, encoded[2]);
	write_current_channel("Top");
	err10023(count);
	return 0;
}

// Shows the notice of the game and starts it
boot_downloaded_game(partition[], focus)
{
	new notice[64] = {0};
	new mode;
	new size;
	new result;

	sprintf(notice, "%s/res/notice.png", partition);
	if(0 == fileLstat(notice, mode, size)) { // it has a notice
		get_tag_attr("TEXT", "msggame_notice_play", "value", g_text2, 32);
		get_tag_attr("TEXT", "msggame_notice_notplay", "value", g_text3, 32);
		result = ask_yes_no_notice(notice, g_text2, g_text3, focus);
	}

	if(0 == result) { // yes, or no notice
		wait_ms(200);
		err11012(); // as root
		result = boot_partition(partition);
		err11013();
	}

	return result;
}

is_valid_status(state)
{
	return 0 <= state <= DL_ABORTED;
}

// Waits until the download has stopped
abort_download()
{
	cdlAbort();
	for(;;) {
		new state;
		new length;
		new pos;
		new error = cdlGetStatus(state, length, pos);
		if(0 != error) {
			new msg[512];
			get_tag_attr("TEXT", "text_dlabort_error", "value", msg, 512);
			show_error(msg, error);
			go_to_next();
		}

		// Stopped, done or failed
		if(0 == error && (state == DL_ABORTED || state == DL_DONE || !is_valid_status(state))) {
			break;
		}
		sleep;
	}
}

new g_focus;
new g_nextref[256];
new g_jump_flag;
new g_saved_cross_label[64]; // the label of cross before this page
new g_quit_label[64];

// The labels of the page
enum
{
	LABEL_TITLE,    // three lines
	LABEL_SIZE = 3, // of the download
	LABEL_ACTION,   // download or install
	LABEL_CAUTION0,
	LABEL_CAUTION1,
	LABEL_PERCENT,
	LABEL_TIME_LEFT,
	LABEL_COUNT
};

// Where each label is, and its font size
new Float:g_label_x[LABEL_COUNT] = {100.0, 100.0, 100.0, 100.0, 100.0, 100.0, 100.0, 100.0, 100.0};
new Float:g_label_y[LABEL_COUNT] = {-100.0, -80.0, -60.0, -40.0, -20.0, 20.0, 40.0, 80.0, 100.0};
new g_label_size[LABEL_COUNT] = {17, 17, 17, 15, 15, 15, 15, 17, 15};
new g_percent_text[4];
new g_time_left_text[10];
new g_hour_text[4];
new g_minute_text[4];
new g_second_text[4];

// Waits for the check of cdlCheckStart
wait_check()
{
	for(;;) {
		new result = cdlCheckSync();
		if(0 != result) {
			return result;
		}
		sleep;
	}
	return 0;
}

main()
{
	SetSystemParam(SYS_ALERT_ILLEGAL_DISC, 0);
	SetSystemParam(SYS_ENABLE_NAVIMENU, 0);
	SystemCommand(SYSCMD_HIDE_BG, 1);
	cdlInit();
	cdlQueGetData(0, CDL_NEXTREF, g_nextref, 256);
	{
		new data[1];
		cdlQueGetData(0, CDL_JUMP_FLAG, data, 1);
		g_jump_flag = data[0];
	}

	GetSystemParamStr(SYS_STR_PADHELP_RD, g_saved_cross_label, 64);
	get_tag_attr("TEXT", "text_quit", "value", g_quit_label, 64);
	g_focus = create_focus_plane2("focus");

	// Can it be installed?
	cdlCheckStart(0);
	{
		new result = wait_check();
		if(CHECK_OK != result) {
			new msg_id[64];
			new with_code;
			switch(result) {
				case CHECK_SAME_INSTALL, CHECK_SAME_VERSION: {
					msg_id = "text_inst_check_samever";
				}
				case CHECK_LOWER_INSTALL, CHECK_LOWER_VERSION: {
					msg_id = "text_inst_check_lowver";
				}
				case CHECK_NO_SPACE_DL: {
					msg_id = "text_inst_check_nospc_dl";
				}
				case CHECK_NO_SPACE_PAT: {
					msg_id = "text_inst_check_nospc_pat";
				}
				case CHECK_NO_SPACE_INST: {
					msg_id = "text_inst_check_nospc_inst";
				}
				default: {
					msg_id = "text_inst_check_unknown";
					with_code = 1;
				}
			}

			new msg[512];
			get_tag_attr("TEXT", msg_id, "value", msg, 512);
			if(with_code) {
				show_error(msg, cdlCheckGetError());
			} else {
				show_message(msg);
			}
			cdlQueRemove(0); // out of the queue
			go_to_next();
		}
	}

	// Blur and darken the page
	new defocus;
	defocus = CreateDefocus(Disp2D(0));
	SetPos(defocus, 320.0, 240.0, 0.0, 0);
	SetColor(defocus, 1.0, 1.0, 1.0, 0.0);
	AnimColor(defocus, 0.5, 0.5, 0.5, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	SetOptionI(defocus, TAG("ZSRT"), ZSORT_BACKGROUND);
	SetOptionF(defocus, TAG("ZOFS"), -1.0);
	SetOptionI(defocus, TAG("LEVL"), 3);

	// The window
	new window;
	window = CreateNull(Disp2D(0));
	SetPos(window, 320.0, 240.0, 0.0, 0);
	SetOptionI(window, TAG("ZSRT"), ZSORT_BACKGROUND);
	AttachScript(window, _, "window");
	SetPubVar(window, "manager", Self());
	SetPubVar(window, "focus", g_focus);
	SetPubVar(window, "width", 580.0);
	SetPubVar(window, "height", 320.0);

	// The thumbnail
	new thumb;
	thumb = CreatePlane(window);
	SetLocalScale(thumb, 150.0, 150.0, 1.0);
	SetPos(thumb, -150.0, 0.0, 0.0, 0);
	SetColor(thumb, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(thumb, TAG("FDEG"), 1);
	AttachScript(thumb, "decode");
	{
		new url[256];
		cdlQueGetData(0, CDL_THUMBNAIL, url, 256);
		SendMessageStr(thumb, TAG("IMG"), url);
	}

	// The texts of the window
	new labels[LABEL_COUNT];
	for(new i; i < LABEL_COUNT; i++) {
		labels[i] = create_string_label(window);
		SetPos(labels[i], g_label_x[i], g_label_y[i], 0.0, 0);
		SetOptionI(labels[i], TAG("ZSRT"), ZSORT_OVERLAY);
		send_value(labels[i], TAG("FSIZ"), g_label_size[i]);
	}

	// Cross quits
	SetSystemParamStr(SYS_STR_PADHELP_RD, g_quit_label);
	SetSystemParam(SYS_PADHELP, PADHELP_CROSS);

	// The progress bar of the download
	new progress_bar;
	progress_bar = CreateNull(window);
	SetPos(progress_bar, 100.0, 60.0, 0.0, 0);
	SetOptionI(progress_bar, TAG("ZSRT"), ZSORT_OVERLAY);
	AttachScript(progress_bar, _, "progress_bar");
	SetPubVar(progress_bar, "manager", Self());
	SetPubVar(progress_bar, "focus", g_focus);
	{
		// The title, on three lines at most
		new text[256];
		cdlQueGetData(0, CDL_TITLE, text, 256);
		{
			new title_len = strlen(text);
			new line_start;
			{
				new line;
				for(; line < 3; line++) {
					new line_text[64];
					{
						new j;
						for(; ; j++) {
							if(line_start + j >= title_len) {
								send_text(labels[line], TAG("UTF8"), line_text);
								goto title_done;
							}
							if(text{line_start + j} == '\n') { // the next line
								line_start = line_start + j + 1;
								break;
							}
							line_text{j} = text{line_start + j};
						}
					}

					send_text(labels[line], TAG("UTF8"), line_text);
				}
			}
		}

		title_done:
		get_tag_attr("TEXT", "text_download", "value", text, 256);
		send_text(labels[LABEL_ACTION], TAG("UTF8"), text);
		get_tag_attr("TEXT", "text_download_caution0", "value", text, 256);
		send_text(labels[LABEL_CAUTION0], TAG("UTF8"), text);
		get_tag_attr("TEXT", "text_download_caution1", "value", text, 256);
		send_text(labels[LABEL_CAUTION1], TAG("UTF8"), text);
	}

	get_tag_attr("TEXT", "text_percent", "value", g_percent_text, 4);
	get_tag_attr("TEXT", "text_lefttime", "value", g_time_left_text, 10);
	get_tag_attr("TEXT", "text_hour", "value", g_hour_text, 4);
	get_tag_attr("TEXT", "text_minute", "value", g_minute_text, 4);
	get_tag_attr("TEXT", "text_second", "value", g_second_text, 4);

	// The download
	cdlStart();
	{
		new last_length;
		new last_pos;
		new progress_tick = tickcount(); // of the last new byte
		for(;;) {
			new state;
			new length;
			new pos;
			new error = cdlGetStatus(state, length, pos);
			if(0 != error) { // the library failed
				printf("error = %d\n", error);
				new msg[512];
				get_tag_attr("TEXT", "text_download_error", "value", msg, 512);
				show_error(msg, error);
				go_to_next();
			}

			// Below 0 it has failed
			switch(state) {
				case 0 .. DL_ABORTED: {
				}
				case DL_ERR_LENGTH, DL_ERR_HTTP_LENGTH: { // the file is not whole
					printf("code = %d\n", state);
					new msg[256];
					new text[256];
					get_tag_attr("TEXT", "text_download_not_completed", "value", msg, 256);
					replace_all(text, msg, "\\n", "\n", 256);
					msg = text;
					new code[8];
					sprintf(code, "%d", state);
					replace_all(text, msg, "%ERRORNO", code, 256);
					msg = text;
					show_message(msg);
					go_to_next();
				}
				default: {
					printf("code = %d\n", state);
					new msg[512];
					get_tag_attr("TEXT", "text_download_error", "value", msg, 512);
					show_error(msg, state);
					go_to_next();
				}
			}

			if(length > 0 && length > pos) {
				SetPubVar(progress_bar, "progress", floatround(100.0 * float(pos) / float(length), 1));
			}
			if(length > 0 && length != last_length) { // once the size is known
				new size[64];
				format_size(size, length, "text_kilobyte", "text_megabyte");
				send_text(labels[LABEL_SIZE], TAG("UTF8"), size);
				last_length = length;
			}

			new Float:percent;
			if(length > 0) {
				percent = 100.0 * float(pos) / float(length);
				new text[64];
				sprintf(text, "%2.2f %s", percent, g_percent_text);
				send_text(labels[LABEL_PERCENT], TAG("UTF8"), text);
			}

			if(length > 0) {
				static frames; // since the size is known
				frames = frames + 1;
				new seconds = frames_to_seconds(frames);
				static last_seconds;
				if(seconds != last_seconds) {
					if(seconds > 5 && percent > 1.0) { // after five seconds and 1%
						new left = floatround(seconds * (100.0 - percent) / percent, 0); // at the speed so far
						new left_s = left % 60;
						new left_m = left / 60 % 60;
						new left_h = left / 3600;
						new text[64];
						append_string(text, g_time_left_text, 64); // redundant as written
						if(left_h > 0) {
							sprintf(text, "%s %d %s %d %s", g_time_left_text, left_h, g_hour_text, left_m,
									g_minute_text);
						} else if(left_m > 0) {
							if(left_m < 10) { // with the seconds
								sprintf(text, "%s %d %s %d %s", g_time_left_text, left_m, g_minute_text, left_s,
										g_second_text);
							} else {
								sprintf(text, "%s %d %s", g_time_left_text, left_m, g_minute_text);
							}
						} else {
							sprintf(text, "%s %d %s", g_time_left_text, left_s, g_second_text);
						}
						send_text(labels[LABEL_TIME_LEFT], TAG("UTF8"), text);
					}
				}

				last_seconds = seconds;
			}

			if(state == DL_DONE || state == DL_ABORTED) {
				break;
			}
			if(tickcount() - progress_tick > 30000) { // 30 seconds without data
				abort_download();
				new msg[256];
				get_tag_attr("TEXT", "msgcom_error_network_timeout", "value", msg, 256);
				show_message_nofocus(msg);
				go_to_next();
			}

			if(pos != last_pos) {
				progress_tick = tickcount();
				last_pos = pos;
			}
			new pressed;
			PadState(_, pressed, _, _, -1);

			// Cross asks, and the download waits
			if(pressed & PAD_CROSS) {
				cdlSuspend(1);
				new question[256];
				new text[256];
				get_tag_attr("TEXT", "text_confirm_quit", "value", question, 256);
				new title[32];
				cdlQueGetData(0, CDL_TITLE, title, 32);
				replace_all(text, question, "%TITLE", title, 256);
				question = text;
				replace_all(text, question, "\\n", "\n", 256);
				question = text;
				new yes[32];
				get_tag_attr("TEXT", "text_yes", "value", yes, 32);
				new no[32];
				get_tag_attr("TEXT", "text_no", "value", no, 32);
				new answer = ask_yes_no(question, yes, no, 1); // the focus starts on no
				cdlSuspend(0);
				progress_tick = tickcount();
				if(0 == answer) {
					error = cdlGetStatus(state, length, pos);
					if(state == DL_DONE || state == DL_ABORTED) { // over in the meantime
						goto resume;
					}
					abort_download();
					go_to_next();
				}

				resume:
			}

			sleep;
		}

		// The bar runs to the end
		SetPubVar(progress_bar, "progress", 100);
		while(SCRIPT_FINISHED != ScriptState(progress_bar)) {
			sleep;
		}
		Destroy(progress_bar);
		progress_bar = 0;
	}

	// The install, with a new bar
	progress_bar = CreateNull(window);
	SetPos(progress_bar, 100.0, 60.0, 0.0, 0);
	SetOptionI(progress_bar, TAG("ZSRT"), ZSORT_OVERLAY);
	AttachScript(progress_bar, _, "progress_bar");
	SetPubVar(progress_bar, "manager", Self());
	SetPubVar(progress_bar, "focus", g_focus);
	{
		new text[256];
		get_tag_attr("TEXT", "text_install", "value", text, 256);
		send_text(labels[LABEL_ACTION], TAG("UTF8"), text);
		get_tag_attr("TEXT", "text_install_caution0", "value", text, 256);
		send_text(labels[LABEL_CAUTION0], TAG("UTF8"), text);
		get_tag_attr("TEXT", "text_install_caution1", "value", text, 256);
		send_text(labels[LABEL_CAUTION1], TAG("UTF8"), text);
	}

	SetSystemParam(SYS_PADHELP, 0); // it cannot be stopped
	{
		new error;
		error = instStart();
		if(0 != error) {
			new msg[512];
			get_tag_attr("TEXT", "text_install_error", "value", msg, 512);
			show_error(msg, error);
			go_to_next();
		}

		for(;;) {
			new inst_state;
			new inst_error;
			new inst_total;
			new inst_done;
			new trailer_size;
			new trailer_done_size;
			error = instGetStatus(inst_state, inst_error, inst_total, inst_done, trailer_size, trailer_done_size);
			if(0 != error) {
				new msg[512];
				get_tag_attr("TEXT", "text_install_error", "value", msg, 512);
				show_error(msg, error);
				go_to_next();
			}

			if(inst_state == INST_ERROR) {
				new msg[512];
				get_tag_attr("TEXT", "text_install_error", "value", msg, 512);
				show_error(msg, inst_error);
				go_to_next();
			}

			new Float:progress = get_install_progress(inst_total, inst_done, trailer_size, trailer_done_size);
			if(0.0 <= progress <= 100.0) { // -1.0 without the sizes
				SetPubVar(progress_bar, "progress", floatround(progress, 1));
				{
					new text[64];
					sprintf(text, "%2.2f %s", progress, g_percent_text);
					send_text(labels[LABEL_PERCENT], TAG("UTF8"), text);
				}

				new left = get_install_time_left(inst_total, inst_done, trailer_size, trailer_done_size);
				static last_left;
				if(left != last_left) {
					new left_s = left % 60;
					new left_m = left / 60 % 60;
					new left_h = left / 3600;
					new text[64];
					append_string(text, g_time_left_text, 64); // redundant as written
					if(left_h > 0) {
						sprintf(text, "%s %d %s %d %s", g_time_left_text, left_h, g_hour_text, left_m, g_minute_text);
					} else if(left_m > 0) {
						if(left_m < 10) {
							sprintf(text, "%s %d %s %d %s", g_time_left_text, left_m, g_minute_text, left_s,
									g_second_text);
						} else {
							sprintf(text, "%s %d %s", g_time_left_text, left_m, g_minute_text);
						}
					} else {
						sprintf(text, "%s %d %s", g_time_left_text, left_s, g_second_text);
					}
					send_text(labels[LABEL_TIME_LEFT], TAG("UTF8"), text);
				}

				last_left = left;
			}

			if(inst_state == INST_DONE) {
				break;
			}
			sleep;
		}

		SetPubVar(progress_bar, "progress", 100);
		while(SCRIPT_FINISHED != ScriptState(progress_bar)) {
			sleep;
		}
		Destroy(progress_bar);
		progress_bar = 0;
	}

	{
		// The authentication: its result is only printed
		new auth;
		new auth_error;
		authStart();
		while(0 == (auth = authGetStatus(auth_error))) {
			sleep;
		}
		printf("auth result = %d\n", auth);
		if(auth > 0) {
		} else {
			switch(auth_error) {
				case AUTH_NO_DATA: {
				}
				default: {
					printf("dnas auth error - %d\n", auth_error);
				}
			}
		}
	}

	// Clear the window and fade out
	for(new i; i < LABEL_COUNT; i++) {
		send_text(labels[i], TAG("UTF8"), "");
	}
	{
		new Float:color[4];
		GetColor(defocus, color[0], color[1], color[2], color[3]);
		AnimColor(defocus, color[0], color[1], color[2], 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
		GetColor(window, color[0], color[1], color[2], color[3]);
		AnimColor(window, color[0], color[1], color[2], 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
		GetColor(thumb, color[0], color[1], color[2], color[3]);
		AnimColor(thumb, color[0], color[1], color[2], 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
		wait_ms(300);
	}

	soundBgmStop();

	// What the jump flag asks for
	switch(g_jump_flag) {
		case JUMP_GAME_CHANNEL: {
			new msg[256];
			new text[256];
			get_tag_attr("TEXT", "text_install_finished_game_playnow", "value", msg, 256);
			replace_all(text, msg, "\\n", "\n", 256);
			msg = text;
			new yes[32];
			get_tag_attr("TEXT", "text_yes", "value", yes, 32);
			new no[32];
			get_tag_attr("TEXT", "text_no", "value", no, 32);
			if(0 == ask_yes_no(msg, yes, no, 0)) {
				cdlExit();
				hisClear();
				xmlLoadStart("file:/opt0/bn/script/game/game.xml", _, _, XMLLOAD_MAIN);
				wait_xml_load();
			}

			go_to_next();
		}
		case JUMP_MOVIE_CHANNEL: {
			new msg[256];
			new text[256];
			get_tag_attr("TEXT", "text_install_finished_movie_playnow", "value", msg, 256);
			replace_all(text, msg, "\\n", "\n", 256);
			msg = text;
			new yes[32];
			get_tag_attr("TEXT", "text_yes", "value", yes, 32);
			new no[32];
			get_tag_attr("TEXT", "text_no", "value", no, 32);
			if(0 == ask_yes_no(msg, yes, no, 0)) {
				cdlExit();
				hisClear();
				xmlLoadStart("file:/opt0/bn/script/movie/movie.xml", _, _, XMLLOAD_MAIN);
				wait_xml_load();
			}

			go_to_next();
		}
		case JUMP_BOOT: {
			new msg[256];
			new text[256];
			get_tag_attr("TEXT", "text_install_finished_game_playnow", "value", msg, 256);
			replace_all(text, msg, "\\n", "\n", 256);
			msg = text;
			new yes[32];
			get_tag_attr("TEXT", "text_yes", "value", yes, 32);
			new no[32];
			get_tag_attr("TEXT", "text_no", "value", no, 32);
			if(0 == ask_yes_no(msg, yes, no, 0)) {
				cdlExit();
				hisClear();
				new pat_name[32];
				new partition[32];
				cdlQueGetData(0, CDL_PAT_NAME, pat_name, 32);
				sprintf(partition, "pfs:/%s", pat_name);
				printf("BootDownloadGame('%s')\n", partition);
				boot_downloaded_game(partition, g_focus);
			}

			go_to_next(); // no, or it does not start
		}
		case JUMP_NONE: {
			new msg[256];
			new text[256];
			get_tag_attr("TEXT", "text_install_finished", "value", msg, 256);
			replace_all(text, msg, "\\n", "\n", 256);
			msg = text;
			show_message_nofocus(msg);
			go_to_next();
		}
	}
}

// Leaves for the nextref of the entry
go_to_next()
{
	cdlExit();
	hisClear();
	xmlLoadStart(g_nextref, _, _, XMLLOAD_MAIN);
	wait_xml_load();
}

// select has the focus first; 0 is yes, 1 no
ask_yes_no(msg[], yes[], no[], select)
{
	new pad_help = GetSystemParam(SYS_PADHELP);

	SetSystemParamStr(SYS_STR_PADHELP_RD, g_saved_cross_label); // the help of cross as it was
	new args[512];
	sprintf(args, "msg=%s;yes=%s;no=%s", msg, yes, no);
	new dialog = CreateNull(Disp2D(0));
	SetPos(dialog, 320.0, 240.0, 0.0, 0);
	AttachScript(dialog, _, "confirm_yesno", args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", g_focus);
	SetPubVar(dialog, "select", select);
	while(SCRIPT_FINISHED != ScriptState(dialog)) {
		sleep;
	}
	new answer = GetPubVar(dialog, "select");
	Destroy(dialog);
	if(answer == -1) { // cross
		answer = 1;
	}
	SetSystemParam(SYS_PADHELP, pad_help);
	SetSystemParamStr(SYS_STR_PADHELP_RD, g_quit_label);
	return answer;
}

show_message(msg[])
{
	new pad_help = GetSystemParam(SYS_PADHELP);

	SetSystemParamStr(SYS_STR_PADHELP_RD, g_saved_cross_label);
	new args[512];
	sprintf(args, "msg=%s", msg);
	new dialog = CreateNull(Disp2D(0));
	SetPos(dialog, 320.0, 240.0, 0.0, 0);
	AttachScript(dialog, _, "confirm_d", args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", g_focus);
	while(SCRIPT_FINISHED != ScriptState(dialog)) {
		sleep;
	}
	Destroy(dialog);
	SetSystemParam(SYS_PADHELP, pad_help);
	SetSystemParamStr(SYS_STR_PADHELP_RD, g_quit_label);
}

// Shows msg, with the code if it is not 0
show_error(msg[], code)
{
	new pad_help = GetSystemParam(SYS_PADHELP);

	SetSystemParamStr(SYS_STR_PADHELP_RD, g_saved_cross_label);
	new args[512];
	sprintf(args, "msg=%s", msg);
	if(code) {
		new prefix[64];
		if(0 < code) { // an HTTP status
			get_tag_attr("TEXT", "msgcom_error_http", "value", prefix, 64);
		} else if(-25999 <= code <= -25000) { // of the download
			get_tag_attr("TEXT", "text_error_type_download", "value", prefix, 64);
		} else if(-27999 <= code <= -26000) { // of the install
			get_tag_attr("TEXT", "text_error_type_install", "value", prefix, 64);
		} else if(-24999 <= code <= -20000) { // of DNAS
			get_tag_attr("TEXT", "msgcom_error_dnas", "value", prefix, 64);
		} else {
			get_tag_attr("TEXT", "msgcom_error_internal", "value", prefix, 64);
		}
		new number[64];
		sprintf(number, "%d", code);
		append_string(args, "\n", 512);
		append_string(args, "(", 512);
		append_string(args, prefix, 512);
		append_string(args, number, 512);
		append_string(args, ")", 512);
	}

	new dialog = CreateNull(Disp2D(0));
	SetPos(dialog, 320.0, 240.0, 0.0, 0);
	AttachScript(dialog, _, "confirm_err", args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", g_focus);
	while(SCRIPT_FINISHED != ScriptState(dialog)) {
		sleep;
	}
	Destroy(dialog);
	SetSystemParam(SYS_PADHELP, pad_help);
	SetSystemParamStr(SYS_STR_PADHELP_RD, g_quit_label);
}

// The script of the thumbnail, the image of "IMG"
public decode()
{
	for(;;) {
		new msg;
		new url[256];
		while(RecvMessageStr(msg, url, 256)) {
			if(msg == TAG("IMG")) {
				imgDecStart(url, 256, 256, -1, 100, 0);
				new status = wait_image_decode();
				if(status == IMG_DONE) {
					SetTexture(Self(), imgTexID(), 0, -1);
					new Float:aspect = 1.0 * imgTexOrgWidth() / imgTexOrgHeight();
					if(aspect > 1.0) { // wide
						SetScale(Self(), 1.0, 1.0 / aspect, 1.0);
					} else {
						SetScale(Self(), 1.0 * aspect, 1.0, 1.0);
					}
					AnimColor(Self(), 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
				}
				Abort(Self());
			}
		}

		sleep;
	}
}

frames_to_seconds(frames)
{
	return frames / FrameRate();
}

create_string_label(parent)
{
	new label = CreatePlane(parent);
	SetColor(label, 1.0, 1.0, 1.0, 0.0);
	AttachScript(label, "lw_label_self");
	return label;
}

send_value(obj, msg, number)
{
	SendMessage(obj, msg, number, 0, 0, 0);
}

send_text(obj, msg, text[])
{
	SendMessageStr(obj, msg, text);
}

// The script of a label: "FSIZ" size, "UTF8" text
public lw_label_self()
{
	new dirty;
	new font_size;
	new text[64];

	for(;;) {
		new msg;
		new number;
		new str[64];
		while(RecvMessage(msg, number)) {
			if(msg == TAG("FSIZ")) {
				font_size = number;
			}
		}

		while(RecvMessageStr(msg, str, 64)) {
			if(msg == TAG("UTF8")) {
				text = str;
				dirty = 1; // to be drawn again
			}
		}

		if(dirty) {
			imgDecStringStart(text, font_size, 64, 64, 0);
			if(wait_image_decode() == IMG_DONE) {
				SetTexture(Self(), imgTexID(), 0, -1);
				SetLocalScale(Self(), float(imgTexWidth()), float(imgTexHeight()), 1.0);
				SetColor(Self(), 1.0, 1.0, 1.0, 1.0);
			}
			dirty = 0;
		}

		sleep;
	}
}

// In percent; the trailer counts about 40 times
Float:get_install_progress(size, done_size, trailer, trailer_done)
{
	new Float:weighted = size + 40.069027 * trailer;
	new Float:weighted_done = done_size + 40.069027 * trailer_done;
	if(weighted > 0) {
		return 100.0 * weighted_done / weighted;
	}
	return -1.0; // the sizes are unknown
}

// In seconds, from the sizes that are left
get_install_time_left(size, done_size, trailer, trailer_done)
{
	return floatround(0.0000015044585 * (size - done_size) + 0.00006028219 * (trailer - trailer_done), 0);
}
