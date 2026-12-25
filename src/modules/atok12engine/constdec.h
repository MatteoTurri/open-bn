/*
 * Constants of the history of decisions.
 */

#ifndef ATOK12ENGINE_CONSTDEC_H
#define ATOK12ENGINE_CONSTDEC_H

/* CDecisionBunsetu::GetKugiriInfo(): how the phrase was divided (kugiri) */
const int DEC_KUGIRI_1 = 1;
const int DEC_KUGIRI_2 = 2;
const int DEC_KUGIRI_JOSI = 3;   /* the word is a particle (josi) */
const int DEC_KUGIRI_NO_FUZO = 4; /* a word without attached words */
const int DEC_KUGIRI_START = 5;  /* a phrase that does not continue the one before */

/* Offsets in a record, not used. HINSI and SIZE are without the lengths of the strings before them. */
const int DEC_REC_HEADER = 7;
const int DEC_REC_YOMI = 7;
const int DEC_REC_HINSI = 7;
const int DEC_REC_SIZE = 13;

const int DEC_BUNSETU_NO_MAX = 0xFFF;
const int DEC_CONNECTION_MAX = 15;
/* In HTBL2::hyokiNo: how many phrases the candidate joins. */
const int DEC_HYOKI_NO_MASK = 0x1E000;
#define ABBREV_NUM_SHIFT 13

/* The flags of the searches. */
const int DEC_CMP_HYOKI = 1; /* compare also the written form */
const int DEC_CMP_WHOLE = 2; /* with the attached words */
const int DEC_CMP_4 = 4;     /* given by the searches of the abbreviations, never tested */
const int DEC_CMP_EXACT = 8; /* a longer phrase does not match */

#endif
