/*
 * The request to the server of mbrserv.c, which decrypts a program in the memory of the EE.
 * Included by both processors, whose basic types are in different headers.
 */

#ifndef MBRSERV_H
#define MBRSERV_H

#define MBRSERV_ID          0x40    /* the number the server is bound by */
#define MBRSERV_DECRYPT     0       /* the only function: the server does not look at the number */

typedef struct {
	unsigned int dest;      /* where the decrypted program goes in the EE */
	void *src;              /* the encrypted program, in the EE */
	int size;
	int result;             /* 0, or an error */
} MbrRequest;

#endif /* MBRSERV_H */
