// /opt0/bn/script/photo/photo_db.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The server of the photo database for the photo page

#include <core>
#include <bn>
#include <float>

#pragma dynamic 512

#include "photodb.inc"

#include "photo.inc"

#include "tag.inc"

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

#include "text.inc"

#include "wndvar.inc"

#include "misc.inc"

new g_photo_db_name[] = "photo";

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

#include "fileop.inc"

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

// Answers the page until "FNSH"
public database_process()
{
	new mode;

	for(;;) {
		new new_mode;
		new sender;
		new row;
		new column;
		if(FindMessage(TAG("OPEN"), new_mode, sender)) { // the kind, who asks
			mode = new_mode;
			new ret = open_album_table(mode, 0);
			if(IsValidObject(sender)) {
				SendMessage(sender, TAG("OPEN"), ret, 0, 0, 0);
			}
		}

		if(FindMessage(TAG("FIND"), sender)) { // who asks
			new count = select_album_rows(mode, 0);
			if(IsValidObject(sender)) {
				SendMessage(sender, TAG("DNUM"), count, 0, 0, 0);
			}
		}

		if(FindMessage(TAG("DGET"), row, column, sender)) { // row, column, who asks
			new ret;
			new reply = TAG("DSTR");
			new text[128];
			ret = datGetData(row, column, text, 128);
			if(ret < 0) { // the answer is "DERR"
				reply = TAG("DERR");
				sprintf(text, "DB WARNING : can't get data!!");
			}
			if(IsValidObject(sender)) {
				SendMessageStr(sender, reply, text);
			}
		}

		if(FindMessage(TAG("FNSH"))) {
			break;
		}
		sleep;
	}

	datClose();
	return;
}

#include "photodate.inc"
