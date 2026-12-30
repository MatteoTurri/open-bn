// /opt0/bn/script/photo/usb_process.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The import of photos into new albums of the library, from a USB device or the download folder

#include <core>
#include <bn>

#pragma dynamic 1280

#pragma library "photo"
native photoListClear();
native photoListAdd(const path[]);
native photoListNum();
native photoListGet(index, const buf[], maxlength);

// From the UTC of the database to local time, written in the two notations
native photoDateGetFromDB(const date_str[], maxlength, date_notation, time_notation);
native photoSJIStoUTF8(const dest[], const src[]);
native photoUTF8toSJIS(const dest[], const src[]);
#pragma library

#include "photodb.inc"

TAG(fourcc[])
{
	return swapchars(fourcc[0]);
}

// Sleeps until msg arrives
wait_message(msg, &a, &b=0, &c=0, &d=0)
{
	while(!FindMessage(msg, a, b, c, d)) {
		sleep;
	}
}

wait_message_str(msg, text[], maxlen)
{
	while(!FindMessageStr(msg, text, maxlen)) {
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

// Copies count characters; maxlen is in cells
copy_head(dest[], src[], count, maxlen)
{
	new len = strlen(src);

	if(!is_packed(src)) { // a cell for each character
		count = count * 4;
	}
	count = min(count, maxlen * 4);
	count = min(count, len);

	// Whole cells first
	new cells = count / 4;
	new rest = count % 4;
	for(new i; i < cells; i++) {
		dest[i] = src[i];
	}

	// Then the last characters
	for(new j = cells * 4; j - cells * 4 < rest; j++) {
		dest{j} = src{j};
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

set_wnd_var_int(name[], value)
{
	new vars = domFindTag(domRoot(), "__wndvar__", _, 0);

	if(!vars) { // the first variable of the window
		vars = domInsertTag(domFirstChild(domRoot(), ""), "__wndvar__");
	}
	new node = domFindTag(vars, "__wndvar_int__", name, 0);
	if(!node) { // a new one
		node = domAddTag(vars, "__wndvar_int__");
		domSetData(node, "id", name);
	}
	new text[8];
	sprintf(text, "%d", value);
	domSetData(node, "value", text);
}

// Returns 0 if there is no such variable
get_wnd_var_int(name[], &value)
{
	new vars = domFindTag(domRoot(), "__wndvar__", _, 0);

	if(!vars) { // the window has no variables
		return 0;
	}
	new node = domFindTag(vars, "__wndvar_int__", name, 0);
	if(!node) { // no such variable
		return 0;
	}
	new text[8];
	domGetData(node, "value", text, 8);
	value = atoi(text);
	return 1;
}

new g_photo_db_name[] = "photo";

wait_database()
{
	new status;

	for(;;) {
		status = datSync();
		if(0 != status) {
			return status;
		}
		sleep;
	}
	return 0;
}

// Shows the TEXT of result: msg0 from 0 on, msg1 to msg5 for -1 to -5
show_result_message(result, msg0[], detail0[] = "", msg1[], detail1[] = "", msg2[], detail2[] = "", msg3[],
		detail3[] = "", msg4[], detail4[] = "", msg5[], detail5[] = "")
{
	new text[256] = {0};
	new detail[128] = {0};

	if(result > 0) {
		result = 0;
	}
	switch(result) {
		case 0: {
			get_tag_attr("TEXT", msg0, "value", text, 256);
			if(strlen(detail0) > 0) { // a second line
				get_tag_attr("TEXT", detail0, "value", detail, 128);
				sprintf(text, "%s\n%s", text, detail);
			}
		}
		case -1: {
			get_tag_attr("TEXT", msg1, "value", text, 256);
			if(strlen(detail1) > 0) {
				get_tag_attr("TEXT", detail1, "value", detail, 128);
				sprintf(text, "%s\n%s", text, detail);
			}
		}
		case -2: {
			get_tag_attr("TEXT", msg2, "value", text, 256);
			if(strlen(detail2) > 0) {
				get_tag_attr("TEXT", detail2, "value", detail, 128);
				sprintf(text, "%s\n%s", text, detail);
			}
		}
		case -3: {
			get_tag_attr("TEXT", msg3, "value", text, 256);
			if(strlen(detail3) > 0) {
				get_tag_attr("TEXT", detail3, "value", detail, 128);
				sprintf(text, "%s\n%s", text, detail);
			}
		}
		case -4: {
			get_tag_attr("TEXT", msg4, "value", text, 256);
			if(strlen(detail4) > 0) {
				get_tag_attr("TEXT", detail4, "value", detail, 128);
				sprintf(text, "%s\n%s", text, detail);
			}
		}
		case -5: {
			get_tag_attr("TEXT", msg5, "value", text, 256);
			if(strlen(detail5) > 0) {
				get_tag_attr("TEXT", detail5, "value", detail, 128);
				sprintf(text, "%s\n%s", text, detail);
			}
		}
	}

	if(strlen(text) > 0) { // no text, no dialog
		show_message(text, "");
		return 1;
	}
	return 0;
}

public focus; // of the dialogs, set by the page

#include <float>

// Waits until the dialog is closed
show_message(msg[], ok_label[])
{
	new args[256];

	sprintf(args, "msg=%s;ok=%s", msg, ok_label);
	new dialog = CreateNull(Disp2D(0));
	SetPos(dialog, 320.0, 240.0, 0.0, 0); // the middle of the screen
	AttachScript(dialog, _, "confirm_d", args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", focus);
	while(SCRIPT_FINISHED != ScriptState(dialog)) {
		sleep;
	}
	Destroy(dialog);
	return;
}

// Returns 0 for yes, 1 for no or a cancel
ask_yes_no(msg[], msg2[], msg3[], default_yes)
{
	new args[256];
	new text[128];
	new yes_label[32];
	new no_label[32];

	get_tag_attr("TEXT", msg, "value", text, 128);
	if(strlen(msg2) > 0) {
		new line[128];
		get_tag_attr("TEXT", msg2, "value", line, 128);
		append_string(text, "\n", 128);
		append_string(text, line, 128);
	}

	if(strlen(msg3) > 0) {
		new line[128];
		get_tag_attr("TEXT", msg3, "value", line, 128);
		append_string(text, "\n", 128);
		append_string(text, line, 128);
	}

	get_tag_attr("TEXT", "msgphoto_common_yes", "value", yes_label, 32);
	get_tag_attr("TEXT", "msgphoto_common_no", "value", no_label, 32);
	sprintf(args, "msg=%s;yes=%s;no=%s", text, yes_label, no_label);
	new dialog = CreateNull(Disp2D(0));
	SetPos(dialog, 320.0, 240.0, 0.0, 0);
	AttachScript(dialog, _, "confirm_yesno", args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", focus);
	if(default_yes) {
		SetPubVar(dialog, "select", 0);
	} else {
		SetPubVar(dialog, "select", 1);
	}
	while(SCRIPT_FINISHED != ScriptState(dialog)) {
		sleep;
	}
	new answer = GetPubVar(dialog, "select");
	Destroy(dialog);

	// Cancelled
	if(answer == -1) {
		answer = 1;
	}
	return answer;
}

// The messages are ids of TEXT; with breakflag a cancel also sets ProgressCancelFlag
open_progress_window(msg[], msg2[], msg3[], cancel[], breakflag[])
{
	new window = CreateNull(Disp2D(0));
	{
		new args[256];
		new text[64];
		new arg[64];
		get_tag_attr("TEXT", msg, "value", text, 64);
		sprintf(args, "msg=%s;", text);
		if(strlen(msg2) > 0) {
			get_tag_attr("TEXT", msg2, "value", text, 64);
			sprintf(arg, "msg2=%s;", text);
			append_string(args, arg, 256);
		}

		if(strlen(msg3) > 0) {
			get_tag_attr("TEXT", msg3, "value", text, 64);
			sprintf(arg, "msg3=%s;", text);
			append_string(args, arg, 256);
		}

		if(strlen(cancel) > 0) {
			get_tag_attr("TEXT", cancel, "value", text, 64);
			sprintf(arg, "cancel=%s;", text);
			append_string(args, arg, 256);
		}

		if(strlen(breakflag) > 0) {
			get_tag_attr("TEXT", cancel, "value", text, 64); // any text will do
			sprintf(arg, "breakflag=%s;", text);
			append_string(args, arg, 256);
		}

		SetPos(window, 320.0, 240.0, 0.0, 0);
		AttachScript(window, _, "progress_window", args);
		SetPubVar(window, "manager", Self());
		SetPubVar(window, "focus", focus);
	}

	return window;
}

// The last sub in str, ignoring case, or -1
find_last_nocase(str[], sub[])
{
	new len = strlen(str);
	new sub_len = strlen(sub);
	new skip;
	new j;
	new matched;

	while(skip < len) { // skip counts from the end
		while(skip < len) { // to the last character of sub
			if(toupper(str{len - 1 - skip}) == toupper(sub{sub_len - 1})) {
				break;
			}
			skip++;
		}

		if(skip >= len) {
			return -1;
		}
		matched = 1;
		j = 0;
		while(skip + j < len && j < sub_len && matched) {
			if(toupper(str{len - 1 - skip - j}) != toupper(sub{sub_len - 1 - j})) {
				matched = 0;
				skip++;
				break;
			}
			j++;
		}

		if(matched) {
			return len - skip - j;
		}
	}

	return -1;
}

// Puts no terminator: dest must hold zeros
copy_tail(dest[], src[], start, maxlen)
{
	new i;
	new max_chars;
	new count = strlen(src) - start;
	max_chars = maxlen * 4;
	for(i = 0; i < count && i < max_chars; i++) {
		dest{i} = src{i + start};
	}
	return;
}

// From the last dot on, without a terminator
get_extension(dest[], path[], maxlen)
{
	new count;
	new i;
	new max_chars;
	new dot = find_last_nocase(path, "."); // NOTE: bug: -1 without a dot: copies from the byte before path

	count = strlen(path) - dot;
	max_chars = maxlen * 4;
	for(i = 0; i < count && i < max_chars; i++) {
		dest{i} = path{i + dot};
	}
	return;
}

// Doubles the single quotes; returns -1 if dest is full
escape_quotes(dest[], src[], maxlen)
{
	new len = strlen(src);
	new max_chars = maxlen * 4 - 2;
	new out;

	for(new i; i < len && out < max_chars; i++) {
		if(src{i} == '\'') {
			dest{out++} = '\'';
			dest{out++} = '\'';
		} else {
			dest{out++} = src{i};
		}
	}

	dest{out++} = 0;
	if(out >= max_chars) {
		return -1;
	}
	return 0;
}

// Puts the digit 0 in the place of each single quote
replace_quotes(text[])
{
	new len = strlen(text);

	for(new i; i < len; i++) {
		if(text{i} == '\'') {
			text{i} = '0';
		}
	}
	return;
}

ends_with_nocase(str[], suffix[])
{
	new len = strlen(str);
	new suffix_len = strlen(suffix);

	for(new i; i < suffix_len; i++) {
		if(toupper(str{len - 1 - i}) != toupper(suffix{suffix_len - 1 - i})) {
			return 0;
		}
	}
	return 1;
}

// Puts a number before the extension until no file has the name; returns -2 on an error
make_unique_url(url[], maxlen)
{
	new status;
	new n;
	new ext[4];
	new base[128];

	replace_quotes(url); // each one becomes a 0
	new dot = find_last_nocase(url, ".");
	get_extension(ext, url, 4);
	copy_head(base, url, dot, 128);
	for(;;) {
		new st_mode;
		new st_size;
		status = fileLstat(url, st_mode, st_size);
		printf("dst_url check %d , %s\n", status, url);
		if(status == -2) { // the name is free
			break;
		} else {
			if(status < 0) {
				return -2;
			}
			sprintf(url, "%s%d%s", base, n, ext, maxlen); // the name is taken
			n++;
		}
		sleep;
	}

	return 0;
}

// Waits for fileSync; the bar of progress_win goes from from to to
wait_file_op(&status, &error, progress_win, from, to)
{
	new percent;

	for(;;) {
		status = fileSync(percent, error);
		if(progress_win) {
			SetPubVar(progress_win, "progress", from + percent * (to - from) / 100);
		}
		if(status < 0) { // no operation
			return -1;
		}
		if(status == FILESYNC_DONE) {
			if(0 != error) { // it has failed
				return -1;
			}
			break;
		}
		sleep;
	}

	return 0;
}

// Returns how many there are, 0 without a USB device, -1 on an error
select_albums(kind)
{
	new status;

	if(ALBUM_LIBRARY == kind) { // info_type 3: an album
		status = datSQLExec("SELECT *, oid FROM sce_photo WHERE info_type = 3 ORDER BY create_date DESC");
	} else if(kind == ALBUM_FAVORITE) { // info_type 4: a favorite album
		new sql[128];
		sprintf(sql, "SELECT *, oid FROM sce_photo WHERE info_type = 4 ORDER BY create_date DESC");
		status = datSQLExec(sql);
	} else {
		if(kind == ALBUM_DISC) {
			return 1;
		}
		if(kind == ALBUM_USB) {
			new usb_found;
			get_wnd_var_int("usb_found", usb_found); // kept by usb_media_check
			set_wnd_var_int("usb_invalid", 0);
			if(usb_found) {
				new mount_dir[64];
				get_tag_attr("TEXT", "text_USBMOUNT", "value", mount_dir, 64);
				status = datFind("image", mount_dir); // its image files
				printf("get photo from %s\n", mount_dir);
			} else {
				return 0; // no device
			}
		}
	}

	if(0 != status) {
		return -1;
	}
	status = wait_database();
	if(status < 0) {
		return -1;
	}
	return datGetNum();
}

// db_mode is an ALBUM_* of photodb.inc
open_photo_db(db_mode)
{
	new ret;

	if(ALBUM_LIBRARY == db_mode || db_mode == ALBUM_FAVORITE) {
		ret = datOpen(DAT_DATABASE, g_photo_db_name, DAT_ORDER_MTIME_DESC);
	} else if(db_mode == ALBUM_USB) {
		ret = datOpen(DAT_FILE_LIST, "", DAT_ORDER_NAME_ASC);
	}
	if(0 != ret) {
		return -1;
	}
	ret = wait_database();
	if(ret < 0) {
		return -1;
	}
	printf("album db open %d -----------\n", db_mode);
	return 0;
}

// Returns how many there are, 0 without a USB device, -1 on an error
select_album_photos(kind)
{
	new album_uri[128];

	if(avalGetNum("PhotoAccessAlbum") <= 0) { // no album is open
		return -1;
	}
	avalGetValue("PhotoAccessAlbum", 0, album_uri, 128);
	new status;
	if(kind == PHOTOS_LIBRARY) {
		new sql[256];
		sql = "SELECT *, oid FROM sce_photo WHERE info_type = 1 AND album_uri = '"; // 1: a photo
		append_string(sql, album_uri, 256);
		append_string(sql, "' ORDER BY create_date,title", 256);
		status = datSQLExec(sql);
	} else if(kind == PHOTOS_FAVORITE) {
		new sql[256];
		sql = "SELECT *, oid FROM sce_photo WHERE info_type = 2 AND album_uri = '"; // 2: a photo of a favorite album
		append_string(sql, album_uri, 256);
		append_string(sql, "' ORDER BY create_date,title", 256);
		status = datSQLExec(sql);
	} else if(kind == PHOTOS_USB) { // the album is the whole device
		new usb_found;
		get_wnd_var_int("usb_found", usb_found);
		set_wnd_var_int("usb_invalid", 0);
		if(usb_found) {
			new mount_dir[64];
			get_tag_attr("TEXT", "text_USBMOUNT", "value", mount_dir, 64);
			status = datFind("image", mount_dir);
			printf("get photo from %s\n", mount_dir);
		} else {
			return 0;
		}
	}

	if(0 != status) {
		return -1;
	}
	status = wait_database();
	if(status < 0) {
		return -1;
	}
	return datGetNum();
}

open_thumb_db(kind)
{
	new status = -1;

	if(kind == PHOTOS_LIBRARY || kind == PHOTOS_FAVORITE) {
		status = datOpen(DAT_DATABASE, g_photo_db_name, DAT_ORDER_MTIME_DESC);
	} else if(kind == PHOTOS_USB) {
		status = datOpen(DAT_FILE_LIST, "", DAT_ORDER_NAME_ASC);
	}
	if(0 != status) {
		return -1;
	}
	status = wait_database();
	if(status < 0) {
		return -1;
	}
	printf("thumb db open %d -----------\n", kind);
	return 0;
}

new g_album_db_state = DB_CLOSED; // not read
new g_thumb_db_state = DB_CLOSED; // not read

open_album_db(kind, server)
{
	open_album_table(kind, server);
	return select_album_rows(kind, server);
}

// server is an object with photo_db, or 0
open_album_table(kind, server)
{
	new status;

	if(server) {
		SendMessage(server, TAG("OPEN"), kind, Self(), 0, 0); // answers "OPEN" with the status
		for(;;) {
			sleep;
			if(FindMessage(TAG("OPEN"), status)) {
				break;
			}
		}
	} else if(kind < PHOTOS_LIBRARY) { // a list of albums
		status = open_photo_db(kind);
	} else {
		status = open_thumb_db(kind);
	}
	if(kind < PHOTOS_LIBRARY) {
		g_album_db_state = DB_OPEN;
	} else {
		g_thumb_db_state = DB_OPEN;
	}
	return status;
}

// Returns how many there are, -1 on an error
select_album_rows(kind, server)
{
	new count;

	if(server) {
		SendMessage(server, TAG("FIND"), Self(), 0, 0, 0); // answers "DNUM" with the count
		for(;;) {
			sleep;
			if(FindMessage(TAG("DNUM"), count)) {
				break;
			}
		}
	} else if(kind < PHOTOS_LIBRARY) { // a list of albums
		count = select_albums(kind);
	} else {
		count = select_album_photos(kind);
	}
	if(kind < PHOTOS_LIBRARY) {
		g_album_db_state = DB_READY;
	} else {
		g_thumb_db_state = DB_READY;
	}
	return count;
}

// Reads a FIELD_* of photo index; for album_kind -1 field is a column
get_photo_field(index, field, text[], album_kind, server, maxlen)
{
	new ret;
	new column;

	if(ALBUM_LIBRARY == album_kind || album_kind == ALBUM_FAVORITE) { // a list of albums
		switch(field) {
			case FIELD_URL: {
				column = COL_CONTENT_URI;
			}
			case FIELD_ALBUM_NAME: {
				column = COL_ALBUM_NAME;
			}
			case FIELD_ALBUM_URI: {
				column = COL_ALBUM_URI;
			}
			case FIELD_DATE: {
				column = COL_CREATE_DATE;
			}
			case FIELD_OID: {
				column = COL_OID;
			}
			default: {
				return -1;
			}
		}
	} else if(album_kind == PHOTOS_LIBRARY || album_kind == PHOTOS_FAVORITE) { // the photos of an album
		switch(field) {
			case FIELD_URL: {
				column = COL_CONTENT_URI;
			}
			case FIELD_ALBUM_NAME: {
				column = COL_ALBUM_NAME;
			}
			case FIELD_TITLE: {
				column = COL_TITLE;
			}
			case FIELD_DATE: {
				column = COL_CREATE_DATE;
			}
			case FIELD_OID: {
				column = COL_OID;
			}
			default: {
				return -1;
			}
		}
	} else if(album_kind == ALBUM_USB || album_kind == PHOTOS_USB) { // a USB storage device
		switch(field) {
			case FIELD_URL: {
				column = USB_COL_PATH;
			}
			case FIELD_ALBUM_NAME: {
				get_tag_attr("TEXT", "msgphoto_menu_camera", "value", text, maxlen); // one name for all
				return 0;
			}
			case FIELD_TITLE: {
				column = USB_COL_NAME;
			}
			default: {
				return -1;
			}
		}
	} else {
		column = field;
	}
	if(server) { // ask it with "DGET" index, column
		SendMessage(server, TAG("DGET"), index, column, Self(), 0);
		for(;;) {
			sleep;
			if(FindMessageStr(TAG("DERR"), text, maxlen)) { // there is none
				ret = -1;
				break;
			}
			if(FindMessageStr(TAG("DSTR"), text, maxlen)) {
				break;
			}
		}
	} else {
		ret = datGetData(index, column, text, maxlen);
	}
	if((album_kind == ALBUM_USB || album_kind == PHOTOS_USB) && column == USB_COL_NAME) { // redundant as written
	}
	if(field == FIELD_DATE) { // in the notations of the settings
		new time_notation = GetSystemParam(SYS_TIME_NOTATION);
		new date_notation = GetSystemParam(SYS_DATE_NOTATION);
		photoDateGetFromDB(text, maxlen, date_notation, time_notation);
	}

	return ret;
}

// Returns -3 with more than MAX_ITEMS albums, -1 on an error
check_album_count(kind, adding)
{
	new count = kind;

	if(ALBUM_LIBRARY == kind) {
		if(!get_wnd_var_int("PhotoLibraryNum", count)) {
			return -1;
		}
	} else if(kind == ALBUM_FAVORITE) {
		count = 1; // the favorites are not counted
	}
	printf("photo album num check %d ----------\n", count);
	if(count + adding > MAX_ITEMS) {
		return -3;
	}
	if(count < 0) {
		return -1;
	}
	return 0;
}

// The directories of the photos
new g_pfs_contents[] = "pfs:/__contents/";
new g_contents_dir[] = "pfs:/__contents/contents/";
new g_photo_dir[] = "pfs:/__contents/contents/photo/";
new g_photo_tmp_dir[] = "pfs:/__contents/contents/photo/tmp/";
new g_not_found = -2; // what fileLstat says of a missing file

// Returns 0 if there is room, -4 if not, -2 on an error
check_pfs_free(need_kb)
{
	new ret;
	new free_kb;

	ret = fileGetFreeSize(g_pfs_contents, free_kb);
	printf("check pfs free %d Mb, req %d Kbyte\n", free_kb / 1024, need_kb);
	if(ret < 0) {
		return -2;
	}
	if(free_kb <= need_kb) {
		return -4;
	}
	return 0;
}

make_photo_dirs()
{
	new st_mode;
	new st_size;
	new ret = fileLstat(g_contents_dir, st_mode, st_size);

	if(ret == g_not_found) { // not there yet
		ret = fileMkdir(g_contents_dir);
		if(ret < 0) {
			return -2;
		}
	} else if(ret < 0) {
		return -2;
	}
	ret = fileLstat(g_photo_dir, st_mode, st_size);
	if(ret == g_not_found) {
		ret = fileMkdir(g_photo_dir);
		if(ret < 0) {
			return -2;
		}
	} else if(ret < 0) {
		return -2;
	}
	return 0;
}

// Empties the tmp directory of the photos, or makes it
prepare_photo_tmp(progress_win, from, to)
{
	printf("check filetmp\n");
	new st_mode;
	new st_size;
	new ret = make_photo_dirs();
	if(ret < 0) {
		return -2;
	}
	ret = fileLstat(g_photo_tmp_dir, st_mode, st_size);
	if(ret == g_not_found) {
		ret = fileMkdir(g_photo_tmp_dir);
		if(ret < 0) {
			return -2;
		}
	} else if(ret >= 0) {
		ret = fileDelete(g_photo_tmp_dir); // with all that is in it
		if(ret < 0) {
			return -2;
		}
		new error;
		if(wait_file_op(ret, error, progress_win, from, to) < 0) {
			if(ret < 0) {
				return -2;
			}
		}
		ret = fileMkdir(g_photo_tmp_dir);
		if(ret < 0) {
			return -2;
		}
	} else if(ret < 0) {
		return -2;
	}
	return 0;
}

clear_photo_tmp(progress_win, from, to)
{
	printf("clear filetmp\n");
	new st_mode;
	new st_size;
	new ret = fileLstat(g_photo_tmp_dir, st_mode, st_size);
	if(ret >= 0) {
		ret = fileDelete(g_photo_tmp_dir);
		if(ret < 0) {
			return -2;
		}
		new error;
		if(wait_file_op(ret, error, progress_win, from, to) < 0) {
			if(ret < 0) { // NOTE: bug: ret is 1 when the deletion fails: 0 is returned
				return -2;
			}
		}
	} else {
		if(ret == g_not_found) { // nothing to delete
			return 0;
		}
		if(ret < 0) {
			return -2;
		}
	}

	return 0;
}

// dest gets the new path; returns 1 without src, if missing_ok
move_to_photo_tmp(dest[], src[], missing_ok, ignored, progress_win, from, to)
{
	printf("move to filetmp\n");
	new st_mode;
	new st_size;
	new ret = fileLstat(src, st_mode, st_size);
	if(ret == g_not_found) {
		if(missing_ok) {
			return 1;
		}
		return -2;
	}

	new name[64];
	new slash = find_last_nocase(src, "/"); // the name comes after it
	copy_tail(name, src, slash + 1, 64);
	sprintf(dest, "%s%s", g_photo_tmp_dir, name, ignored); // ignored has no format
	printf("MOVE to TMP name = %s\n", src);
	ret = fileMove(src, dest);
	if(ret < 0) {
		return -2;
	}
	new error;
	if(wait_file_op(ret, error, progress_win, from, to) < 0) {
		if(ret < 0) {
			return -2;
		}
		if(error == 2) { // NOTE: bug: the other errors of the move are ignored
			return -4; // no space left
		}
	}

	return 0;
}

// Returns 1 if src is missing and missing_ok
copy_to_photo_tmp(dest[], src[], missing_ok, ignored, progress_win, from, to)
{
	printf("copy to filetmp\n");
	new st_mode;
	new st_size;
	new ret = fileLstat(src, st_mode, st_size);
	if(ret == g_not_found) {
		if(missing_ok) {
			return 1;
		}
		return -2;
	}

	new name[64];
	new slash = find_last_nocase(src, "/"); // the name comes after it
	copy_tail(name, src, slash + 1, 64);
	sprintf(dest, "%s%s", g_photo_tmp_dir, name, ignored); // ignored has no format
	printf("COPY to TMP name = %s\n", src);
	new error;
	ret = fileCopy(src, dest);
	if(ret < 0) {
		return -2;
	}
	if(wait_file_op(ret, error, progress_win, from, to) < 0) {
		if(ret < 0) {
			return -2;
		}
		if(error == 2) { // NOTE: bug: the other errors of the copy are ignored
			return -4; // no space left
		}
	}

	return 0;
}

// Returns 1 if src is missing and missing_ok
move_from_photo_tmp(dest[], src[], missing_ok)
{
	printf("move from filetmp\n");
	new st_mode;
	new st_size;
	new ret = fileLstat(src, st_mode, st_size);
	if(ret == g_not_found) {
		if(missing_ok) {
			return 1;
		}
		return -2;
	}

	printf("MOVEfrom DST name = %s\n", dest);
	ret = fileMove(src, dest);
	if(ret < 0) {
		return -2;
	}
	if(wait_file_op(ret, st_mode, 0, 0, 100) < 0) {
		if(ret < 0) { // NOTE: bug: ret is 1 when the move fails: 0 is returned
			return -2;
		}
	}

	return 0;
}

// Moves the images of the download folder into new albums; not used
public pc_checkin_process()
{
	new ret;
	new progress_win;
	new sql_proc;

	ret = datOpen(DAT_FILE_LIST, "", DAT_ORDER_NAME_ASC);
	if(0 != ret) {
		return -1;
	}
	ret = wait_database();
	if(ret < 0) {
		return -1;
	}
	ret = datFind("image", "file:/net/download");
	if(0 != ret) {
		return -1;
	}
	ret = wait_database();
	if(ret < 0) {
		return -1;
	}
	new total = datGetNum();
	printf("down_load db num %d\n", total);
	if(total < 0) {
		datClose();
		return -1;
	}
	if(0 == total) {
		printf("No image data found in download!!\n");
		datClose();
		return 0;
	}

	{
		new answer = ask_yes_no("msgphoto_hddimport_copy_found1", "msgphoto_hddimport_copy_found2",
				"msgphoto_hddimport_copy_ask1", 0);
		if(0 != answer) {
			return -1;
		}
	}

	{
		// Is there room for all of them?
		new size_kb;
		new url[128];
		{
			new i;
			for(; i < total; i++) {
				new st_mode;
				new st_size;
				get_photo_field(i, FIELD_URL, url, PHOTOS_USB, 0, 128);
				ret = fileLstat(url, st_mode, st_size);
				if(ret != g_not_found) {
					size_kb = size_kb + (st_size + 8191) / 8192 * 8; // in blocks of 8 KB
				} else if(ret < 0) {
					ret = -2;
					goto done;
				}
			}
		}

		ret = check_pfs_free(size_kb);
		if(ret < 0) {
			goto done;
		}
	}

	progress_win = open_progress_window("msgphoto_hddimport_copy", "msgphoto_warn_console_power", "", "", "");
	new album_no; // the albums made so far
	new done_count; // photos done
	new progress;
	new batch; // photos of this album
	new album_name[16];
	new create_date[32];
	new album_uri[128];
	new photo_dir[128];

	// Where the albums go
	copy_string(photo_dir, g_contents_dir, 128);
	fileMkdir(photo_dir);
	append_string(photo_dir, "photo/", 128);
	fileMkdir(photo_dir);
	next_album: // with up to MAX_ITEMS photos
	ret = prepare_photo_tmp(0, 0, 0);
	if(ret < 0) {
		goto done;
	}
	sql_proc = CreateNull(Self());
	AttachScript(sql_proc, "usb_sql_process");
	name_album:
	{
		new year;
		new month;
		new day;
		new hour;
		new minute;
		new second;
		date(year, month, day, 1);
		time(hour, minute, second, 1);
		sprintf(create_date, "%04d/%02d/%02d %02d:%02d:%02d", year, month, day, hour, minute, second);
		sprintf(album_name, "%04d-%02d-%02d_%02d-%02d-%02d", year, month, day, hour, minute, second);
	}

	copy_string(album_uri, photo_dir, 128);
	append_string(album_uri, album_name, 128);
	append_string(album_uri, "/", 128);
	printf("create new album %s\n", album_uri);
	sleep;
	SendMessageStr(sql_proc, TAG("AURI"), album_uri);
	batch = total - done_count;
	{
		// Rows that the album has already
		new exists;
		new photo_count;
		wait_message(TAG("EXST"), exists, photo_count, ret);
		if(ret < 0) {
			ret = -1;
			goto done;
		}
		if(!exists) {
			ret = check_album_count(ALBUM_LIBRARY, 1);
			if(ret < 0) {
				goto done;
			}
		}

		if(photo_count + batch > MAX_ITEMS) {
			batch = MAX_ITEMS - photo_count;
		}
	}

	// The album is full: another one
	if(batch <= 0) {
		album_no++;
		SendMessage(sql_proc, TAG("AOTH"), 1, 0, 0, 0);
		goto name_album;
	}

	SendMessage(sql_proc, TAG("AOTH"), 0, 0, 0, 0);
	printf("import data num %d\n", batch);
	get_tag_attr("TEXT", "msgphoto_hddimport_title_album", "value", album_name, 16);

	// A number from the second album on
	if(album_no > 0) {
		sprintf(album_name, "%s%d", album_name, album_no);
	}
	SendMessageStr(sql_proc, TAG("ALBM"), album_name);
	SendMessageStr(sql_proc, TAG("DATE"), create_date);
	for(new i = done_count; i < batch + done_count; i++) {
		new dst_url[128];
		new src_url[128];
		new title[128];
		new ext[16];
		get_photo_field(i, FIELD_URL, src_url, PHOTOS_USB, 0, 128);
		get_extension(ext, src_url, 16);
		get_photo_field(i, FIELD_TITLE, title, PHOTOS_USB, 0, 128);
		if(!ends_with_nocase(title, ext)) {
			append_string(title, ext, 128);
		}
		if(strlen(src_url) <= 0) {
			ret = -1;
			goto done;
		}
		sprintf(dst_url, "%s%s", album_uri, title);
		printf("dl  src: %s\n", src_url);
		printf("hdd dst: %s\n", dst_url);
		ret = make_unique_url(dst_url, 128);
		if(ret < 0) {
			ret = -2;
			goto done;
		}
		new tmp_url[128];

		// The file goes to the tmp directory
		ret = move_to_photo_tmp(tmp_url, src_url, 0, 128, 0, 0, 0);
		if(ret < 0) {
			goto done;
		}
		progress = (i + 1) * 99 / total; // 99 at most
		SetPubVar(progress_win, "progress", progress);
		if(ScriptState(sql_proc) == SCRIPT_FINISHED) {
			ret = -1;
			goto done;
		}

		// Its row, then the file goes to the album
		SendMessageStr(sql_proc, TAG("TITL"), title);
		SendMessageStr(sql_proc, TAG("CURI"), dst_url);
		for(;;) {
			new index;
			if(FindMessage(TAG("SQOK"), index)) {
				if(index == i - done_count) {
					break;
				}
			}
			if(FindMessage(TAG("SQER"), index)) {
				ret = -1;
				goto done;
			}
			sleep;
		}

		ret = move_from_photo_tmp(dst_url, tmp_url, 0);
		if(ret < 0) {
			goto done;
		}
	}

	// The last rows are written
	SendMessage(sql_proc, TAG("FNSH"), 0, 0, 0, 0);
	for(;;) {
		if(FindMessage(TAG("SQOK"), ret)) {
			break;
		}
		if(FindMessage(TAG("SQER"), ret)) {
			goto done;
		}
		sleep;
	}

	done_count = done_count + batch;
	printf("\ncurrent down load num = %d\n", done_count);
	if(total > done_count) {
		album_no++;
		if(IsValidObject(sql_proc)) {
			Destroy(sql_proc);
			sql_proc = 0;
		}
		sleep;
		goto next_album;
	}

	progress = 100; // redundant as written
	ret = clear_photo_tmp(0, 0, 0);
	if(ret < 0) {
		goto done;
	}
	done:
	if(progress_win) {
		SetPubVar(progress_win, "progress", 100);
		while(SCRIPT_FINISHED != ScriptState(progress_win)) {
			sleep;
		}
		Destroy(progress_win);
		progress_win = 0;
	}

	show_result_message(ret, "msgphoto_hddimport_copy_complete", _, "msgphoto_hddimport_copy_fail", _,
			"msgphoto_hddimport_copy_fail", _, "msgphoto_album_make_max", _, "msgphoto_copy_warn_freespace", _, "");
	printf(" ------- end = %d\n", ret);
	if(IsValidObject(sql_proc)) {
		Destroy(sql_proc);
	}
	if(IsValidObject(progress_win)) {
		Destroy(progress_win);
	}
	if(ret < 0) {
		return -1;
	}
	return 0;
}

// Copies the photos of the USB device into new albums, until done or cancelled
public usb_checkin_process()
{
	new ret = -1;
	new progress_win;
	new sql_proc;
	new invalid;

	ret = ask_yes_no("msgphoto_pict_checkinall_ask", "", "", 1);
	if(0 != ret) {
		return -1;
	}
	if(get_wnd_var_int("usb_invalid", invalid)) {
		if(0 != invalid) { // the device was removed
			ret = -2;
			goto done;
		}
	}

	{
		new data_size;

		// The size of the photos, from the photo page
		if(get_wnd_var_int("PhotoDataSize", data_size)) {
			ret = check_pfs_free(data_size);
			if(ret < 0) {
				goto done;
			}
		} else {
			ret = -1;
			goto done;
		}
	}

	ret = check_album_count(ALBUM_LIBRARY, 1);
	if(ret < 0) {
		goto done;
	}
	progress_win = open_progress_window("msgphoto_pict_checkin", "msgphoto_warn_external_device_eject",
			"msgphoto_warn_console_power", "msgphoto_common_cancel", "break");
	new total = open_album_db(PHOTOS_USB, 0);
	printf("new db opened %d\n", total);
	if(total < 0) {
		ret = -1;
		goto done;
	}
	if(get_wnd_var_int("usb_invalid", invalid)) {
		if(0 != invalid) {
			ret = -2;
			goto done;
		}
	}

	new album_no; // not read
	new done_count; // photos done
	new progress;
	new create_date[32];
	new album_name[64];
	new batch; // photos of this album
	new album_uri[128];
	new photo_dir[128];
	copy_string(photo_dir, g_contents_dir, 128);
	fileMkdir(photo_dir);
	append_string(photo_dir, "photo/", 128);
	fileMkdir(photo_dir);
	next_album: // with up to MAX_ITEMS photos
	ret = prepare_photo_tmp(0, 0, 0);
	if(ret < 0) {
		goto done;
	}
	sql_proc = CreateNull(Self());
	AttachScript(sql_proc, "usb_sql_process"); // writes the rows
	name_album:
	{
		new year;
		new month;
		new day;
		new hour;
		new minute;
		new second;
		date(year, month, day, 1); // in UTC
		time(hour, minute, second, 1);
		sprintf(create_date, "%04d/%02d/%02d %02d:%02d:%02d", year, month, day, hour, minute, second);
		sprintf(album_name, "%04d-%02d-%02d_%02d-%02d-%02d", year, month, day, hour, minute, second);
	}

	copy_string(album_uri, photo_dir, 128);
	append_string(album_uri, album_name, 128);
	append_string(album_uri, "/", 128);
	printf("create new album %s\n", album_uri);
	{
		// The album is named after the local time
		new year;
		new month;
		new day;
		new hour;
		new minute;
		new second;
		date(year, month, day, 0);
		time(hour, minute, second, 0);
		sprintf(album_name, "%04d/%02d/%02d %02d:%02d:%02d", year, month, day, hour, minute, second);
	}

	sleep;
	if(get_wnd_var_int("usb_invalid", invalid)) {
		if(0 != invalid) {
			ret = -2;
			goto done;
		}
	}

	SendMessageStr(sql_proc, TAG("AURI"), album_uri);
	batch = total - done_count;
	{
		// Rows that the album has already
		new exists;
		new photo_count;
		wait_message(TAG("EXST"), exists, photo_count, ret);
		if(ret < 0) {
			ret = -1;
			goto done;
		}
		if(!exists) {
			ret = check_album_count(ALBUM_LIBRARY, 1);
			if(ret < 0) {
				goto done;
			}
		}

		if(photo_count + batch > MAX_ITEMS) {
			batch = MAX_ITEMS - photo_count;
		}
	}

	// The album is full: another one
	if(batch <= 0) {
		album_no++;
		SendMessage(sql_proc, TAG("AOTH"), 1, 0, 0, 0); // 1: another album
		goto name_album;
	}

	SendMessage(sql_proc, TAG("AOTH"), 0, 0, 0, 0); // 0: this one
	printf("import data num %d\n", batch);
	if(get_wnd_var_int("usb_invalid", invalid)) {
		if(0 != invalid) {
			ret = -2;
			goto done;
		}
	}

	SendMessageStr(sql_proc, TAG("ALBM"), album_name);
	SendMessageStr(sql_proc, TAG("DATE"), create_date);
	for(new i = done_count; i < batch + done_count; i++) {
		new dst_url[128];
		new src_url[128];
		new title[128];
		new ext[16];
		get_photo_field(i, FIELD_URL, src_url, PHOTOS_USB, 0, 128);
		get_extension(ext, src_url, 16);
		get_photo_field(i, FIELD_TITLE, title, PHOTOS_USB, 0, 128);
		if(!ends_with_nocase(title, ext)) {
			append_string(title, ext, 128);
		}
		if(strlen(src_url) <= 0) {
			ret = -1;
			goto done;
		}
		sprintf(dst_url, "%s%s", album_uri, title);
		printf("usb src: %s\n", src_url);
		printf("hdd dst: %s\n", dst_url);
		ret = make_unique_url(dst_url, 128);
		if(ret < 0) {
			ret = -1;
			goto done;
		}
		new tmp_url[128];
		ret = copy_to_photo_tmp(tmp_url, src_url, 0, 128, progress_win, progress, (i + 1) * 99 / total);
		if(ret < 0) {
			goto done;
		}
		progress = (i + 1) * 99 / total;
		if(get_wnd_var_int("usb_invalid", invalid)) {
			if(0 != invalid) {
				ret = -2;
				goto done;
			}
		}

		if(ScriptState(sql_proc) == SCRIPT_FINISHED) { // it has failed
			ret = -1;
			goto done;
		}

		// Its row, then the file goes to the album
		SendMessageStr(sql_proc, TAG("TITL"), title);
		SendMessageStr(sql_proc, TAG("CURI"), dst_url);
		for(;;) {
			new index;
			if(FindMessage(TAG("SQOK"), index)) {
				if(index == i - done_count) {
					break;
				}
			}

			if(FindMessage(TAG("SQER"), index)) {
				ret = -1;
				goto done;
			}
			if(get_wnd_var_int("usb_invalid", invalid)) {
				if(0 != invalid) {
					ret = -2;
					goto done;
				}
			}

			sleep;
		}

		ret = move_from_photo_tmp(dst_url, tmp_url, 0);
		if(ret < 0) {
			goto done;
		}
		{
			// Cancelled in the window
			new cancel;
			if(get_wnd_var_int("ProgressCancelFlag", cancel)) {
				if(cancel) {
					done_count = i; // the last photo done
					ret = -5;
					goto done;
				}
			}
		}

		if(get_wnd_var_int("usb_invalid", invalid)) {
			if(0 != invalid) {
				ret = -2;
				goto done;
			}
		}
	}

	// The last rows are written
	SendMessage(sql_proc, TAG("FNSH"), 0, 0, 0, 0);
	for(;;) {
		if(FindMessage(TAG("SQOK"), ret)) {
			break;
		}
		if(FindMessage(TAG("SQER"), ret)) {
			goto done;
		}
		sleep;
	}

	if(get_wnd_var_int("usb_invalid", invalid)) {
		if(0 != invalid) {
			ret = -2;
			goto done;
		}
	}

	done_count = done_count + batch;
	printf("\ncurrent down load num = %d\n", done_count);
	if(total > done_count) {
		album_no++;
		if(IsValidObject(sql_proc)) {
			Destroy(sql_proc);
			sql_proc = 0;
		}
		sleep;
		goto next_album;
	}

	progress = 100; // redundant as written
	ret = clear_photo_tmp(0, 0, 0);
	if(ret < 0) {
		goto done;
	}
	done:
	if(progress_win) {
		// The window ends by itself at 100
		if(-5 != ret) {
			SetPubVar(progress_win, "progress", 100);
		}
		while(SCRIPT_FINISHED != ScriptState(progress_win)) {
			sleep;
		}
		Destroy(progress_win);
	}

	if(-5 != ret) {
		show_result_message(ret, "msgphoto_pict_checkin_complete", _, "msgphoto_pict_checkin_fail",
				"msgphoto_pict_checkin_fail_possible", "msgphoto_pict_checkin_fail", "msgphoto_warn_usb_connect",
				"msgphoto_album_make_max", _, "msgphoto_copy_warn_freespace", _, "msgphoto_pict_checkin_cancel");
	} else { // cancelled: how many were done
		new args[256];
		new text[128];
		get_tag_attr("TEXT", "msgphoto_pict_checkin_cancel", "value", text, 128);
		sprintf(args, "msg=%s\n%d", text, done_count + 1);
		get_tag_attr("TEXT", "msgphoto_pict_checkin_passing", "value", text, 128);
		append_string(args, text, 256);
		new dialog = CreateNull(Disp2D(0));
		SetPos(dialog, 320.0, 240.0, 0.0, 0);
		AttachScript(dialog, _, "confirm_d", args);
		SetPubVar(dialog, "manager", Self());
		SetPubVar(dialog, "focus", focus);
		while(SCRIPT_FINISHED != ScriptState(dialog)) {
			sleep;
		}
		Destroy(dialog);
	}

	printf(" ------- end = %d\n", ret);
	if(IsValidObject(sql_proc)) {
		Destroy(sql_proc);
	}
	if(ret < 0) {
		return -1;
	}
	return 0;
}

new g_usb_found; // the last state of usb_found

// Keeps usb_found and usb_invalid; runs on an object of its own
public usb_media_check()
{
	new media[256];
	new found;

	g_usb_found = 0;
	set_wnd_var_int("usb_found", 0);
	set_wnd_var_int("usb_invalid", 0);
	for(;;) {
		new count = avalGetNum("BB_USB_MEDIA");
		if(count <= 0) {
			found = 0;
		} else if(count == 1) {
			new product[128]; // not read
			avalGetValue("BB_USB_MEDIA", 0, media, 256);
			if(0 == strcmp(media, "STORAGE")) {
				found = 1;
				count = avalGetNum("BB_USB_MEDIA_PRODUCT");
				if(count == 1) {
					avalGetValue("BB_USB_MEDIA_PRODUCT", 0, product, 128);
				}
			} else {
				found = 0;
			}
		} else {
			found = 0;
		}
		set_wnd_var_int("usb_found", found);
		if(g_usb_found != found) {
			if(!found) {
				set_wnd_var_int("usb_invalid", 1); // removed
			} else {
				set_wnd_var_int("usb_invalid", -1); // connected
			}
			g_usb_found = found;
		}

		sleep;
	}
}

// Writes the rows of an import, on an object of its own
public usb_sql_process()
{
	new new_album;
	new status;

	status = datOpen(DAT_DATABASE, g_photo_db_name, DAT_ORDER_MTIME_DESC);
	if(0 != status) {
		return -1;
	}
	status = wait_database();
	if(status < 0) {
		return -1;
	}
	next_album:
	new album_uri[64];
	wait_message_str(TAG("AURI"), album_uri, 64); // the directory of the album
	printf("usb_sql get AURI %s!!\n", album_uri);
	{
		new sql[128];
		new exists; // 1 if the album has a row
		new photo_count; // the photos it has
		sprintf(sql, "SELECT album_name FROM sce_photo WHERE album_uri = '%s' AND info_type=3 ", album_uri);
		printf("sql com = %s\n", sql);
		status = datSQLExec(sql);
		if(status < 0) {
			goto reply;
		}
		status = wait_database();
		if(status < 0) {
			goto reply;
		}
		exists = datGetNum();
		sprintf(sql, "SELECT title FROM sce_photo WHERE album_uri = '%s' AND info_type=1 ", album_uri);
		printf("sql com = %s\n", sql);
		status = datSQLExec(sql);
		if(status < 0) {
			goto reply;
		}
		status = wait_database();
		if(status < 0) {
			goto reply;
		}
		photo_count = datGetNum();
		reply:
		SendMessage(Parent(0), TAG("EXST"), exists, photo_count, status, 0);
		if(status < 0 || exists < 0 || photo_count < 0) {
			goto done;
		}
		new other;
		wait_message(TAG("AOTH"), other);
		if(other) {
			goto next_album;
		}
		if(0 == exists) { // the row of the album is missing
			new_album = 1;
		}
	}

	new album_name[128];
	new album_date[32];
	{
		new name[64];
		wait_message_str(TAG("ALBM"), name, 64);
		escape_quotes(album_name, name, 128);
	}

	wait_message_str(TAG("DATE"), album_date, 32);
	printf("usb_sql ALBM %s!!\n", album_name);
	printf("usb_sql DATE %s!!\n", album_date);
	new index;
	for(;;) {
		new sql[256];
		new title[64];
		new content_uri[128];
		if(FindMessage(TAG("FNSH"))) { // no more photos
			break;
		}
		if(FindMessageStr(TAG("TITL"), title, 64)) { // "TITL", then "CURI"
			new quoted_title[128];
			escape_quotes(quoted_title, title, 128);
			if(FindMessageStr(TAG("CURI"), content_uri, 128)) {
				printf("usb_sql TITL %s\n", title);
				printf("usb_sql CURI %s\n", content_uri);

				// The album, with its first photo
				if(new_album && 0 == index) {
					sprintf(sql,
							"INSERT INTO sce_photo ( info_type, album_name, title, content_uri, album_uri, create_date ) VALUES( 3, '%s', '%s', '%s', '%s', '%s')",
							album_name, album_name, content_uri, album_uri, album_date);
					printf("sql com = %s\n", sql);
					status = datSQLExec(sql);
					if(status < 0) {
						goto done;
					}
					status = wait_database();
					if(status < 0) {
						goto done;
					}

					// One album more
					new album_count;
					if(!get_wnd_var_int("PhotoLibraryNum", album_count)) {
						album_count = 0;
					}
					album_count++;
					set_wnd_var_int("PhotoLibraryNum", album_count);
					new st_mode;
					new st_size;
					status = fileLstat(album_uri, st_mode, st_size);
					if(status == g_not_found) {
						status = fileMkdir(album_uri);
						if(status < 0) {
							goto done;
						}
					} else { // it must not be there yet
						status = -1;
						goto done;
					}
				}

				{
					new create_date[64];
					new year;
					new month;
					new day;
					new hour;
					new minute;
					new second;
					date(year, month, day, 1);
					time(hour, minute, second, 1);
					sprintf(create_date, "%04d/%02d/%02d %02d:%02d:%02d", year, month, day, hour, minute, second);
					sprintf(sql,
							"INSERT INTO sce_photo ( info_type, album_name, title, content_uri, album_uri, create_date ) VALUES(1,'%s','%s','%s','%s','%s' )",
							album_name, quoted_title, content_uri, album_uri, create_date);
					printf("sql com = %s\n", sql);
					status = datSQLExec(sql);
					if(status < 0) {
						break;
					}
					status = wait_database();
					if(status < 0) {
						break;
					}
				}

				if(status >= 0) {
					SendMessage(Parent(0), TAG("SQOK"), index, 0, 0, 0); // the next photo can come
					index++;
				}
			}
		}

		sleep;
	}

	done:
	if(status < 0) {
		printf("usb sql process error!!\n");
		SendMessage(Parent(0), TAG("SQER"), status, 0, 0, 0);
		return -1;
	}

	SendMessage(Parent(0), TAG("SQOK"), 0, 0, 0, 0);
	status = wait_database();
	if(status < 0) {
		return -1;
	}
	datClose();
	return 0;
}
