/*
 * Constants of the analysis. Those with a number for a name (LIM_*) are not used.
 */

#ifndef ATOK12ENGINE_CONSTLIM_H
#define ATOK12ENGINE_CONSTLIM_H

const short LIM_00 = 0;
const short LIM_01 = 1;
const short LIM_02 = 2;
const short LIM_03 = 5;

const unsigned char LIM_04 = 0;
const unsigned char LIM_05 = 3;
const unsigned char LIM_06 = 4;
const unsigned char LIM_07 = 7;
const unsigned char LIM_08 = 0x20;
const unsigned char LIM_09 = 0x20;
const unsigned char LIM_0A = 0x16;
const unsigned char LIM_0B = 0x14;
const unsigned char LIM_0C = 0x10;
const unsigned char LIM_0D = 9;
const unsigned char LIM_0E = 8;
const unsigned char LIM_0F = 7;
const unsigned char LIM_10 = 6;
const unsigned char LIM_11 = 5;
const unsigned char LIM_12 = 4;
const unsigned char LIM_13 = 3;
const unsigned char LIM_14 = 2;
const unsigned char LIM_15 = 1;

const short LIM_16 = 0;
const short LIM_17 = 4;
const short LIM_18 = 6;
const short LIM_19 = 0;
const short LIM_1A = 1;
const short LIM_1B = 2;
const short LIM_1C = 3;
const short LIM_1D = 4;
const short LIM_1E = 6;
const short LIM_1F = 0;
const short LIM_20 = 1;
const short LIM_21 = 2;
const short LIM_22 = 3;
const short LIM_23 = 4;
const short LIM_24 = 5;
const short LIM_25 = 0x5A;
const short LIM_26 = -1;
const short LIM_27 = -1;
const short LIM_28 = 0x10;
const short LIM_29 = 0xC8;
/*
 * EXCEPT::state: no rule, one whose first or whose next cut is to come, one that waits for the start of a phrase. The
 * engine never sets EXCSTATE_3.
 */
const short EXCSTATE_NONE = 0;
const short EXCSTATE_FIRST_CUT = 1;
const short EXCSTATE_NEXT_CUT = 2;
const short EXCSTATE_3 = 3;
const short EXCSTATE_WAIT_HEAD = 4;

#endif
