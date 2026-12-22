/*
 * DNAS1 message layer, sending side; the types and the header of a DNAS1 message.
 */

#ifndef DNAS1MSG_H
#define DNAS1MSG_H

#include "scednas1_state.h"

/*
 * The types of message. An authentication is CONNECT, CHALLENGE, ANSWER, AUTH_RESULT; the exchange that the request is
 * for follows it, except for an install or a login, which end there. Any reply can be NG, with the reason alone.
 */
#define DNAS1_MSG_CONNECT 0 /* version, pass phrase, identity of the console; if registered, record ID and password */
#define DNAS1_MSG_ANSWER 1  /* the answer to the challenge */
#define DNAS1_MSG_RECORD 2  /* a record of SCE_DNAS1_RECORD_SIZE bytes */
#define DNAS1_MSG_DOWN_REQUEST 3 /* ID slot and date of the data that the console has */
#define DNAS1_MSG_NG 4           /* reply: the request failed, DNAS1_NG_* */
#define DNAS1_MSG_CHALLENGE 5    /* reply to CONNECT: verdict, if registered, and challenge */
#define DNAS1_MSG_AUTH_RESULT 6  /* reply to ANSWER: two verdicts and the registration record */
#define DNAS1_MSG_DOWN_RESULT 7  /* reply to DOWN_REQUEST: verdict, date, size and data */
#define DNAS1_MSG_ID_REQUEST 8   /* category of the unique ID */
#define DNAS1_MSG_RECORD_RESULT 12 /* reply to RECORD: verdict */
#define DNAS1_MSG_ID_RESULT 13     /* reply to ID_REQUEST: verdict, size and unique ID */

/* The reason of DNAS1_MSG_NG, one byte. */
#define DNAS1_NG_EXTERNAL_ERROR 0
#define DNAS1_NG_BUSY 1
#define DNAS1_NG_BEFORE_SERVICE 2
#define DNAS1_NG_AFTER_SERVICE 3
#define DNAS1_NG_SERVICE_FINISHED 4
#define DNAS1_NG_TIMEOUT 5
#define DNAS1_NG_ALL_OK 9
#define DNAS1_NG_DIFFERENT_HDD 96

/* The verdict of DNAS1_MSG_DOWN_RESULT; 0 if the data follow. */
#define DNAS1_DOWN_NOT_EXIST 1
#define DNAS1_DOWN_BEFORE_SERVICE 2
#define DNAS1_DOWN_SERVICE_FINISHED 3
#define DNAS1_DOWN_NOT_MODIFIED 4

/* The verdict of DNAS1_MSG_ID_RESULT; 0 if the ID follows. */
#define DNAS1_ID_NOT_REGISTERED 2
#define DNAS1_ID_INVALID_CATEGORY 3
#define DNAS1_ID_NOT_JOIN_IN_THIS_CATEGORY 4

/* The 16-bit field at offset 2 of a message. */
struct dnas1_msg_bits {
	unsigned short unused : 7; /* bit 6..0: 0 */
	unsigned short last : 1;   /* bit 7: the request ends with this exchange */
	unsigned short type : 4;   /* bit 11..8: DNAS1_MSG_* */
	unsigned short pad4 : 4;   /* bit 15..12: 0 */
};

/* Header of a DNAS1 message, request and reply. */
struct dnas1_msg_hdr {
	/* 0x00 */ unsigned char action[2]; /* the action block */
	/* 0x02 */ struct dnas1_msg_bits bits;
	/* 0x04 */ unsigned char session_id[SCE_DNAS1_SESSION_ID_SIZE];
	/* 0x24 */ unsigned int len; /* big-endian */
}; /* size = 0x28, SCE_DNAS1_MSG_HDR_SIZE */

int _sce_dnas1_send_message(int type, unsigned char *msg, int last);

#endif
