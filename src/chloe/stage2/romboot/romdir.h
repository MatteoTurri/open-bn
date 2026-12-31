/* The ROMDIR image of the boot ROM: its files and their entries. */

#ifndef ROMDIR_H
#define ROMDIR_H

#include <eetypes.h>

/* the file an image starts with, whose ROMDIR entry is the first one */
#define ROMDIR_RESET_0      0x45534552  /* "RESE" */
#define ROMDIR_RESET_1      0x54        /* "T" */

#define ROMDIR_ALIGN(n)     (((n) + 15) & ~15)  /* each file starts on 16 bytes */

/* A name takes ten bytes in an entry and three words in the key of a search. */
#define ROM_NAME_LEN        10
#define ROM_NAME_WORDS      3

struct romdir_entry {
	char name[ROM_NAME_LEN];
	short extinfo_size;     /* the bytes of its EXTINFO records */
	u_int size;
};

#define ROMDIR_NAME_WORD(p, i)  (((u_int *)(p)->name)[i])
#define ROMDIR_NAME_END(p)      (*(short *)&(p)->name[8])

/* Whether p, offset bytes into the image, is the first entry: that of RESET, whose padded data ends at ROMDIR. */
#define ROMDIR_IS_RESET(p, offset) \
	(ROMDIR_NAME_WORD(p, 0) == ROMDIR_RESET_0 && ROMDIR_NAME_WORD(p, 1) == ROMDIR_RESET_1 \
	 && ROMDIR_NAME_END(p) == 0 && ROMDIR_ALIGN((p)->size) == (offset))

/* Compares the name of an entry, all its ten bytes, with a key. */
#define ROMDIR_NAME_EQ(p, words) \
	(ROMDIR_NAME_WORD(p, 0) == (words)[0] && ROMDIR_NAME_WORD(p, 1) == (words)[1] \
	 && ROMDIR_NAME_END(p) == *(short *)&(words)[2])

/* a ROMDIR image and its two directories */
struct romdir {
	char *image;
	struct romdir_entry *entries;
	char *extinfo;
};

/* a file of an image */
struct romfile {
	struct romdir_entry *entry;
	char *data;
	char *extinfo;
};

#endif /* ROMDIR_H */
