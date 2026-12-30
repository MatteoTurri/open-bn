// /opt0/bn/script/photo/menu_process.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The work of the option menus on a photo or an album: move, copy, import, favorites

#include <core>
#include <bn>
#include <float>

#pragma dynamic 1560

#include "photo.inc"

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
get_tag_attr(tag[], const id[], attr[], value[], maxlen)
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

// The messages are ids of TEXT; with breakflag a cancel also sets ProgressCancelFlag
open_progress_window(msg[], const msg2[] = "", const msg3[] = "", const cancel[] = "", const breakflag[] = "")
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

// Returns -3 if the album would be too full, -1 on an error
check_album_room(album_uri[], kind, adding)
{
	new status;
	new sql[128];

	if(ALBUM_LIBRARY == kind) {
		sprintf(sql, "SELECT content_uri FROM sce_photo WHERE info_type = 1 AND album_uri = '%s'", album_uri);
	} else if(kind == ALBUM_FAVORITE) {
		sprintf(sql, "SELECT content_uri FROM sce_photo WHERE info_type = 2 AND album_uri = '%s'", album_uri);
	} else {
		return -1;
	}
	printf("sql com = %s\n", sql);
	status = datSQLExec(sql);
	if(status < 0) {
		return -1;
	}
	status = wait_database();
	if(status < 0) {
		return -1;
	}
	new count = datGetNum();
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

// The albums that update_album_covers goes through
clear_album_ids()
{
	avalDelete("AlbumID");
}

// Returns -1 if it is there already
add_album_id(album_uri[])
{
	new value[64];
	new count = avalGetNum("AlbumID");

	for(new i; i < count; i++) {
		avalGetValue("AlbumID", i, value, 64);
		if(!strcmp(value, album_uri)) {
			return -1;
		}
	}
	avalAdd("AlbumID", album_uri);
	printf("update album %s\n", album_uri);
	return 0;
}

// Adds the albums that hold the photo; returns their count, -1 on an error
collect_photo_albums(content_uri[], kind)
{
	new count;
	new sql[128];

	if(ALBUM_LIBRARY == kind) {
		sprintf(sql, "SELECT album_uri FROM sce_photo WHERE content_uri = '%s'", content_uri);
	} else if(kind == ALBUM_FAVORITE) { // only the favorite ones
		sprintf(sql, "SELECT album_uri FROM sce_photo WHERE ( info_type = 2 OR info_type = 4 ) AND content_uri = '%s'",
				content_uri);
	} else {
		return -1;
	}
	printf("sql com = %s\n", sql);
	count = datSQLExec(sql);
	if(count < 0) {
		return -1;
	}
	count = wait_database();
	if(count < 0) {
		return -1;
	}
	count = datGetNum();
	if(0 == count) {
		return 0;
	}
	if(count < 0) {
		if(count < 0) { // redundant as written
			return -1;
		}
	}

	new i;
	new rows = count;
	new album_uri[64];
	for(i = 0; i < rows; i++) {
		get_photo_field(i, 1, album_uri, -1, 0, 64); // column 1 of the rows: album_uri
		add_album_id(album_uri);
	}
	return count;
}

// Makes the first photo of each album of the list its cover
update_album_covers(kind)
{
	new status;
	new album_uri[64];
	new count = avalGetNum("AlbumID");

	for(new i; i < count; i++) {
		new select_sql[128];
		new sql[256];
		avalGetValue("AlbumID", i, album_uri, 64);
		if(ALBUM_LIBRARY == kind || kind == PHOTOS_LIBRARY) { // the favorite albums too
			sprintf(select_sql,
					"SELECT content_uri FROM sce_photo WHERE album_uri = '%s' AND info_type <= 2 ORDER BY create_date,title LIMIT 1",
					album_uri);
			sprintf(sql, "UPDATE sce_photo SET content_uri = ( %s ) WHERE album_uri = '%s' AND info_type >= 3 ",
					select_sql, album_uri);
		} else if(kind == ALBUM_FAVORITE || kind == PHOTOS_FAVORITE) { // only the favorite ones
			sprintf(select_sql,
					"SELECT content_uri FROM sce_photo WHERE album_uri = '%s' AND info_type = 2 ORDER BY create_date,title LIMIT 1",
					album_uri);
			sprintf(sql, "UPDATE sce_photo SET content_uri = ( %s ) WHERE album_uri = '%s' AND info_type = 4 ",
					select_sql, album_uri);
		}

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

	avalDelete("AlbumID"); // all done
	return status;
}

// Moves a photo to the album of "dst_album", by way of the tmp directory
public content_move_proc()
{
	new item;

	wait_message(TAG("SLCT"), item); // the photo
	new dst_album[128];
	GetArg("dst_album", dst_album, 128);
	printf("move proc, dest album = %s\n", dst_album);
	new ret;
	new progress_win;
	ret = open_album_table(PHOTOS_LIBRARY, 0);
	if(ret < 0) {
		ret = -1; // -1 to -5 choose the message
		goto done;
	}
	ret = check_album_room(dst_album, ALBUM_LIBRARY, 1);
	if(ret < 0) {
		ret = -3; // the album is full
		goto done;
	}
	progress_win = open_progress_window("msgphoto_move");
	ret = select_album_rows(PHOTOS_LIBRARY, 0);
	if(ret < 0) {
		ret = -1;
		goto done;
	}
	new progress;
	printf("selected item %d ------------------\n", item);
	{
		new src_url[128];
		get_photo_field(item, FIELD_URL, src_url, PHOTOS_LIBRARY, 0, 128);
		{
			new sql[256];
			new tmp_url[64];

			// Copy the file to the tmp directory
			ret = prepare_photo_tmp(0, 0, 0);
			if(ret < 0) {
				goto done;
			}
			ret = copy_to_photo_tmp(tmp_url, src_url, 0, 64, 0, 0, 0);
			if(ret < 0) {
				goto done;
			}
			new dst_url[64];
			{
				// Its name in the other album
				new file_name[32];
				new slash = find_last_nocase(src_url, "/");
				copy_tail(file_name, src_url, slash + 1, 32);
				copy_string(dst_url, dst_album, 64);
				append_string(dst_url, file_name, 64);
				new st_mode;
				new st_size;

				// The album may have no directory yet
				if(fileLstat(dst_album, st_mode, st_size) == g_not_found) {
					ret = fileMkdir(dst_album);
					if(ret < 0) {
						ret = -2;
						goto done;
					}
				}
			}

			ret = make_unique_url(dst_url, 64);
			if(ret < 0) {
				goto done;
			}
			{
				// A row like the old one, for the new place
				new create_date[16];
				new year;
				new month;
				new day;
				new hour;
				new minute;
				new second;
				date(year, month, day, 1); // in UTC
				time(hour, minute, second, 1);
				sprintf(create_date, "%04d/%02d/%02d %02d:%02d:%02d", year, month, day, hour, minute, second);
				new album_name_sql[128];
				sprintf(album_name_sql, "SELECT album_name FROM sce_photo WHERE album_uri = '%s' AND info_type = 3",
						dst_album);
				sprintf(sql,
						"INSERT INTO sce_photo ( info_type, album_name, title, content_uri, album_uri, create_date ) SELECT 1, ( %s ), title, '%s', '%s', '%s' FROM sce_photo WHERE info_type = 1 AND content_uri = '%s'",
						album_name_sql, dst_url, dst_album, create_date, src_url);
				printf("sql com = %s\n", sql);
				ret = datSQLExec(sql);
				if(ret < 0) {
					ret = -1;
					goto done;
				}
				ret = wait_database();
				if(ret < 0) {
					ret = -1;
					goto done;
				}
			}

			progress = progress + 33;
			SetPubVar(progress_win, "progress", progress);

			// From the tmp directory to the album
			ret = move_from_photo_tmp(dst_url, tmp_url, 0);
			if(ret < 0) {
				goto done;
			}

			// The old file and its row go
			ret = fileDelete(src_url);
			if(ret < 0) {
				ret = -2;
				goto done;
			}
			new error;
			if(wait_file_op(ret, error, progress_win, progress, progress + 33) < 0) {
				if(ret < 0) { // NOTE: bug: ret is 1 on a failure: only the row goes
					ret = -2;
					goto done;
				}
			}

			sprintf(sql, "DELETE FROM sce_photo WHERE content_uri = '%s' AND info_type =1 ", src_url);
			printf("sql com = %s\n", sql);
			ret = datSQLExec(sql);
			if(ret < 0) {
				ret = -1;
				goto done;
			}
			ret = wait_database();
			if(ret < 0) {
				ret = -1;
				goto done;
			}
			{
				// The favorites follow the file
				new album_name_sql[128];
				sprintf(album_name_sql, "SELECT album_name FROM sce_photo WHERE album_uri = '%s' AND info_type = 3",
						dst_album);
				sprintf(sql,
						"UPDATE sce_photo SET album_name = (%s), content_uri = '%s' WHERE content_uri = '%s' AND info_type <= 2 ",
						album_name_sql, dst_url, src_url);
			}

			printf("sql com = %s\n", sql);
			ret = datSQLExec(sql);
			if(ret < 0) {
				ret = -1;
				goto done;
			}
			ret = wait_database();
			if(ret < 0) {
				ret = -1;
				goto done;
			}
			progress = progress + 33;
			SetPubVar(progress_win, "progress", progress);

			// New covers, also where it was the cover
			clear_album_ids();
			add_album_id(dst_album);
			ret = collect_photo_albums(src_url, ALBUM_LIBRARY);
			if(ret < 0) {
				ret = -1;
				goto done;
			}
			ret = update_album_covers(ALBUM_LIBRARY);
			if(ret < 0) {
				ret = -1;
				goto done;
			}
			ret = clear_photo_tmp(0, 0, 0);
			if(ret < 0) {
				goto done;
			}
		}

		ret = 0;
	}

	done:
	if(progress_win) {
		// The window ends by itself at 100
		SetPubVar(progress_win, "progress", 100);
		while(SCRIPT_FINISHED != ScriptState(progress_win)) {
			sleep;
		}
		Destroy(progress_win);
	}

	show_result_message(ret, "msgphoto_move_complete", _, "msgphoto_move_fail", _, "msgphoto_move_fail", _,
			"msgphoto_move_warn_filemax", _, "msgphoto_copy_warn_freespace", _, "");
	SetPubVar(Parent(0), "menu_ret_val", ret); // for the page
	return ret;
}

// Copies a photo to the album of "dst_album"; the result is 1 for the open album
public content_copy_proc()
{
	new item;

	wait_message(TAG("SLCT"), item);
	new dst_album[128];
	GetArg("dst_album", dst_album, 128);
	printf("copy proc , dest album = %s\n", dst_album);
	new ret;
	new progress_win;
	{
		new list_path[128];
		new st_mode;
		new size_kb; // bytes, then KB in blocks of 8
		ret = photoListGet(item, list_path, 128); // the list of the page
		if(ret < 0) {
			ret = -2;
			goto done;
		}
		ret = fileLstat(list_path, st_mode, size_kb);
		if(ret != g_not_found) {
			size_kb = (size_kb + 8191) / 8192 * 8;
		} else if(ret < 0) { // the file is missing
			ret = -2;
			goto done;
		}
		ret = check_pfs_free(size_kb); // -4 without room
		if(ret < 0) {
			goto done;
		}
	}

	ret = open_album_table(PHOTOS_LIBRARY, 0);
	if(ret < 0) {
		ret = -1;
		goto done;
	}
	ret = check_album_room(dst_album, ALBUM_LIBRARY, 1);
	if(ret < 0) {
		ret = -3;
		goto done;
	}
	progress_win = open_progress_window("msgphoto_copy");
	ret = select_album_rows(PHOTOS_LIBRARY, 0);
	if(ret < 0) {
		ret = -1;
		goto done;
	}
	new progress;
	printf("selected item %d ------------------\n", item);
	{
		new src_url[128];
		new title[128]; // not read
		get_photo_field(item, FIELD_URL, src_url, PHOTOS_LIBRARY, 0, 128);
		{
			new raw_title[64];
			get_photo_field(item, FIELD_TITLE, raw_title, PHOTOS_LIBRARY, 0, 64);
			escape_quotes(title, raw_title, 128);
		}

		new tmp_url[64];

		// Copy the file to the tmp directory
		ret = prepare_photo_tmp(0, 0, 0);
		if(ret < 0) {
			goto done;
		}
		ret = copy_to_photo_tmp(tmp_url, src_url, 0, 64, 0, 0, 0);
		if(ret < 0) {
			goto done;
		}
		new dst_url[64];
		{
			// Its name in the other album
			new file_name[32];
			new slash = find_last_nocase(src_url, "/");
			copy_tail(file_name, src_url, slash + 1, 32);
			copy_string(dst_url, dst_album, 64);
			append_string(dst_url, file_name, 64);
			new st_mode;
			new st_size;
			if(fileLstat(dst_album, st_mode, st_size) == g_not_found) {
				ret = fileMkdir(dst_album);
				if(ret < 0) {
					ret = -2;
					goto done;
				}
			}
		}

		ret = make_unique_url(dst_url, 64);
		if(ret < 0) {
			goto done;
		}
		{
			// A row like the one of the photo
			new create_date[16];
			new year;
			new month;
			new day;
			new hour;
			new minute;
			new second;
			date(year, month, day, 1);
			time(hour, minute, second, 1);
			sprintf(create_date, "%04d/%02d/%02d %02d:%02d:%02d", year, month, day, hour, minute, second);
			new sql[256];
			new album_name_sql[128];
			sprintf(album_name_sql, "SELECT album_name FROM sce_photo WHERE album_uri = '%s' AND info_type = 3",
					dst_album);
			sprintf(sql,
					"INSERT INTO sce_photo ( info_type, album_name, title, content_uri, album_uri, create_date ) SELECT 1, ( %s ), title, '%s', '%s', '%s' FROM sce_photo WHERE info_type = 1 AND content_uri = '%s'",
					album_name_sql, dst_url, dst_album, create_date, src_url);
			printf("sql com = %s\n", sql);
			ret = datSQLExec(sql);
			if(ret < 0) {
				ret = -1;
				goto done;
			}
			ret = wait_database();
			if(ret < 0) {
				ret = -1;
				goto done;
			}
		}

		progress = progress + 33;
		SetPubVar(progress_win, "progress", progress);

		// From the tmp directory to the album
		ret = move_from_photo_tmp(dst_url, tmp_url, 0);
		if(ret < 0) {
			goto done;
		}
		progress = progress + 33;
		SetPubVar(progress_win, "progress", progress);

		// The cover of the album may change
		clear_album_ids();
		add_album_id(dst_album);
		ret = update_album_covers(ALBUM_LIBRARY);
		if(ret < 0) {
			ret = -1;
			goto done;
		}
		ret = clear_photo_tmp(0, 0, 0);
		if(ret < 0) {
			goto done;
		}
		{
			new current_album[64];
			avalGetValue("PhotoAccessAlbum", 0, current_album, 64);

			// For the open album the page reads its photos again
			if(!strcmp(dst_album, current_album)) {
				ret = 1;
			} else {
				ret = 0;
			}
		}
	}

	done:
	if(progress_win) {
		SetPubVar(progress_win, "progress", 100);
		while(SCRIPT_FINISHED != ScriptState(progress_win)) {
			sleep;
		}
		Destroy(progress_win);
	}

	show_result_message(ret, "msgphoto_copy_complete", _, "msgphoto_copy_fail", _, "msgphoto_copy_fail", _,
			"msgphoto_copy_warn_filemax", _, "msgphoto_copy_warn_freespace", _, "");
	SetPubVar(Parent(0), "menu_ret_val", ret);
	return ret;
}

// Imports a file of the USB device into the album of "dst_album"
public content_import_proc()
{
	new item;

	wait_message(TAG("SLCT"), item); // the file
	new dst_album[128];
	GetArg("dst_album", dst_album, 128);
	printf("import proc , dest album = %s\n", dst_album);
	new ret;
	new invalid;
	new progress_win;
	new src_url[128];
	{
		new st_mode;
		new size_kb; // bytes, then KB in blocks of 8
		ret = photoListGet(item, src_url, 128);
		if(ret < 0) {
			ret = -2;
			goto done;
		}
		ret = fileLstat(src_url, st_mode, size_kb);
		if(ret != g_not_found) {
			size_kb = (size_kb + 8191) / 8192 * 8;
		} else if(ret < 0) {
			ret = -2;
			goto done;
		}
		ret = check_pfs_free(size_kb);
		if(ret < 0) {
			goto done;
		}
	}

	ret = open_album_table(PHOTOS_LIBRARY, 0);
	if(ret < 0) {
		ret = -1;
		goto done;
	}
	if(get_wnd_var_int("usb_invalid", invalid)) {
		if(0 != invalid) { // the device was removed
			ret = -5;
			goto done;
		}
	}

	ret = check_album_room(dst_album, ALBUM_LIBRARY, 1);
	if(ret < 0) {
		ret = -3;
		goto done;
	}
	sleep;
	if(get_wnd_var_int("usb_invalid", invalid)) {
		if(0 != invalid) {
			ret = -5;
			goto done;
		}
	}

	progress_win = open_progress_window("msgphoto_pict_checkin", "msgphoto_warn_external_device_eject",
			"msgphoto_warn_console_power");
	if(get_wnd_var_int("usb_invalid", invalid)) {
		if(0 != invalid) {
			ret = -5;
			goto done;
		}
	}

	new progress;
	printf("selected item %d ------------------\n", item);
	{
		new dst_url[128];
		new title[128];
		new ext[16];
		get_extension(ext, src_url, 16);
		{
			// The name of the file is the title
			new file_name[128];
			new slash = find_last_nocase(src_url, "/");
			copy_tail(file_name, src_url, slash + 1, 128);

			// The names on the device are in Shift JIS
			photoSJIStoUTF8(file_name, file_name);
			escape_quotes(title, file_name, 128);
		}

		// The extension again, if the end was cut
		if(!ends_with_nocase(title, ext)) {
			append_string(title, ext, 128);
		}
		if(strlen(src_url) <= 0) {
			ret = -1;
			goto done;
		}
		sprintf(dst_url, "%s%s", dst_album, title);
		printf("dl  src: %s\n", src_url);
		printf("hdd dst: %s\n", dst_url);
		sleep;
		if(get_wnd_var_int("usb_invalid", invalid)) {
			if(0 != invalid) {
				ret = -5;
				goto done;
			}
		}

		new tmp_url[64];

		// Copy the file to the tmp directory
		ret = prepare_photo_tmp(0, 0, 0);
		if(ret < 0) {
			goto done;
		}
		ret = copy_to_photo_tmp(tmp_url, src_url, 0, 64, progress_win, progress, progress + 33);
		if(ret < 0) {
			goto done;
		}
		progress = progress + 33;
		if(get_wnd_var_int("usb_invalid", invalid)) {
			if(0 != invalid) {
				ret = -5;
				goto done;
			}
		}

		{
			new st_mode;
			new st_size;
			if(fileLstat(dst_album, st_mode, st_size) == g_not_found) {
				ret = fileMkdir(dst_album);
				if(ret < 0) {
					ret = -2;
					goto done;
				}
			}
		}

		ret = make_unique_url(dst_url, 128);
		if(ret < 0) {
			goto done;
		}
		{
			// The row of the new photo
			new create_date[16];
			new year;
			new month;
			new day;
			new hour;
			new minute;
			new second;
			date(year, month, day, 1);
			time(hour, minute, second, 1);
			sprintf(create_date, "%04d/%02d/%02d %02d:%02d:%02d", year, month, day, hour, minute, second);
			new sql[256];
			new album_name_sql[128];
			sprintf(album_name_sql, "SELECT album_name FROM sce_photo WHERE album_uri = '%s' AND info_type = 3",
					dst_album);
			sprintf(sql,
					"INSERT INTO sce_photo ( info_type, album_name, title, content_uri, album_uri, create_date ) VALUES( 1, ( %s ), '%s', '%s', '%s', '%s')",
					album_name_sql, title, dst_url, dst_album, create_date);
			printf("sql com = %s\n", sql);
			ret = datSQLExec(sql);
			if(ret < 0) {
				ret = -1;
				goto done;
			}
			ret = wait_database();
			if(ret < 0) {
				ret = -1;
				goto done;
			}
		}

		progress = progress + 33;
		SetPubVar(progress_win, "progress", progress);

		// From the tmp directory to the album
		ret = move_from_photo_tmp(dst_url, tmp_url, 0);
		if(ret < 0) {
			goto done;
		}
		progress = progress + 33;
		SetPubVar(progress_win, "progress", progress);

		// The cover of the album may change
		clear_album_ids();
		add_album_id(dst_album);
		ret = update_album_covers(ALBUM_LIBRARY);
		if(ret < 0) {
			ret = -1;
			goto done;
		}
		ret = clear_photo_tmp(0, 0, 0);
		if(ret < 0) {
			goto done;
		}
		ret = 0;
	}

	done:
	if(progress_win) {
		SetPubVar(progress_win, "progress", 100);
		while(SCRIPT_FINISHED != ScriptState(progress_win)) {
			sleep;
		}
		Destroy(progress_win);
	}

	show_result_message(ret, "msgphoto_pict_checkin_complete", _, "msgphoto_pict_checkin_fail",
			"msgphoto_pict_checkin_fail_possible", "msgphoto_pict_checkin_fail", "msgphoto_pict_checkin_fail_possible",
			"msgphoto_pict_usb_max", _, "msgphoto_copy_warn_freespace", _, "msgphoto_pict_checkin_fail",
			"msgphoto_warn_usb_connect");
	SetPubVar(Parent(0), "menu_ret_val", ret);
	return ret;
}

// Adds a photo to the favorite album of "dst_album"
public content_addfav_proc()
{
	new item;

	wait_message(TAG("SLCT"), item);
	new dst_album[128];
	GetArg("dst_album", dst_album, 128);
	printf("addfav process , dest album = %s\n", dst_album);
	new ret;
	new progress_win;
	{
		new decstate[32];
		GetArg("decstate", decstate, 32);
		ret = atoi(decstate); // DECSTATE_*, from the page
		if(ret < 0) { // it is broken
			ret = -2;
			goto done;
		}
	}

	ret = open_album_table(PHOTOS_LIBRARY, 0);
	if(ret < 0) {
		ret = -1;
		goto done;
	}
	ret = check_album_room(dst_album, ALBUM_FAVORITE, 1);
	if(ret < 0) {
		ret = -3;
		goto done;
	}
	progress_win = open_progress_window("msgphoto_regpict_add");
	ret = select_album_rows(PHOTOS_LIBRARY, 0);
	if(ret < 0) {
		ret = -1;
		goto done;
	}
	new progress;
	printf("selected item %d ------------------\n", item);
	{
		new url[128];
		get_photo_field(item, FIELD_URL, url, PHOTOS_LIBRARY, 0, 128);
		progress = progress + 33;
		SetPubVar(progress_win, "progress", progress);
		{
			// A row of the favorite album, for the same file
			new sql[256];
			new create_date[16];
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
					"INSERT INTO sce_photo ( info_type, album_name, title, content_uri, album_uri, create_date ) SELECT 2, album_name, title, content_uri, '%s', '%s' FROM sce_photo WHERE info_type = 1 AND content_uri = '%s'",
					dst_album, create_date, url);
			printf("sql com = %s\n", sql);
			ret = datSQLExec(sql);
			if(ret < 0) {
				ret = -1;
				goto done;
			}
			ret = wait_database();
			if(ret < 0) {
				ret = -1;
				goto done;
			}

			// The cover of the album may change
			clear_album_ids();
			add_album_id(dst_album);
			ret = update_album_covers(ALBUM_FAVORITE);
			if(ret < 0) {
				ret = -1;
				goto done;
			}
		}

		ret = 0;
	}

	done:
	if(progress_win) {
		SetPubVar(progress_win, "progress", 100);
		while(SCRIPT_FINISHED != ScriptState(progress_win)) {
			sleep;
		}
		Destroy(progress_win);
	}

	show_result_message(ret, "msgphoto_regpict_complete", _, "msgphoto_regpict_fail", _, "msgphoto_regpict_fail", _,
			"msgphoto_regpict_max", _, "", _, "");
	SetPubVar(Parent(0), "menu_ret_val", ret);
	return ret;
}

// Adds the photos of the open album to the favorite album of "dst_album"
public album_addfav_proc()
{
	new item; // not read

	wait_message(TAG("SLCT"), item);
	new src_kind;
	{
		new offs[32];
		avalGetValue("ALBUM_OFFS", 0, offs, 32);
		if(!strcmp("LIBRARY", offs)) {
			src_kind = ALBUM_LIBRARY;
		} else if(!strcmp("FAVORITE", offs)) {
			src_kind = ALBUM_FAVORITE;
		} else {
			return -1;
		}
	}

	new dst_album[128];
	GetArg("dst_album", dst_album, 128);
	printf("addfav process , destination album = %s\n", dst_album);
	new ret;
	new progress_win;

	// The photos of the open album
	new count = open_album_db(PHOTOS_LIBRARY, 0);
	printf("new db opened %d\n", count);
	if(count < 0) {
		ret = -1;
		goto done;
	}
	if(0 == count) {
		ret = -5; // the album is empty
		goto done;
	}
	ret = check_album_room(dst_album, ALBUM_FAVORITE, count);
	if(ret < 0) {
		ret = -3; // the favorite album is full
		goto done;
	}
	progress_win = open_progress_window("msgphoto_regpict_add");
	new progress;
	new src_album[128];
	avalGetValue("PhotoAccessAlbum", 0, src_album, 128);
	{
		// A row for each photo
		new sql[256];
		new create_date[16];
		new year;
		new month;
		new day;
		new hour;
		new minute;
		new second;
		date(year, month, day, 1);
		time(hour, minute, second, 1);
		sprintf(create_date, "%04d/%02d/%02d %02d:%02d:%02d", year, month, day, hour, minute, second);
		if(ALBUM_LIBRARY == src_kind) { // photos of the library
			sprintf(sql,
					"INSERT INTO sce_photo ( info_type, album_name, title, content_uri, album_uri, create_date ) SELECT 2, album_name, title, content_uri, '%s', '%s' FROM sce_photo WHERE info_type = 1 AND album_uri = '%s' ORDER BY create_date,title",
					dst_album, create_date, src_album);
		} else if(src_kind == ALBUM_FAVORITE) { // favorites of another album
			sprintf(sql,
					"INSERT INTO sce_photo ( info_type, album_name, title, content_uri, album_uri, create_date ) SELECT 2, album_name, title, content_uri, '%s', '%s' FROM sce_photo WHERE info_type = 2 AND album_uri = '%s' ORDER BY create_date,title",
					dst_album, create_date, src_album);
		}

		printf("sql com = %s\n", sql);
		ret = datSQLExec(sql);
		if(ret < 0) {
			ret = -1;
			goto done;
		}
		ret = wait_database();
		if(ret < 0) {
			ret = -1;
			goto done;
		}
		progress = 40;
		SetPubVar(progress_win, "progress", progress);

		// The cover of the album may change
		clear_album_ids();
		add_album_id(dst_album);
		ret = update_album_covers(ALBUM_FAVORITE);
		if(ret < 0) {
			ret = -1;
			goto done;
		}
		ret = 0;
	}

	done:
	if(progress_win) {
		SetPubVar(progress_win, "progress", 100);
		while(SCRIPT_FINISHED != ScriptState(progress_win)) {
			sleep;
		}
		Destroy(progress_win);
	}

	show_result_message(ret, "msgphoto_regpict_complete", _, "msgphoto_regpict_fail", _, "msgphoto_regpict_fail", _,
			"msgphoto_regpict_max", _, "", _, "msgphoto_regpict_empty");
	SetPubVar(Parent(0), "menu_ret_val", ret);
	return ret;
}

#include "photousb.inc"
