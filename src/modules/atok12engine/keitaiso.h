/*
 * tag_KEITAISO: the morphemes (keitaiso) of a phrase for the proofreading: first the word with its ending, then each
 * of the attached words (fuzokugo). After the last one there is one with 0 as its end.
 */

#ifndef ATOK12ENGINE_KEITAISO_H
#define ATOK12ENGINE_KEITAISO_H

#include "fuzo.h"

/*
 * tag_KEITAISO::kind: a particle (josi), and of which sort, or the form of an inflected word: KATUYOU_*, where
 * GOKAN has the value of KEITAISO_JOSI.
 */
#define KEITAISO_JOSI 0x01
#define KEITAISO_JOSI_SYU 0x03     /* at the end of a sentence (syuu josi): "ka", "ne" */
#define KEITAISO_JOSI_SETUZOKU 0x05 /* between two sentences (setuzoku josi): "to" */
#define KEITAISO_JOSI_KAKARI 0x09  /* that sets a topic (kakari josi): "ha" */
#define KEITAISO_JOSI_HEIRETU 0x11 /* between two predicates: "te" (heiretu = of the same sort) */
#define KEITAISO_JOSI_KAKU 0x21    /* of a case (kaku josi): "wo", "ni" */
#define KEITAISO_JOSI_RENTAI 0x41  /* of a noun that goes with the next one (rentai josi): "no" */
/* That makes a noun of what stands before (juntai josi): "no". Other particles of a case have it too: "ga", "de". */
#define KEITAISO_JOSI_JUNTAI 0x81

struct tag_KEITAISO {
	unsigned short end; /* where it ends in the reading of the phrase */
	unsigned char kind;
};

#endif
