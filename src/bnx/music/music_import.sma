// /opt0/bn/script/music/music_import.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// Copies the downloaded music to the hard disk, after asking

#include <core>
#include <bn>
#include <float>

#pragma dynamic 1500

// The fields of a file found by datFind
const FILE_COL_NAME = 1;
const FILE_COL_PATH = 2;

#include "player.inc"

#include "tag.inc"

#include "sound.inc"

// Returns the length of the attribute, 0 without the element
get_tag_attr2(tag[], id[], attr[], value[], maxlen)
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

#include "misc.inc"

public focus_glowfly; // the focus object

show_message(msg[], ok[])
{
	new args[128];

	sprintf(args, "msg=%s;ok=%s", msg, ok);
	new dialog = CreateNull(Disp2D(0));
	SetPos(dialog, 320.0, 224.0, 0.0, 0);
	AttachScript(dialog, _, "confirm_ok", args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", focus_glowfly);
	while(SCRIPT_FINISHED != ScriptState(dialog)) { // until it is closed
		sleep;
	}
	Destroy(dialog);
	return;
}

// Returns 0 for yes, 1 also without an answer
ask_yes_no(msg[], yes[], no[])
{
	new args[512];
	sprintf(args, "msg=%s;yes=%s;no=%s", msg, yes, no);
	new dialog = CreateNull(Disp2D(0));
	SetPos(dialog, 320.0, 224.0, 0.0, 0);
	AttachScript(dialog, _, "confirm_yesno", args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", focus_glowfly);
	while(SCRIPT_FINISHED != ScriptState(dialog)) {
		sleep;
	}
	new answer = GetPubVar(dialog, "select");
	Destroy(dialog);
	if(answer == -1) { // cross
		answer = 1;
	}
	return answer;
}

// Adds a row of the contents table for each file copied
public sql_process()
{
	new msg;
	new a;
	new title[256]; // not read
	new status;

	// Type 99 works as DAT_DATABASE; without a name no database opens
	status = datOpen(99, "", DAT_ORDER_MTIME_DESC);
	if(0 != status) {
		return -1;
	}
	status = wait_database();
	if(status < 0) {
		return -1;
	}
	wait_message_str(TAG("TITL"), title, 256);
	for(;;) {
		new file_name[128];
		new url[128];
		if(FindMessageStr(TAG("FILE"), file_name, 128)) {
			if(FindMessageStr(TAG("URL"), url, 128)) {
				new sql[256];
				sprintf(sql, "insert into contents values('%s','%s',257,0)", file_name, url);
				status = datSQLExec(sql);
				status = wait_database();
				if(status < 0) {
					return -1;
				}
			}
		}

		if(RecvMessage(msg, a)) {
			if(msg == TAG("FNSH")) { // all the files are copied
				break;
			}
		}

		sleep;
	}

	status = wait_database();
	if(status < 0) {
		return -1;
	}
	datClose();
	return 0;
}

// Copies the files; returns 0 or a negative step; not used
public import_process()
{
	new status = datOpen(DAT_FILE_LIST, "", DAT_ORDER_MTIME_DESC);

	if(0 != status) {
		return -1;
	}
	status = wait_database();
	if(status < 0) {
		return -2;
	}
	status = datFind("music", "file://net/download");
	if(0 != status) {
		return -3;
	}
	status = wait_database();
	if(status < 0) {
		return -4;
	}
	new count = datGetNum();
	if(count <= 0) { // nothing to copy
		datClose();
		return -5;
	}
	new text[256];
	{
		new yes[32];
		new no[32];
		get_tag_attr2("TEXT", "msgmusic_hddimport_copy_found1", "value", text, 256);
		get_tag_attr2("TEXT", "msgmusic_common_yes", "value", yes, 32);
		get_tag_attr2("TEXT", "msgmusic_common_no", "value", no, 32);
		new answer = ask_yes_no(text, yes, no);
		if(0 != answer) { // no
			return -6;
		}
	}

	new progress_window = CreateNull(Disp2D(0));
	{
		new cancel[8];
		get_tag_attr2("TEXT", "msgmusic_hddimport_copy", "value", text, 256);
		get_tag_attr2("TEXT", "msgmusic_common_cancel", "value", cancel, 8);
		new args[128];
		sprintf(args, "msg=%s;cancel=%s", text, cancel);
		SetPos(progress_window, 320.0, 224.0, 0.0, 0);
		AttachScript(progress_window, _, "progress_window", args);
		SetPubVar(progress_window, "manager", Self());
		SetPubVar(progress_window, "focus", focus_glowfly);
	}

	// The rows are added by a script of its own
	new sql_obj = CreateNull(Scene(0));
	AttachScript(sql_obj, "sql_process", "", "");
	new prefix[256];
	sprintf(prefix, "Download");
	SendMessageStr(sql_obj, TAG("TITL"), prefix);
	new copy_status;
	new percent;
	{
		new i;
		for(; i < count; i++) {
			new dest_path[128];
			new src_path[128];
			new file_name[128];
			datGetData(i, FILE_COL_PATH, src_path, 128);
			datGetData(i, FILE_COL_NAME, file_name, 128);
			sprintf(dest_path, "pfs://__contents/contents/%s_%s", prefix, file_name);
			status = fileCopy(src_path, dest_path);
			if(status < 0) {
				break;
			}
			if(ScriptState(sql_obj) == SCRIPT_FINISHED) { // the database has failed
				status = -1;
				break;
			}
			SendMessageStr(sql_obj, TAG("FILE"), file_name);
			SendMessageStr(sql_obj, TAG("URL"), dest_path);

			// Shows the copy of this file
			for(;;) {
				status = fileSync(percent, copy_status);
				if(status == FILESYNC_DONE) {
					break;
				} else if(0 != status) {
					goto finish;
				}
				if(0 != copy_status) { // NOTE: bug: a file that is not copied gets its row too
					goto finish;
				}

				// NOTE: bug: "/ 10" is right for ten files only
				SetPubVar(progress_window, "progress", i * 100 / count + percent / 10);
				sleep;
			}
		}
	}

	SetPubVar(progress_window, "progress", 100);
	finish:
	new ok[8];
	get_tag_attr2("TEXT", "msgmusic_common_ok", "value", ok, 8);

	// Tells how it went
	if(status < 0) {
		get_tag_attr2("TEXT", "msgmusic_hddimport_copy_fail", "value", text, 256);
	} else if(copy_status > 0) {
		sprintf(text, "WARNING:No data on DataBase!");
		get_tag_attr2("TEXT", "msgmusic_hddimport_copy_fail", "value", text, 256);
	}

	// NOTE: bug: the else overwrites the failure message of a failed copy
	if(copy_status < 0) {
		sprintf(text, "WARNING:No data on DataBase!");
		get_tag_attr2("TEXT", "msgmusic_hddimport_copy_fail", "value", text, 256);
	} else {
		get_tag_attr2("TEXT", "msgmusic_hddimport_copy_complete", "value", text, 256);
	}
	show_message(text, ok);
	SendMessage(sql_obj, TAG("FNSH"), 0, 0, 0, 0);
	Destroy(sql_obj);
	Destroy(progress_window);
	if(FILESYNC_DONE != status) {
		return -7;
	}
	if(copy_status < 0) { // the last copy has failed
		return -8;
	}
	return 0;
}

#include "playerctl.inc"
