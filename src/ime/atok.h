/*
 * ATOK engine client (atok.c): loads the conversion engine and exchanges messages with it for
 * the front-end processor.
 */
#ifndef ATOK_H
#define ATOK_H

/* Requests of atok_sendmsg. */
enum {
	ATOK_SEND_KEY,     /* code: an engine key code (FEP_KEY_*) */
	ATOK_SEND_UCS2,    /* code: a UCS-2 character */
	ATOK_SEND_CLEAR,   /* cancels the preedit */
	ATOK_SEND_SELECT   /* code: the index of the candidate to choose */
};

int atok_sendmsg(int type, int code);
int atok_set_inputmode(int mode, int attr);  /* attr: CHARATTR_*, 0 for direct input */
int atok_set_kanamode(int mode);
int atok_open(void);
int atok_init(int keyBind, int inputMax);  /* keyBind: 0 for the keys of the PS2 IME, else those of ATOK */
void atok_close(void);
void atok_shutdown(void);

#endif
