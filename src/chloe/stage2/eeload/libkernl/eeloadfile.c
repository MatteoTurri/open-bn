/*
 * libkernl: loading IOP modules and EE programs through the LOADFILE server of
 * the IOP.
 */

#include <eekernel.h>
#include <sifrpc.h>
#include <sifdev.h>
#include <string.h>
#include "libkernl_internal.h"

#define LF_SERVER       0x80000006

#define LF_MOD_LOAD     0
#define LF_ELF_LOAD     1
#define LF_SET_VAL      2
#define LF_GET_VAL      3
#define LF_MG_MOD_LOAD  4       /* encrypted files */
#define LF_MG_ELF_LOAD  5

#define LF_PATHMAX      252
#define LF_ARGMAX       252

/* GET_VAL requests 32 bytes back, SET_VAL just the four result words. */
#define LF_VAL_SIZE     32
#define LF_RESULT_SIZE  (4 * sizeof(int))

typedef struct {
	union {
		u_int addr;
		int result;
	} p;
	int type;
	union {
		u_char c;
		u_short s;
		u_int i;
	} val;
} lf_val_pkt;

typedef struct {
	union {
		int arg_len;
		int result;
	} p;
	int reserved;       /* unused, but part of the layout */
	char path[LF_PATHMAX];
	char args[LF_ARGMAX];
} lf_load_pkt;

typedef struct {
	union {
		u_int epc;
		int result;
	} p;
	u_int gp;
	char path[LF_PATHMAX];
	char secname[LF_PATHMAX];
} lf_elf_pkt;

/* Requests and replies share the same buffer. */
typedef union {
	lf_val_pkt val;
	lf_load_pkt load;
	lf_elf_pkt elf;
} lf_packet;

static int _bind_check = -1;
static lf_packet _senddata __attribute__((aligned(CACHE_LINE_SIZE)));
static sceSifClientData lf_cd;

/* Retries until LOADFILE registers its server. */
int _lf_bind(void)
{
	int delay;

	if (_bind_check < 0) {
		while (1) {
			if (sceSifBindRpc(&lf_cd, LF_SERVER, 0) < 0) {
				return -1;
			}
			if (lf_cd.serve != 0) {
				_bind_check = 0;
				return 0;
			}
			delay = SIF_RETRY_DELAY;
			while (delay--)
				;
		}
	}
	return 0;
}

#define LF_CALL(fno, ssize, rsize) sceSifCallRpc(&lf_cd, (fno), 0, &_senddata, (ssize), &_senddata, (rsize), 0, 0)

#define LF_COPY_PATH(dst, src) { \
	strncpy((dst), (src), LF_PATHMAX); \
	(dst)[LF_PATHMAX - 1] = 0; \
}

int sceSifLoadFileReset(void)
{
	_bind_check = -1;
	return 0;
}

int _sceSifLoadModule(const char *filename, int args, const char *argp, int fno)
{
	if (_lf_bind() < 0) {
		return -SCE_EBINDMISS;
	}
	LF_COPY_PATH(_senddata.load.path, filename);
	if (argp) {
		LF_COPY_PATH(_senddata.load.args, argp);
	} else {
		_senddata.load.args[0] = 0;
	}
	_senddata.load.p.arg_len = args;
	if (LF_CALL(fno, sizeof(_senddata.load), sizeof(_senddata.load.p.result)) < 0) {
		return -SCE_ECALLMISS;
	}
	return _senddata.load.p.result;
}

int sceSifLoadModule(const char *filename, int args, const char *argp)
{
	return _sceSifLoadModule(filename, args, argp, LF_MOD_LOAD);
}

int sceSifLoadModuleEncrypted(const char *filename, int args, const char *argp)
{
	return _sceSifLoadModule(filename, args, argp, LF_MG_MOD_LOAD);
}

int _sceSifLoadElfPart(const char *name, const char *secname, sceExecData *data, int fno)
{
	if (_lf_bind() < 0) {
		return -SCE_EBINDMISS;
	}
	LF_COPY_PATH(_senddata.elf.path, name);
	LF_COPY_PATH(_senddata.elf.secname, secname);
	if (LF_CALL(fno, sizeof(_senddata.elf), sizeof(sceExecData)) < 0) {
		return -SCE_ECALLMISS;
	}
	if (_senddata.elf.p.result == 0) {
		return -SCE_ELOADMISS;
	}
	data->epc = _senddata.elf.p.epc;
	data->gp = _senddata.elf.gp;
	return 0;
}

int sceSifLoadElfPart(const char *name, const char *secname, sceExecData *data)
{
	return _sceSifLoadElfPart(name, secname, data, LF_ELF_LOAD);
}

int sceSifLoadElf(const char *name, sceExecData *data)
{
	return _sceSifLoadElfPart(name, "all", data, LF_ELF_LOAD);
}

int sceSifLoadElfPartEncrypted(const char *name, const char *secname, sceExecData *data)
{
	return _sceSifLoadElfPart(name, secname, data, LF_MG_ELF_LOAD);
}

int sceSifLoadElfEncrypted(const char *name, sceExecData *data)
{
	return _sceSifLoadElfPart(name, "all", data, LF_MG_ELF_LOAD);
}

int sceSifGetIopAddr(u_int addr, void *val, int type)
{
	if (_lf_bind() < 0) {
		return -SCE_EBINDMISS;
	}
	if (type < SCE_SIF_TYPECHAR || type > SCE_SIF_TYPEINT) {
		return -SCE_ETYPEMISS;
	}
	_senddata.val.p.addr = addr;
	_senddata.val.type = type;
	if (LF_CALL(LF_GET_VAL, LF_VAL_SIZE, LF_VAL_SIZE) < 0) {
		return -SCE_ECALLMISS;
	}
	if (type == SCE_SIF_TYPECHAR) {
		*(u_char *)val = _senddata.val.p.result;
	} else if (type == SCE_SIF_TYPESHORT) {
		*(u_short *)val = _senddata.val.p.result;
	} else if (type == SCE_SIF_TYPEINT) {
		*(u_int *)val = _senddata.val.p.result;
	} else {
		return -SCE_ETYPEMISS; /* redundant as written */
	}
	return 0;
}

int sceSifSetIopAddr(u_int addr, void *val, int type)
{
	if (_lf_bind() < 0) {
		return -SCE_EBINDMISS;
	}
	_senddata.val.p.addr = addr;
	_senddata.val.type = type;
	if (type == SCE_SIF_TYPECHAR) {
		_senddata.val.val.c = *(u_char *)val;
	} else if (type == SCE_SIF_TYPESHORT) {
		_senddata.val.val.s = *(u_short *)val;
	} else if (type == SCE_SIF_TYPEINT) {
		_senddata.val.val.i = *(u_int *)val;
	} else {
		return -SCE_ETYPEMISS;
	}
	if (LF_CALL(LF_SET_VAL, LF_VAL_SIZE, LF_RESULT_SIZE) < 0) {
		return -SCE_ECALLMISS;
	}
	return 0;
}
