/*
 * tagIMIGET: the meanings (imi) and the fields (bunya) of a word.
 */

#ifndef ATOK12ENGINE_IMIGET_H
#define ATOK12ENGINE_IMIGET_H

struct tagIMIGET {
	/* The sizes are in bytes: first the room, then what was put there. A meaning takes two bytes, a field three. */
	unsigned char *imi;
	unsigned long imiSize;
	unsigned char *bunya;
	unsigned long bunyaSize;
};

#endif
