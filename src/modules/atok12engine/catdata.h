/*
 * The tables of the search of the categories (kyoki).
 */

#ifndef ATOK12ENGINE_CATDATA_H
#define ATOK12ENGINE_CATDATA_H

/* The parts of speech of the words of the user (HIN_*, from 1): the bytes from HINPOS_KOYU to HINPOS_DOSHI. */
extern unsigned char HinSet[41][4];
/* For the verbs of five steps, from HIN_KA5 to HIN_HA4: HINPOS_GODAN and HINPOS_GODAN2. */
extern unsigned char VecSet[10][2];

/* The first one is a word that always gives way to one that goes with the next phrase; the other is empty. */
extern unsigned short *CatDownHyoki[2];

#endif
