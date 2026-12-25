/*
 * tagKGRINF: the division (kugiri) of a word into two parts, the phrases or the words that it is made of.
 */

#ifndef ATOK12ENGINE_KGRINF_H
#define ATOK12ENGINE_KGRINF_H

struct tagKGRINF {
	/* Where the second part begins in the reading, 0 if the word is not divided. */
	unsigned char kugiriPos;
	/* The word of each part, without what is attached to it: reading, length of the written form (hyoki). */
	unsigned char yomiLen1;
	unsigned char yomi1[33];
	unsigned char hyokiLen1; /* in characters */
	/* Its parts of speech, in the form of the analysis. */
	unsigned char hinsi1[15];
	/* 0 if the word is not divided. */
	unsigned char yomiLen2;
	unsigned char yomi2[33];
	unsigned char hyokiLen2;
	unsigned char hinsi2[15];
};

#endif
