/*
 * Constants of the analysis: the bytes of the parts of speech (hinsi) in the form of the analysis.
 */

#ifndef ATOK12ENGINE_CONSTNUM_H
#define ATOK12ENGINE_CONSTNUM_H

/* The bytes 0, 4 and 6 have marks of several kinds: HINSI0_*, HINSI4_* and HINSI6_*. */
const int NUM_00 = 0;
const int HINPOS_DIC_MEISHI = 1; /* the bytes 1 to 3 have marks too: HINSI1_*, HINSI2_*, DIC_DOSHI_* */
const int HINPOS_DIC_FUKUSHI = 2;
const int HINPOS_DIC_DOSHI = 3;
const int NUM_04 = 4;
const int HINPOS_KOUSEI = 5; /* for the proofreading (kousei), in the high half: ANLHIN_KOUSEI_* */
const int NUM_06 = 6;
const int HINPOS_AUTO = 7;
const int HINPOS_APPINFO = 8;
const int HINPOS_KOYU = 9;
const int HINPOS_MEISHI = 0xA;
const int HINPOS_FUKUSHI = 0xB;
const int HINPOS_DOSHI = 0xC;
const int HINPOS_GODAN = 0xD;
const int HINPOS_GODAN2 = 0xE;
const int HINPOS_KATUYOU = 0xF; /* the inflected form: KATUYOU_* */
/* Not used. */
const int NUM_10 = 0xD;
const int NUM_11 = 0xE;
const int NUM_12 = 0xF;

#endif
