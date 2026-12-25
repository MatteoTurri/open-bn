/*
 * A word (tango) as the interface of the dictionaries gives and takes it.
 */

#ifndef ATOK12ENGINE_TANGO_H
#define ATOK12ENGINE_TANGO_H

/* tagTANGO::hinsi, to look for a word with any part of speech, or to delete it from all of them */
#define TANGO_HINSI_ALL 0xFFFFFFFF
/* The same in _tagATOKCEPACKET::dx, for TanDelete() and TanDeleteEx() */
#define PACKET_HINSI_ALL 0xFFFF

struct tagTANGO {
	unsigned char *yomi; /* the reading */
	unsigned short *hyoki; /* the written form, in UCS-2 */
	unsigned long hinsi; /* the part of speech, HINSI_* (constword.h) */
	unsigned long kind; /* TANGOKIND_*, with AUTOKIND_* in the high half */
};

#endif
