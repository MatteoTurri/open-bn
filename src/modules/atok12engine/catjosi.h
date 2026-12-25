/*
 * The particles (josi) between two words that go together, as bits. The categories of the dictionary have them in three
 * bytes, the highest ones.
 */

#ifndef ATOK12ENGINE_CATJOSI_H
#define ATOK12ENGINE_CATJOSI_H

#define CATJOSI_GA 0x80000000
#define CATJOSI_WO 0x40000000
#define CATJOSI_NI 0x20000000
#define CATJOSI_HE 0x10000000
#define CATJOSI_TO 0x08000000
#define CATJOSI_DE 0x04000000
#define CATJOSI_YORI 0x02000000
#define CATJOSI_KARA 0x01000000
#define CATJOSI_NO 0x00800000
#define CATJOSI_HA 0x00400000
#define CATJOSI_MO 0x00200000
#define CATJOSI_OTHER 0x00100000 /* made, koso, sika, dake ... */
#define CATJOSI_NONE 0x00080000 /* no particle: the two words are one next to the other */
/* The first word is a verb or an adjective, in the form that goes before a noun (rentai) or in another one. */
#define CATJOSI_RENTAI 0x00040000
#define CATJOSI_NOT_RENTAI 0x00020000
#define CATJOSI_TOTEN 0x00008000 /* only a comma, "ya" or "ka" */
/* One of the words must have a numeral; without this the second one can have neither it nor a prefix (settogo). */
#define CATJOSI_SETTOGO 0x00000200
/* Only for the words that the phrases have already. */
#define CATJOSI_DEFAULT 0x00000100

/* The particles that show the case of a noun, its place or the topic. */
#define CATJOSI_CASE \
	(CATJOSI_GA | CATJOSI_WO | CATJOSI_NI | CATJOSI_HE | CATJOSI_TO | CATJOSI_DE | CATJOSI_YORI | CATJOSI_KARA \
	    | CATJOSI_HA | CATJOSI_MO)

/*
 * The categories of two nouns have only one byte, with the bits for the two directions of the search: _1 for CATDIR_A,
 * _2 for CATDIR_B.
 */
#define CATMEISI_NEXT_1 0x80 /* one next to the other */
#define CATMEISI_JOSI_1 0x40 /* with a particle */
#define CATMEISI_NO_1 0x20   /* only "no" */
#define CATMEISI_NEXT_2 0x08
#define CATMEISI_JOSI_2 0x04
#define CATMEISI_NO_2 0x02

/* The particles that the reading writes with one character, and with two. */
#define CATJOSI_LEN_1 (CATJOSI_WO | CATJOSI_NI | CATJOSI_HE | CATJOSI_TO | CATJOSI_HA | CATJOSI_MO)
#define CATJOSI_LEN_2 (CATJOSI_GA | CATJOSI_DE | CATJOSI_YORI | CATJOSI_KARA)

/* All the particles but "no", which goes with a noun. */
#define CATJOSI_KAKARI (CATJOSI_LEN_1 | CATJOSI_LEN_2 | CATJOSI_OTHER)

/* From the three bytes of a category. */
#define CATJOSI(p) \
	((((unsigned long)(p)[0] << 24) & 0xFF000000) + (((unsigned long)(p)[1] << 16) & 0x00FF0000) \
	    + (((unsigned long)(p)[2] << 8) & 0x0000FF00))
#define CATJOSI_AT(buf, i) \
	((((unsigned long)(buf)[i] << 24) & 0xFF000000) + (((unsigned long)(buf)[(i) + 1] << 16) & 0x00FF0000) \
	    + (((unsigned long)(buf)[(i) + 2] << 8) & 0x0000FF00))

#endif
