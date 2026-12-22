/*
 * The account and billing module (/opt0/bn/modules/edclient.so): the Small natives "edsClient*", which send the
 * requests of the EDSystem library, read the fields of its answers, and keep the ID of the member on the hard disk or
 * on a PS2 memory card. A request or an operation on the saved ID runs on a thread of its own, one at a time.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <alloca.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <linux/types.h>
#include <linux/ps2/mcio.h>
#include <string>
#include "amx.h"
#include "ui/navimenu.h"
#include "fs/bbfile.h"
#include "lib/ccc.h"
#include "cfd/cfd.h"
#include "modules/edclient/dnas/kakin.h"
#include "modules/edclient/edsystem/edanswer.h"
#include "modules/edclient/edsystem/sceedsystem.h"

/* The results of the operations, after those of the EDSystem library. */
enum {
	EDS_ERR_STATUS = -3005,       /* the answer has a ServerStatus other than 0 */
	EDS_ERR_INVALID_ID = -3006,   /* the saved ID cannot be encrypted or decrypted */
	EDS_ERR_NO_CARD = -3007,      /* no PS2 memory card, or one that cannot be used */
	EDS_ERR_UNFORMATTED = -3008,
	EDS_ERR_NO_SPACE = -3009,
	EDS_ERR_FILE_STATE = -3010,   /* load: there is no saved ID; save: there is one already */
	EDS_ERR_BAD_VERSION = -3011,  /* the saved data has another format */
	EDS_ERR_CARD_CHANGED = -3012
};

/* The argument of the operations on the saved ID: the device, with DEVICE_REPLACE for edsClientSave. */
#define DEVICE_HDD 0 /* then 1 and 2, the memory cards */
#define DEVICE_REPLACE 0x8000 /* replace an ID saved already */
#define DEVICE_NUMBER(arg) ((arg) & ~DEVICE_REPLACE)
#define DEVICE_PORT(device) ((device) - 1) /* of a memory card */

/* The size of the buffers for the value of a parameter, in UTF-8 or Shift_JIS. */
#define MAX_PARAM_SIZE 256

/* The memory that a saved ID takes on a memory card, in KB. */
#define SAVE_SIZE_KB 25

/* The memory given to the EDSystem library. */
#define WORK_SIZE 0x40000

/* The errors of the BB file functions on a memory card, except BBgetMCInfoCPP (MC_INFO_*). */
#define MC_ERR_UNFORMATTED (-2)
#define MC_ERR_NO_SPACE (-3)
#define MC_ERR_NO_ENTRY (-4)

#define MC_NUM_PORTS 2

/* NOTE: bug: multiplies in place of dividing, so the checks of the device let the numbers 3 to 47 through */
#define NUMBER_OF(array) (sizeof(array) * sizeof((array)[0]))

/* The saved ID, before the encryption. */
typedef struct {
	/* 0x000 */ char format[32]; /* SAVE_FORMAT */
	/* 0x020 */ char auth_id[64];
	/* 0x060 */ char auth_passwd[32];
	/* 0x080 */ char reserved[SCE_DNAS2_KAKIN_DATA_SIZE - 0x80];
} SAVE_DATA; /* size = 0x300 */

#define SAVE_FORMAT "Billing-System Data Format:00000"

/* The file icon.sys: the description of a save on a memory card. */
typedef struct {
	/* 0x000 */ char head[4]; /* "PS2D" */
	/* 0x004 */ unsigned short reserved1;
	/* 0x006 */ unsigned short title_break; /* the offset of the second line of the title */
	/* 0x008 */ unsigned int reserved2;
	/* 0x00C */ unsigned int bg_alpha; /* 0 to 128 (opaque) */
	/* 0x010 */ int bg_color[4][4]; /* the corners of the background */
	/* 0x050 */ float light_dir[3][4];
	/* 0x080 */ float light_color[3][4];
	/* 0x0B0 */ float ambient[4];
	/* 0x0C0 */ char title[68]; /* Shift_JIS */
	/* 0x104 */ char icon_list[64]; /* the icon files: in the list, during a copy, during a deletion */
	/* 0x144 */ char icon_copy[64];
	/* 0x184 */ char icon_delete[64];
	/* 0x1C4 */ char reserved3[512];
} ICON_SYS; /* size = 0x3C4 */

/* WMPurchaseService: the ServerStatus that the scripts get as a PurchaseStatus: WebMoney is not offered. */
#define SERVER_STATUS_WM_SERVER_NG 2
#define PURCHASE_STATUS_WM_SERVER_NG 30

/* The answer, or an entry of one of its lists, that the scripts are reading. */
typedef struct {
	/* 0x00 */ sceEDRecord *record;
	/* 0x04 */ char *data;
} ANSWER_LEVEL; /* size = 0x08 */

/* The file of the saved ID on each device. */
static const char *_save_path[] = {
	"pfs:__sysconf/etc/feega/feega.dat",
	"mc00:/BIFEEGA/BIFEEGA",
	"mc10:/BIFEEGA/BIFEEGA",
};

static pthread_t cmd_tid;       /* the thread of the operation that runs, 0 when idle */
static sceEDSystem *eds_client;
static void *eds_work;          /* the memory of eds_client */
static int cmd_result;          /* the result of the last operation */
static int answer_depth;        /* the entries opened by edsClientEnter */
static ANSWER_LEVEL answer[3]; /* the lists have at most two levels (settlements, payments) */

/* Entry points that bn resolves by name after dlopen (app/module.cpp). */
extern "C" void Init()
{
	NaviMenu::Enable(false);
}

extern "C" void Exit()
{
	NaviMenu::Enable(true);
}

/* Returns the EDS_ERR_* of ret, the result of a file function on path; 0 if it is 0. */
static int _get_error(const char *path, int ret)
{
	if (path[0] != 'm') { /* not on a memory card ("mc...") */
		switch (ret) {
		case 0:
			return 0;
		case -ENOSPC:
			return EDS_ERR_NO_SPACE;
		default:
			return EDS_ERR_FILE_STATE;
		}
	} else {
		switch (ret) {
		case 0:
			return 0;
		case MC_ERR_UNFORMATTED:
			return EDS_ERR_UNFORMATTED;
		case MC_ERR_NO_SPACE:
			return EDS_ERR_NO_SPACE;
		case MC_ERR_NO_ENTRY:
			return EDS_ERR_FILE_STATE;
		default:
			return EDS_ERR_NO_CARD;
		}
	}
}

/* edsClientInit(host[], port) */
static cell AMX_NATIVE_CALL _edsClientInit(AMX *amx, cell *params)
{
	/* The timeout of each request, in seconds. */
	static const int timeout[SCE_ED_REQUEST_MAX] = { 120, 120, 120, 120, 120, 120, 120, 120, 120, 120, 120, 120,
		120, 120, 120, 120, 120, 120, 120, 120, 120, 120, 120, 120, 120 };
	char host[256];
	sceEDSystemConf conf;
	cell *cstr;
	int ret;

	if (amx_GetAddr(amx, params[1], &cstr) != AMX_ERR_NONE)
		return -1;
	amx_GetString(host, cstr); /* NOTE: bug: no limit, a host of 256 characters or more overflows the buffer */
	eds_work = malloc(WORK_SIZE);
	if (eds_work == NULL)
		return -1;
	memset(&conf, 0, sizeof(conf));
	conf.work = eds_work;
	conf.work_size = WORK_SIZE;
	conf.host = host;
	conf.port = params[2];
	memset(eds_work, 0, WORK_SIZE);
	ret = sceEDSystemInit(&conf);
	if (ret < 0) {
		free(eds_work);
		eds_work = NULL;
		return ret;
	}
	eds_client = (sceEDSystem *)ret;
	sceEDSystemSetTimeout(eds_client, timeout);
	return 0;
}

/* Aborts the request that runs. */
static int _abort_request()
{
	if (cmd_tid != 0)
		return sceEDSystemAbort(eds_client);
	return 0;
}

/* edsClientExit() */
static cell AMX_NATIVE_CALL _edsClientExit(AMX *amx, cell *params)
{
	_abort_request(); /* NOTE: bug: does not wait for the thread, which may go on in the memory freed here */
	sceEDSystemShutdown(eds_client);
	eds_client = NULL;
	free(eds_work);
	return 0;
}

/* edsClientGetParam(field, buf[], maxlength): maxlength is not used. */
static cell AMX_NATIVE_CALL _edsClientGetParam(AMX *amx, cell *params)
{
	char sjis[MAX_PARAM_SIZE];
	char utf8[MAX_PARAM_SIZE];
	cell *cstr;

	if (amx_GetAddr(amx, params[2], &cstr) != AMX_ERR_NONE)
		return -1;
	if (sceEDSystemGetParam(eds_client, params[1], sjis, sizeof(sjis)) < 0)
		return -1;
	if (sceCccSJIStoUTF8((unsigned char *)utf8, sizeof(utf8), (unsigned char *)sjis) < 0)
		return -1;
	amx_SetString(cstr, utf8, 1);
	return 0;
}

/* edsClientSetStr(field, value[]) */
static cell AMX_NATIVE_CALL _edsClientSetStr(AMX *amx, cell *params)
{
	char utf8[MAX_PARAM_SIZE];
	char sjis[MAX_PARAM_SIZE];
	cell *cstr;

	if (amx_GetAddr(amx, params[2], &cstr) != AMX_ERR_NONE)
		return -1;
	amx_GetString(utf8, cstr); /* NOTE: bug: no limit, as in _edsClientInit */
	if (sceCccUTF8toSJIS((unsigned char *)sjis, sizeof(sjis), (unsigned char *)utf8) < 0)
		return -1;
	return sceEDSystemSetParam(eds_client, params[1], sjis);
}

/* edsClientSetInt(field, value) */
static cell AMX_NATIVE_CALL _edsClientSetInt(AMX *amx, cell *params)
{
	return sceEDSystemSetParamInt(eds_client, params[1], params[2]);
}

/* Starts func(arg) on a thread; returns 0, SCE_ED_ERR_BUSY while another operation runs, or an error of pthread. */
static int _start_thread(void *(*func)(void *), void *arg)
{
	pthread_attr_t attr;

	if (cmd_tid != 0)
		return SCE_ED_ERR_BUSY;
	pthread_attr_init(&attr);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	return pthread_create(&cmd_tid, &attr, func, arg);
}

/* The end of every thread of _start_thread: the module is idle again. */
static void _end_thread(void *)
{
	cmd_tid = 0;
}

/* The thread of edsClientRequest: sends the request arg and keeps its answer in answer[0]. */
static void *_request_thread(void *arg)
{
	int request = (int)arg;
	int ret;

	pthread_cleanup_push(_end_thread, NULL);
	ret = sceEDSystemRequest(eds_client, request, (void **)&answer[0].data);
	if (ret >= 0) {
		EDWMPurchaseService *head = (EDWMPurchaseService *)answer[0].data;
		if (request == SCE_ED_REQUEST_WM_PURCHASE_SERVICE
		    && head->server_status == SERVER_STATUS_WM_SERVER_NG) {
			head->server_status = 0;
			head->purchase_status = PURCHASE_STATUS_WM_SERVER_NG;
		}
		cmd_result = head->server_status == 0 ? 0 : EDS_ERR_STATUS;
	} else {
		cmd_result = ret;
	}
	pthread_cleanup_pop(1);
	return NULL;
}

/* edsClientRequest(request) */
static cell AMX_NATIVE_CALL _edsClientRequest(AMX *amx, cell *params)
{
	if (params[1] >= SCE_ED_REQUEST_MAX) /* NOTE: bug: a negative request is not refused */
		return SCE_ED_ERR_INVALID_PARAM;
	answer[0].record = &_tag_cmd[params[1]];
	answer[0].data = NULL;
	answer_depth = 0;
	return _start_thread(_request_thread, (void *)params[1]);
}

/*
 * The thread of edsClientPoll: the state of the memory cards, four bits for each, the first card in the high ones: its
 * type, and bit 2 if it is formatted.
 */
static void *_poll_thread(void *)
{
	int state = 0;

	pthread_cleanup_push(_end_thread, NULL);
	for (int port = 0; port < MC_NUM_PORTS; port++) {
		int type, free_size, formatted;

		state <<= 4;
		if (BBgetMCInfoCPP(port, 0, &type, &free_size, &formatted) >= MC_INFO_CHANGED_UNFORMATTED)
			state |= type | (formatted << 2);
	}
	cmd_result = state;
	pthread_cleanup_pop(1);
	return NULL;
}

/* edsClientPoll() */
static cell AMX_NATIVE_CALL _edsClientPoll(AMX *amx, cell *params)
{
	return _start_thread(_poll_thread, NULL);
}

/*
 * Checks that the memory card device can be used and, with a size other than 0, that it is formatted and has size KB
 * free. A card put in since the last query is EDS_ERR_CARD_CHANGED. Returns 0 or EDS_ERR_*; the hard disk is not
 * checked.
 */
static int _check_device(int device, int size)
{
	int type, free_size, formatted;
	int ret;

	if (device != DEVICE_HDD) {
		ret = BBgetMCInfoCPP(DEVICE_PORT(device), 0, &type, &free_size, &formatted);
		if (ret < MC_INFO_CHANGED_UNFORMATTED || type != PS2MC_TYPE_PS2)
			return EDS_ERR_NO_CARD;
		if (ret < 0)
			return EDS_ERR_CARD_CHANGED;
		if (size != 0) {
			if (!formatted)
				return EDS_ERR_UNFORMATTED;
			if (free_size < size)
				return EDS_ERR_NO_SPACE;
		}
	}
	return 0;
}

/* The thread of edsClientFormat. */
static void *_format_thread(void *arg)
{
	int device = DEVICE_NUMBER((int)arg);

	pthread_cleanup_push(_end_thread, NULL);
	if (device > DEVICE_HDD && device < NUMBER_OF(_save_path)) {
		cmd_result = _check_device(device, 0);
		if (cmd_result >= 0) {
			if (BBMCFormatCPP(DEVICE_PORT(device), 0) >= 0)
				cmd_result = 0;
			else
				cmd_result = EDS_ERR_NO_CARD;
		}
	} else {
		cmd_result = SCE_ED_ERR_INVALID_PARAM;
	}
	pthread_cleanup_pop(1);
	return NULL;
}

/* edsClientFormat(device) */
static cell AMX_NATIVE_CALL _edsClientFormat(AMX *amx, cell *params)
{
	return _start_thread(_format_thread, (void *)params[1]);
}

/* Removes path, with its contents if it is a directory; returns 0 or EDS_ERR_*. */
static int _remove_all(const char *path)
{
	struct stat st;
	int ret;

	ret = _get_error(path, BBlstatCPP(path, &st));
	if (ret >= 0) {
		if (S_ISDIR(st.st_mode)) {
			int dir = BBopendirCPP(path);
			if (dir >= 0) {
				struct dirent *ent;
				while ((ent = BBreaddirCPP(dir)) != NULL) {
					if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0)
						continue;
					string name = string(path) + "/" + ent->d_name;
					if (_remove_all(name.c_str()) < 0)
						break;
				}
				BBclosedirCPP(dir);
			}
			ret = _get_error(path, BBrmdirCPP(path));
			if (ret >= 0) /* redundant as written */
				return 0;
		} else {
			ret = _get_error(path, BBremoveCPP(path));
			if (ret >= 0) /* redundant as written */
				return 0;
		}
	}
	return ret;
}

/* The thread of edsClientRemove: removes the directory of the saved ID. */
static void *_remove_thread(void *arg)
{
	int device = DEVICE_NUMBER((int)arg);

	pthread_cleanup_push(_end_thread, NULL);
	if (device < NUMBER_OF(_save_path)) {
		cmd_result = _check_device(device, 0);
		if (cmd_result >= 0) {
			string dir = _save_path[device];
			cmd_result = dir.find_last_of('/');
			if (cmd_result != string::npos) {
				dir.erase(cmd_result);
				if (device != DEVICE_HDD) { /* first icon.sys: without it, what is left is not a save */
					string icon = dir + "/" + "icon.sys";
					BBremoveCPP(icon.c_str());
				}
				cmd_result = _remove_all(dir.c_str());
			}
		}
	} else {
		cmd_result = SCE_ED_ERR_INVALID_PARAM;
	}
	pthread_cleanup_pop(1);
	return NULL;
}

/* edsClientRemove(device) */
static cell AMX_NATIVE_CALL _edsClientRemove(AMX *amx, cell *params)
{
	return _start_thread(_remove_thread, (void *)params[1]);
}

/* Encrypts data into cipher with the key made from the IOP memory; returns a negative value on error. */
static int _encrypt(void *cipher, const void *data)
{
	unsigned char key[SCE_DNAS2_KAKIN_KEY_SIZE];

	if (__cfd_symbol4(key) >= 0)
		return sceDNAS2KakinEncrypt(key, data, cipher);
	return -1;
}

/* Returns 1 if the directory of path holds a complete save (its icon.sys, written last), 0 otherwise. */
static int _is_saved(const char *path)
{
	string name = path;

	int pos = name.find_last_of('/');
	if (pos != string::npos) {
		struct stat st;

		name.erase(pos + 1);
		name += "icon.sys";
		if (BBlstatCPP(name.c_str(), &st) >= 0)
			return 1;
	}
	return 0;
}

/*
 * Creates dir, the directory of the save, protected from copying on a memory card. If it exists, it is an error on the
 * hard disk, or on a card when it holds a complete save, unless arg has DEVICE_REPLACE. Returns 0 or EDS_ERR_*.
 */
static int _make_dir(const char *dir, int arg)
{
	int ret;

	ret = _get_error(dir, BBmkdirCPP(dir, 0777));
	if (ret == EDS_ERR_FILE_STATE) {
		string path = string(dir) + "/";
		if (DEVICE_NUMBER(arg) == DEVICE_HDD || _is_saved(path.c_str())) {
			if (!(arg & DEVICE_REPLACE))
				return ret;
			if (DEVICE_NUMBER(arg) != DEVICE_HDD) {
				path += "icon.sys";
				BBremoveCPP(path.c_str());
			}
		}
		ret = 0;
	}
	if (DEVICE_NUMBER(arg) != DEVICE_HDD && ret >= 0) {
		unsigned short attr;

		ret = BBgetMCattrCPP(dir, &attr);
		if (ret >= 0)
			ret = BBsetMCattrCPP(dir, attr | MC_ATTR_DUP_PROHIBIT);
		if (ret < 0)
			return _get_error(dir, ret);
	}
	return ret;
}

/* Writes the size bytes of buf to the file path; returns 0 or EDS_ERR_*. */
static int _write_file(const char *path, const void *buf, int size)
{
	int fd, ret;

	fd = BBopenCPP(path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
	if (fd >= 0) {
		ret = BBwriteCPP(fd, buf, size);
		if (ret != size)
			ret = _get_error(path, ret); /* NOTE: bug: if nothing was written, 0 is a success */
		else
			ret = 0;
		BBcloseCPP(fd);
		return ret;
	}
	return _get_error(path, fd);
}

/* Copies the file name of the directory src into dst; returns 0, EDS_ERR_*, or -1 if there is no memory. */
static int _copy_file(const char *dst, const char *src, const char *name)
{
	struct stat st;
	void *buf;
	int fd, ret;

	string path = string(src) + "/" + name;
	ret = BBlstatCPP(path.c_str(), &st);
	if (ret >= 0) {
		buf = malloc(st.st_size);
		if (buf != NULL) {
			fd = BBopenCPP(path.c_str(), O_RDONLY);
			if (fd >= 0) {
				ret = BBreadCPP(fd, buf, st.st_size);
				if (ret != st.st_size)
					ret = _get_error(path.c_str(), ret); /* NOTE: bug: 0 bytes read is a success */
				else
					ret = 0;
				BBcloseCPP(fd);
				if (ret >= 0) {
					path = string(dst) + "/" + name;
					ret = _write_file(path.c_str(), buf, st.st_size);
				}
			} else {
				ret = _get_error(src, fd);
			}
			free(buf);
		} else {
			ret = -1;
		}
	} else {
		ret = _get_error(src, ret);
	}
	return ret;
}

/* Fills icon with the icon.sys of the save. */
static void _make_icon_sys(ICON_SYS *icon)
{
	static const int bg_color[4][4] = {
		{ 0x80, 0xc3, 0xe0, 0 },
		{ 0x00, 0x66, 0x8d, 0 },
		{ 0x80, 0xc3, 0xe0, 0 },
		{ 0x00, 0x66, 0x8d, 0 },
	};
	static const float light_dir[3][4] = {
		{ 0.5f, 0.5f, 0.5f, 0.0f },
		{ 0.0f, 0.4f, -1.0f, 0.0f },
		{ -0.5f, -0.5f, 0.5f, 0.0f },
	};
	static const float light_color[3][4] = {
		{ 0.5f, 0.5f, 0.5f, 0.0f },
		{ 1.3f, 1.3f, 1.3f, 0.0f },
		{ 0.5f, 0.5f, 0.5f, 0.0f },
	};
	static const float ambient[4] = { 0.24f, 0.24f, 0.24f, 0.0f };
	/* "feega-ID" in full-width letters, then "information" in kanji */
	static const char title[] = "\x82\x86\x82\x85\x82\x85\x82\x87\x82\x81\x81\x7c\x82\x68\x82\x63\x8f\xee\x95\xf1";
	static const char icon_name[] = "icon.ico";

	memset(icon, 0, sizeof(*icon));
	memcpy(icon->head, "PS2D", sizeof(icon->head));
	icon->title_break = 32; /* after the end of the title, which has one line */
	icon->bg_alpha = 115;
	memcpy(icon->bg_color, bg_color, sizeof(bg_color));
	memcpy(icon->light_dir, light_dir, sizeof(light_dir));
	memcpy(icon->light_color, light_color, sizeof(light_color));
	memcpy(icon->ambient, ambient, sizeof(ambient));
	strcpy(icon->title, title);
	strcpy(icon->icon_list, icon_name);
	strcpy(icon->icon_copy, icon_name);
	strcpy(icon->icon_delete, icon_name);
}

/*
 * Writes the icon files of the save into dir. icon.sys comes last, renamed from icon.tmp once it is complete. Returns
 * 0 or EDS_ERR_*.
 */
static int _write_icon(const char *dir)
{
	int ret;

	ret = _copy_file(dir, "/opt0/bn/script/edclient/icon", "icon.ico");
	if (ret >= 0) {
		string tmp = string(dir) + "/" + "icon.tmp";
		ICON_SYS icon;

		_make_icon_sys(&icon);
		ret = _write_file(tmp.c_str(), &icon, sizeof(icon));
		if (ret >= 0) {
			string path = string(dir) + "/" + "icon.sys";
			ret = BBrenameCPP(tmp.c_str(), path.c_str());
			if (ret < 0)
				ret = _get_error(dir, ret);
		}
	}
	return ret;
}

/* The thread of edsClientSave: saves AuthID and AuthPasswd, encrypted. */
static void *_save_thread(void *arg)
{
	int device = DEVICE_NUMBER((int)arg);

	pthread_cleanup_push(_end_thread, NULL);
	SAVE_DATA data;
	char cipher[SCE_DNAS2_KAKIN_CIPHER_SIZE];

	memset(&data, 0, sizeof(data));
	memcpy(data.format, SAVE_FORMAT, sizeof(data.format));
	sceEDSystemGetParam(eds_client, SCE_ED_PARAM_AUTH_ID, data.auth_id, sizeof(data.auth_id));
	sceEDSystemGetParam(eds_client, SCE_ED_PARAM_AUTH_PASSWD, data.auth_passwd, sizeof(data.auth_passwd));
	if (device < NUMBER_OF(_save_path)) {
		if (_encrypt(cipher, &data) >= 0) {
			string dir = _save_path[device];
			int size;
			if (_is_saved(dir.c_str())) /* the new save takes the place of the old one */
				size = 0;
			else
				size = SAVE_SIZE_KB;
			cmd_result = _check_device(device, size);
			if (cmd_result >= 0) {
				cmd_result = dir.find_last_of('/');
				if (cmd_result != string::npos) {
					dir.erase(cmd_result);
					cmd_result = _make_dir(dir.c_str(), (int)arg);
					if (cmd_result >= 0) {
						cmd_result = _write_file(_save_path[device], cipher, sizeof(cipher));
						if (device != DEVICE_HDD && cmd_result >= 0)
							cmd_result = _write_icon(dir.c_str());
					}
				}
			}
		} else {
			cmd_result = EDS_ERR_INVALID_ID;
		}
	} else {
		cmd_result = SCE_ED_ERR_INVALID_PARAM;
	}
	memset(&data, 0, sizeof(data));
	pthread_cleanup_pop(1);
	return NULL;
}

/* edsClientSave(device) */
static cell AMX_NATIVE_CALL _edsClientSave(AMX *amx, cell *params)
{
	return _start_thread(_save_thread, (void *)params[1]);
}

/* Decrypts cipher into data with the key made from the IOP memory; returns a negative value on error. */
static int _decrypt(void *data, const void *cipher)
{
	unsigned char key[SCE_DNAS2_KAKIN_KEY_SIZE];

	if (__cfd_symbol4(key) >= 0)
		return sceDNAS2KakinDecrypt(key, cipher, data);
	return -1;
}

/* Reads size bytes of the file path into buf; returns 0 or EDS_ERR_*. */
static int _read_file(const char *path, void *buf, int size)
{
	int fd, ret;

	fd = BBopenCPP(path, O_RDONLY);
	if (fd >= 0) {
		ret = BBreadCPP(fd, buf, size);
		if (ret != size)
			ret = _get_error(path, ret); /* NOTE: bug: an empty file is a success, with buf not set */
		else
			ret = 0;
		BBcloseCPP(fd);
		return ret;
	}
	return _get_error(path, fd);
}

/* The thread of edsClientLoad: sets AuthID and AuthPasswd from the saved ID. */
static void *_load_thread(void *arg)
{
	int device = DEVICE_NUMBER((int)arg);

	pthread_cleanup_push(_end_thread, NULL);
	char cipher[SCE_DNAS2_KAKIN_CIPHER_SIZE];
	SAVE_DATA data;

	if (device < NUMBER_OF(_save_path)) {
		cmd_result = _check_device(device, 0);
		if (cmd_result >= 0) {
			if (device == DEVICE_HDD || _is_saved(_save_path[device])) {
				cmd_result = _read_file(_save_path[device], cipher, sizeof(cipher));
				if (cmd_result >= 0) {
					if (_decrypt(&data, cipher) >= 0) {
						if (strncmp(data.format, SAVE_FORMAT, sizeof(data.format)) == 0) {
							sceEDSystemSetParam(eds_client, SCE_ED_PARAM_AUTH_ID,
							    data.auth_id);
							sceEDSystemSetParam(eds_client, SCE_ED_PARAM_AUTH_PASSWD,
							    data.auth_passwd);
						} else {
							cmd_result = EDS_ERR_BAD_VERSION;
						}
					} else {
						cmd_result = EDS_ERR_INVALID_ID;
					}
					memset(&data, 0, sizeof(data));
				}
			} else {
				cmd_result = EDS_ERR_FILE_STATE;
			}
		}
	} else {
		cmd_result = SCE_ED_ERR_INVALID_PARAM;
	}
	pthread_cleanup_pop(1);
	return NULL;
}

/* edsClientLoad(device) */
static cell AMX_NATIVE_CALL _edsClientLoad(AMX *amx, cell *params)
{
	return _start_thread(_load_thread, (void *)params[1]);
}

/* edsClientSync(&result): 1 while an operation runs; else 0, with its result. */
static cell AMX_NATIVE_CALL _edsClientSync(AMX *amx, cell *params)
{
	cell *result;
	int busy = cmd_tid != 0;

	if (amx_GetAddr(amx, params[1], &result) != AMX_ERR_NONE)
		return busy;
	if (busy)
		*result = 0;
	else
		*result = cmd_result;
	return busy;
}

/* edsClientCancel() */
static cell AMX_NATIVE_CALL _edsClientCancel(AMX *amx, cell *params)
{
	return _abort_request();
}

/* edsClientEnter(index): opens the entry index of the list of the current level. */
static cell AMX_NATIVE_CALL _edsClientEnter(AMX *amx, cell *params)
{
	ANSWER_LEVEL *level = &answer[answer_depth];

	if (level->data != NULL) {
		sceEDRecord *record = level->record;
		char *data = level->data;
		int index = params[1];
		if (index >= 0 && index < *(int *)(data + record->fields[record->list_count].offset)
		    && record->entry != NULL) {
			answer_depth++;
			answer[answer_depth].data =
			    ((char **)(data + record->fields[record->num_fields].offset))[index];
			answer[answer_depth].record = record->entry;
			return 0;
		}
	}
	return -1;
}

/* edsClientLeave(): goes back to the level that edsClientEnter left. */
static cell AMX_NATIVE_CALL _edsClientLeave(AMX *amx, cell *params)
{
	if (answer_depth != 0) {
		answer_depth--;
		return 0;
	}
	return -1;
}

/* edsClientGetStr(field, buf[], maxlength): a negative field is the date of the server. */
static cell AMX_NATIVE_CALL _edsClientGetStr(AMX *amx, cell *params)
{
	cell *cstr;

	if (amx_GetAddr(amx, params[2], &cstr) != AMX_ERR_NONE)
		return -1;

	ANSWER_LEVEL *level = &answer[answer_depth];
	if (level->data != NULL) {
		int field = params[1];
		if (field < level->record->num_fields) {
			if (field < 0) {
				EDAnswer *head = (EDAnswer *)answer[0].data;
				if (head != NULL && head->now_date.text != NULL) {
					amx_SetString(cstr, head->now_date.text, 1);
					return 0;
				}
			} else if (level->record->fields[field].type == SCE_ED_FIELD_STRING) {
				char *sjis = *(char **)(level->data + level->record->fields[field].offset);
				if (sjis != NULL) {
					int size = strlen(sjis) * 2 + 1;
					if (size > params[3] * (int)sizeof(cell))
						size = params[3] * sizeof(cell);
					char *utf8 = (char *)alloca(size);
					if (sceCccSJIStoUTF8((unsigned char *)utf8, size, (unsigned char *)sjis) >= 0) {
						amx_SetString(cstr, utf8, 1);
						return 0;
					}
				}
			}
		}
	}
	return -1;
}

/* edsClientGetInt(field) */
static cell AMX_NATIVE_CALL _edsClientGetInt(AMX *amx, cell *params)
{
	ANSWER_LEVEL *level = &answer[answer_depth];

	if (level->data != NULL) {
		sceEDRecord *record = level->record;
		int field = params[1];
		if (field >= 0 && field < record->num_fields && record->fields[field].type == SCE_ED_FIELD_INT)
			return *(int *)(level->data + record->fields[field].offset);
	}
	return -1;
}

AMX_NATIVE_INFO FuncTable[] = {
	{ "edsClientInit", _edsClientInit },
	{ "edsClientExit", _edsClientExit },
	{ "edsClientGetParam", _edsClientGetParam },
	{ "edsClientSetStr", _edsClientSetStr },
	{ "edsClientSetInt", _edsClientSetInt },
	{ "edsClientRequest", _edsClientRequest },
	{ "edsClientFormat", _edsClientFormat },
	{ "edsClientRemove", _edsClientRemove },
	{ "edsClientPoll", _edsClientPoll },
	{ "edsClientLoad", _edsClientLoad },
	{ "edsClientSave", _edsClientSave },
	{ "edsClientSync", _edsClientSync },
	{ "edsClientCancel", _edsClientCancel },
	{ "edsClientEnter", _edsClientEnter },
	{ "edsClientLeave", _edsClientLeave },
	{ "edsClientGetStr", _edsClientGetStr },
	{ "edsClientGetInt", _edsClientGetInt },
	{ 0, 0 },
};
