/*
 * sceDNAS2*: start of the DNAS2 module thread, sceDNAS2Init, the sceDNAS2Auth* calls,
 * Shutdown, Abort and GetStatus.
 */

#ifndef SCEDNAS2_H
#define SCEDNAS2_H

#define SCE_DNAS2_PASS_PHRASE_SIZE 8
#define SCE_DNAS2_AUTH_DATA_SIZE 0x10000

/* First argument of sceDNAS2Init: the pass phrase and the authentication data. */
typedef struct {
	/* 0x00 */ int line_type; /* SCE_DNAS2_LINE_INET */
	/* 0x04 */ char *pass_phrase;
	/* 0x08 */ int pass_phrase_len; /* SCE_DNAS2_PASS_PHRASE_SIZE */
	/* 0x0C */ void *auth_data;
	/* 0x10 */ int auth_data_len; /* SCE_DNAS2_AUTH_DATA_SIZE */
} DNAS2InitConf; /* size = 0x14 */

#define SCE_DNAS2_LINE_INET 1

/* State filled by sceDNAS2GetStatus. */
typedef struct {
	/* 0x00 */ int code;
	/* 0x04 */ int sub_code;
	/* 0x08 */ int progress; /* SCE_DNAS2_PROGRESS_* */
	/* 0x0C */ int reserved; /* left as the caller set it */
} DNAS2Status; /* size = 0x10 */

/* The code of DNAS2Status: the operation the DNAS thread runs, or how the last one ended. */
#define SCE_DNAS2_STATUS_STOPPED 2    /* none: after sceDNAS2Init, or stopped by sceDNAS2Abort */
#define SCE_DNAS2_STATUS_INSTALL 3    /* sceDNAS2AuthInstall runs */
#define SCE_DNAS2_STATUS_DOWNLOAD 4   /* sceDNAS2AuthDataDownload runs */
#define SCE_DNAS2_STATUS_DONE 5       /* the operation ended; sub_code is SCE_DNAS2_SUBCODE */
#define SCE_DNAS2_STATUS_ERROR 6      /* an error of DNAS or of its server, in sub_code */
#define SCE_DNAS2_STATUS_NET_ERROR 7  /* an error of the network layer or of the system, in sub_code */
#define SCE_DNAS2_STATUS_DATA_READY 8 /* a download ended and the thread waits for the next one */
#define SCE_DNAS2_STATUS_UNIQUE_ID 9  /* sceDNAS2AuthGetUniqueID runs */

/* The sub_code of an operation that ended: its type and the verdicts of the server. */
#define SCE_DNAS2_SUBCODE(type, auth, reg, inst) (((type) << 24) | ((auth) << 8) | ((reg) << 4) | ((inst) << 2))
#define SCE_DNAS2_SUBCODE_MASK 0x7F0003FF /* the type; auth in bits 9..8, reg in 7..4, inst in 3..2 */
#define SCE_DNAS2_TYPE_AUTH 1 /* an install, a login, or any request whose first message is answered DNAS1_NG_ALL_OK */
#define SCE_DNAS2_TYPE_RECORD 2
#define SCE_DNAS2_TYPE_DOWNLOAD 3
#define SCE_DNAS2_TYPE_UNIQUE_ID 4

/* The progress of an operation. */
#define SCE_DNAS2_PROGRESS_NONE 0
#define SCE_DNAS2_PROGRESS_CONNECT 1       /* requested, or connecting to the server */
#define SCE_DNAS2_PROGRESS_CHALLENGE 2     /* the challenge arrived */
#define SCE_DNAS2_PROGRESS_AUTHENTICATED 3 /* the server accepted the answer */
#define SCE_DNAS2_PROGRESS_RECORD 4        /* the record was sent */
#define SCE_DNAS2_PROGRESS_DOWNLOAD 5      /* the download was asked for */
#define SCE_DNAS2_PROGRESS_DATA_READY 7    /* the data arrived, with SCE_DNAS2_STATUS_DATA_READY */
#define SCE_DNAS2_PROGRESS_UNIQUE_ID 8     /* the unique ID was asked for */

#define SCE_DNAS2_SLOT_MAX 0xffff
#define SCE_DNAS2_DATE_SIZE 6

/* The request of sceDNAS2AuthDataDownload: the data of one ID slot of the DNAS server. */
typedef struct {
	/* 0x00 */ unsigned int slot; /* at most SCE_DNAS2_SLOT_MAX */
	/* 0x04 */ unsigned char last_date[SCE_DNAS2_DATE_SIZE]; /* of the data the console has, then of the new */
	/* 0x0A */ unsigned char pad_0A[2];
	/* 0x0C */ void *buf; /* receives the data */
	/* 0x10 */ int *size; /* receives the size of the data */
} DNAS2DownloadReq; /* size = 0x14 */

/* The callers of sceDNAS2Init keep its parameter and the status of sceDNAS2GetStatus in one buffer. */
typedef union {
	DNAS2InitConf param;
	DNAS2Status status;
} DnasAuthWork;

#ifdef __cplusplus
extern "C" {
#endif

int sceDNAS2Abort(void);
int sceDNAS2AuthDataDownload(DNAS2DownloadReq *req);
int sceDNAS2AuthDataDownload2(DNAS2DownloadReq *req, int last);
int sceDNAS2AuthGetUniqueID(void *buf);
int sceDNAS2AuthInstall(void);
int sceDNAS2GetStatus(DNAS2Status *out);
int sceDNAS2Init(DNAS2InitConf *conf, int priority, int stackSize, int server, int err);
int sceDNAS2Shutdown(void);

#ifdef __cplusplus
}
#endif

#endif
