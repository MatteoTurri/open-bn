// /opt0/bn/script/system/error.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The error page that bn opens with "type" and "errno": the message, the code and what to do

#include <core>
#include <bn>

#pragma dynamic 1280

#include <float>

// Values of "type"
const ERROR_LOAD = 1;   // a page does not load
const ERROR_RELOAD = 2; // a page of the history does not load
const ERROR_SCRIPT = 3; // a script failed

// Errors of the page loader and of httpfile.h
const LOAD_ABORTED = -90000;
const LOAD_BAD_DOCUMENT = -90001;   // not valid XML
const LOAD_BAD_ROOT = -90002;       // no RESOURCE, version or main script
const LOAD_BAD_SCRIPT = -90003;     // a script is not decrypted
const LOAD_NEW_VERSION = -90004;    // a version bn does not know
const LOAD_UPDATE_FAILED = -90007;  // the last system update failed
const LOAD_NO_UPDATE = -90008;      // no system update yet
const LOAD_UPDATE_NETWORK = -90010; // the last update had no network
const HTTP_TIMEOUT = -10006;        // the request timed out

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

#include "misc.inc"

main()
{
	new type;
	new error_no;
	{
		new value[8];
		if(GetArg("type", value, 8)) {
			type = atoi(value);
		}
		if(GetArg("errno", value, 8)) {
			error_no = atoi(value);
		}
	}

	// HTTP 401 and 407 ask for a login: nothing to show
	if(error_no == 401 || error_no == 407) {
		Destroy(Scene(0));
	}
	new Float:screen_w;
	new Float:screen_h;
	get_screen_size2(screen_w, screen_h);
	sndSePlay(SE_WINDOW_OPEN);
	new error_dialog; // confirm_err, else confirm_d
	new show_code;
	new show_solution;
	new msg[256];
	new code_prefix[64]; // HTTP, system or internal
	new solution[256];
	switch(type) {
		case ERROR_RELOAD: {
			error_dialog = 1;
			show_code = 1;
			show_solution = 1;
			get_tag_attr("TEXT", "msgcom_error_reload", "value", msg, 256);
		}
		case ERROR_SCRIPT: { // only the message
			error_dialog = 1;
			get_tag_attr("TEXT", "msgcom_error_runtime", "value", msg, 256);
		}
		case ERROR_LOAD: {
			if(error_no == LOAD_ABORTED) {
				error_dialog = 0;
				get_tag_attr("TEXT", "msgcom_error_read_cancel", "value", msg, 256);
			} else if(error_no == HTTP_TIMEOUT) {
				error_dialog = 0;
				get_tag_attr("TEXT", "msgcom_error_network_timeout", "value", msg, 256);
			} else if(error_no == LOAD_UPDATE_FAILED || error_no == LOAD_NEW_VERSION) {
				error_dialog = 0;
				get_tag_attr("TEXT", "msgcom_error_old_version", "value", msg, 256);
			} else if(error_no == LOAD_UPDATE_NETWORK) {
				error_dialog = 0;
				get_tag_attr("TEXT", "msgcom_error_network_connect_verify", "value", msg, 256);
			} else if(error_no == LOAD_NO_UPDATE) {
				error_dialog = 0;
				get_tag_attr("TEXT", "msgcom_error_network_update", "value", msg, 256);
			} else if(error_no == LOAD_BAD_DOCUMENT || error_no == LOAD_BAD_ROOT || error_no == LOAD_BAD_SCRIPT) {
				error_dialog = 1;
				get_tag_attr("TEXT", "msgcom_error_description", "value", msg, 256);
			} else {
				error_dialog = 1;
				show_code = 1;
				show_solution = 1;
				get_tag_attr("TEXT", "msgcom_error_read", "value", msg, 256);
			}
		}
	}

	if(show_code) {
		if(error_no >= 0) { // an HTTP status
			get_tag_attr("TEXT", "msgcom_error_http", "value", code_prefix, 64);
		} else if(-1000 < error_no < 0) { // of the system
			get_tag_attr("TEXT", "msgcom_error_system", "value", code_prefix, 64);
		} else if(error_no <= -1000) { // of bn
			get_tag_attr("TEXT", "msgcom_error_internal", "value", code_prefix, 64);
		}
	}

	if(show_solution) {
		new id[16];
		sprintf(id, "text_error_solution%d", error_no);
		get_tag_attr("TEXT", id, "value", solution, 256);
	}

	{
		new text[256];

		// Put the code and what to do in the message
		replace_all(text, msg, "\\n", "\n", 256);
		msg = text;
		new code[8];
		sprintf(code, "%s%d", code_prefix, error_no);
		replace_all(text, msg, "%ERRORNO", code, 256);
		msg = text;
		if(solution[0]) {
			append_string(msg, "\n\n", 256);
			append_string(msg, solution, 256);
		}
	}

	{
		new args[256];
		sprintf(args, "msg=%s", msg);

		// The dialog, until it is closed
		new dialog = CreateNull(Disp2D(0));
		SetPos(dialog, screen_w / 2, screen_h / 2, 0.0, 0);
		if(error_dialog) {
			AttachScript(dialog, _, "confirm_err", args);
		} else {
			AttachScript(dialog, _, "confirm_d", args);
		}
		SetPubVar(dialog, "manager", Self());
		while(SCRIPT_FINISHED != ScriptState(dialog)) {
			sleep;
		}
	}

	Destroy(Scene(0)); // closes the page
}
