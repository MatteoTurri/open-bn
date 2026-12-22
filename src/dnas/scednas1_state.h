/*
 * The DNAS state shared by the DNAS1 client and the sceDNAS2* functions
 * (_sce_dnas1_common), and its accessors.
 */

#ifndef SCEDNAS1_STATE_H
#define SCEDNAS1_STATE_H

#include <pthread.h>

#include "scednas2.h"

/* The purpose of a request. */
#define SCE_DNAS1_PURPOSE_UNIQUE_ID 1 /* sceDNAS2AuthGetUniqueID */
#define SCE_DNAS1_PURPOSE_INSTALL 2   /* sceDNAS2AuthInstall */
#define SCE_DNAS1_PURPOSE_NET_START 3 /* the login of the network games, which bn does not have */
#define SCE_DNAS1_PURPOSE_DOWNLOAD 4  /* sceDNAS2AuthDataDownload */
#define SCE_DNAS1_PURPOSE_RECORD 5    /* sends a record (DNAS1_MSG_RECORD); no function of bn asks for it */

/* The category of a request. */
#define SCE_DNAS1_CATEGORY_NONE 0
#define SCE_DNAS1_CATEGORY_DOWNLOAD 2

/* Whether the request carries the registration saved on the hard disk. */
#define SCE_DNAS1_NOT_REGISTERED 0
#define SCE_DNAS1_REGISTERED 2

/* The action block of a request: what the next exchange with the server is for. Its first two bytes open every
 * message. */
typedef struct {
	unsigned int line_type : 8; /* bit 0: from bit 0 of DNAS2InitConf.line_type */
	unsigned int category : 3;
	unsigned int purpose : 3;
	unsigned int registered : 2;
	unsigned int : 16;
} sce_dnas1_action;

/* The fields of the action block in its word. */
#define SCE_DNAS1_ACTION_CATEGORY(n) ((n) << 8)
#define SCE_DNAS1_ACTION_PURPOSE(n) ((n) << 11)
#define SCE_DNAS1_ACTION_REGISTERED(n) ((n) << 14)

/* The states of the core thread. In SEND and RECV states it exchanges the message of the name (dnas1msg.h). */
#define SCE_DNAS1_STATE_IDLE 0
#define SCE_DNAS1_STATE_SEND_CONNECT 1
#define SCE_DNAS1_STATE_RECV_CHALLENGE 2
#define SCE_DNAS1_STATE_SEND_ANSWER 3
#define SCE_DNAS1_STATE_RECV_AUTH_RESULT 4
#define SCE_DNAS1_STATE_SEND_DOWN_REQUEST 5 /* after waiting for a call of sceDNAS2AuthDataDownload */
#define SCE_DNAS1_STATE_SEND_RECORD 6
#define SCE_DNAS1_STATE_RECV_DOWN_RESULT 7
#define SCE_DNAS1_STATE_RECV_RECORD_RESULT 8
#define SCE_DNAS1_STATE_UNUSED 9
#define SCE_DNAS1_STATE_ERROR 10
#define SCE_DNAS1_STATE_NET_ERROR 11
#define SCE_DNAS1_STATE_SEND_ID_REQUEST 12
#define SCE_DNAS1_STATE_RECV_ID_RESULT 13

/* Bit of sce_dnas1_state.mode: the server answered DNAS1_NG_DIFFERENT_HDD, so the registration is not sent. */
#define SCE_DNAS1_MODE_DIFFERENT_HDD 1

/* The sizes of the fields of the messages, besides those of scednas2.h. */
#define SCE_DNAS1_IDENTITY_SIZE 256
#define SCE_DNAS1_PASSWORD_SIZE 16
#define SCE_DNAS1_SESSION_ID_SIZE 32
#define SCE_DNAS1_CHALLENGE_SIZE 288
#define SCE_DNAS1_ANSWER_SIZE 144
#define SCE_DNAS1_RECORD_SIZE 128 /* the registration record, and the one of DNAS1_MSG_RECORD */
#define SCE_DNAS1_DATA_MAX 0x8000 /* the data of a download, or an ID */

/* The buffers: the HTTP header, the longest message (the result of a download: header, verdict, date, size and
 * data), and both joined. */
#define SCE_DNAS1_HTTP_HDR_SIZE 1024
#define SCE_DNAS1_MSG_HDR_SIZE 40
#define SCE_DNAS1_MSG_SIZE (SCE_DNAS1_MSG_HDR_SIZE + 1 + SCE_DNAS2_DATE_SIZE + 4 + SCE_DNAS1_DATA_MAX)
#define SCE_DNAS1_SEND_SIZE (SCE_DNAS1_HTTP_HDR_SIZE + SCE_DNAS1_MSG_SIZE)

/* Progress of the request in flight (the first three words of DNAS2Status). */
typedef struct {
	/* 0x00 */ int code;
	/* 0x04 */ int sub_code;
	/* 0x08 */ int progress;
} sce_dnas1_status; /* size = 0xC */

/* Transport operations, filled by _sce_dnas2_init_netglue_table. */
typedef struct {
	/* 0x00 */ int (*ctx_new)(void);
	/* 0x04 */ int (*connect)(void);
	/* 0x08 */ int (*write)(unsigned char *buf, int len, int arg);
	/* 0x0C */ int (*read)(unsigned char *buf, int len);
	/* 0x10 */ int (*disconnect)(void);
	/* 0x14 */ int (*cleanup)(void);
	/* 0x18 */ int (*nop)(void);
	/* 0x1C */ int (*set_host)(void *host, int port);
	/* 0x20 */ int (*set_flag)(int v);
} sce_dnas1_netglue; /* size = 0x24 */

typedef struct {
	/* 0x00000 */ char server[512];  /* host name of the DNAS server */
	/* 0x00200 */ int core_started;
	/* 0x00204 */ char proxy_host[512];
	/* 0x00404 */ int proxy_enabled;
	/* 0x00408 */ short proxy_port;
	/* 0x0040A */ char pad_0040A[2];
	/* 0x0040C */ pthread_t thread;  /* the module thread */
	/* 0x00410 */ int in_connect;  /* the transport is waiting for connect() */
	/* 0x00414 */ int abort_sema;  /* signalled by sceDNAS2Abort */
	/* 0x00418 */ int unk_00418;
	/* 0x0041C */ unsigned char pass_phrase[SCE_DNAS2_PASS_PHRASE_SIZE];
	/* 0x00424 */ unsigned char auth_data[SCE_DNAS2_AUTH_DATA_SIZE];
	/* 0x10424 */ unsigned char identity[SCE_DNAS1_IDENTITY_SIZE]; /* made from auth_data */
	/* 0x10524 */ unsigned char password[SCE_DNAS1_PASSWORD_SIZE];
	/* 0x10534 */ unsigned char session_id[SCE_DNAS1_SESSION_ID_SIZE];
	/* 0x10554 */ unsigned char challenge[SCE_DNAS1_CHALLENGE_SIZE];
	/* 0x10674 */ unsigned char auth_result; /* one-byte verdicts of the server */
	/* 0x10675 */ unsigned char reg_result;
	/* 0x10676 */ unsigned char inst_result;
	/* 0x10677 */ char pad_10677;
	/* 0x10678 */ union {
		int word;
		sce_dnas1_action bits;
	} action;
	/* 0x1067C */ unsigned char *msg_param; /* the record that DNAS1_MSG_RECORD sends */
	/* 0x10680 */ void *dl_req;  /* request of sceDNAS2AuthDataDownload */
	/* 0x10684 */ void *uid_buf;  /* buffer of sceDNAS2AuthGetUniqueID */
	/* 0x10688 */ unsigned char record_result;
	/* 0x10689 */ unsigned char down_result;
	/* 0x1068A */ unsigned char id_result;
	/* 0x1068B */ char pad_1068B;
	/* 0x1068C */ unsigned char *hdr_buf; /* HTTP header, SCE_DNAS1_HTTP_HDR_SIZE bytes */
	/* 0x10690 */ int hdr_len;
	/* 0x10694 */ unsigned char *data_buf; /* HTTP body, SCE_DNAS1_MSG_SIZE bytes */
	/* 0x10698 */ int data_len;
	/* 0x1069C */ unsigned char *send_buf; /* header and body joined for the transport */
	/* 0x106A0 */ int send_len;
	/* 0x106A4 */ int state;  /* SCE_DNAS1_STATE_* */
	/* 0x106A8 */ int mode;   /* SCE_DNAS1_MODE_* */
	/* 0x106AC */ int ready_sema;  /* signalled when the core thread is idle or failed */
	/* 0x106B0 */ int wakeup_sema;
	/* 0x106B4 */ int data_sema;
	/* 0x106B8 */ int lock_sema;  /* guards state, status and the counters */
	/* 0x106BC */ int exit_sema;
	/* 0x106C0 */ int io_sema;  /* released around every transport call */
	/* 0x106C4 */ int idle_sema;
	/* 0x106C8 */ int result;  /* exit code of the core thread */
	/* 0x106CC */ int last;  /* last bit of ANSWER (install) and DOWN_REQUEST; 0: a download follows */
	/* 0x106D0 */ int idle_waiters;
	/* 0x106D4 */ int data_waiters;
	/* 0x106D8 */ char pad_106D8[4];
	/* 0x106DC */ int shutdown;
	/* 0x106E0 */ int abort;
	/* 0x106E4 */ char pad_106E4[4];
	/* 0x106E8 */ sce_dnas1_status status;
	/* 0x106F4 */ int write_arg;  /* third argument of the transport write */
	/* 0x106F8 */ sce_dnas1_netglue net;
	/* 0x1071C */ int server_kind;  /* > 0: the ts01 server instead of gate1 */
	/* 0x10720 */ int debug_error;  /* error code reported in the request path */
} sce_dnas1_state; /* size = 0x10724 */

extern sce_dnas1_state _sce_dnas1_common;

/* The buffers of a request: the one of sceDNAS2AuthGetUniqueID has the ID at 4, DNAS2DownloadReq the data at 0xC. */
typedef struct sce_dnas1_io {
	/* 0x00 */ unsigned int key; /* the category of the ID, or the slot of the data */
	/* 0x04 */ unsigned char *id;  /* ID buffer */
	/* 0x08 */ int *id_size;  /* ID size */
	/* 0x0C */ unsigned char *downdata;  /* downloaded data buffer */
	/* 0x10 */ int *downdata_size;  /* downloaded data size */
} sce_dnas1_io;

int _sce_dnas1_get_action_field(unsigned char *p);
int _sce_dnas1_get_down_IDslot(unsigned short *p);
int _sce_dnas1_get_idreq_category(unsigned int *p);
int _sce_dnas1_get_lastdate(unsigned char *p, unsigned char *blk);
int _sce_dnas1_get_pass_phrase(unsigned char *p);
int _sce_dnas1_get_record_data(unsigned char *p, unsigned char *src);
int _sce_dnas1_get_session_id(unsigned char *p);
int _sce_dnas1_get_version(short *out);
int _sce_dnas1_set_auth_data(unsigned char *p);
int _sce_dnas1_set_auth_result(unsigned char *p);
int _sce_dnas1_set_challenge(unsigned char *p);
int _sce_dnas1_set_down_result(unsigned char *p);
int _sce_dnas1_set_downdata(unsigned char *p, sce_dnas1_io *io);
int _sce_dnas1_set_downdata_size(unsigned char *p, sce_dnas1_io *io);
int _sce_dnas1_set_id(unsigned char *p, sce_dnas1_io *io);
int _sce_dnas1_set_id_result(unsigned char *p);
int _sce_dnas1_set_id_size(unsigned char *p, sce_dnas1_io *io);
int _sce_dnas1_set_inst_result(unsigned char *p);
int _sce_dnas1_set_lastdate(unsigned char *p, unsigned char *blk);
int _sce_dnas1_set_ng_reason(unsigned char *p, int *out);
int _sce_dnas1_set_pass_phrase(unsigned char *p);
int _sce_dnas1_set_record_result(unsigned char *p);
int _sce_dnas1_set_reg_result(unsigned char *p);
int _sce_dnas1_set_session_id(unsigned char *p);

#endif
