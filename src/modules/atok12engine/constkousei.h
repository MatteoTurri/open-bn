/*
 * Constants of the proofreading (kousei).
 */

#ifndef ATOK12ENGINE_CONSTKOUSEI_H
#define ATOK12ENGINE_CONSTKOUSEI_H

#include "htbl2.h"

/* The most morphemes (tag_KEITAISO) of a phrase. */
const short KEITAISO_MAX = 20;
/* HTBL2::hyokiNo: with one of these bits the word is in a dictionary. */
const unsigned long HYOKINO_IN_DIC = HYOKINO_OTHER_DIC | HYOKINO_MASK;

const int KOU_04 = 2;
/* The parts of a sub string of a comment on a wrong word: see CGoyouCmntData. */
const int GOYOU_PART_NUM = 4;
/* CGoyouCmntData::getMatchType(), the digit in the comment. The first four are treated in the same way. */
const int GOYOU_MATCH_0 = 0;
const int GOYOU_MATCH_1 = 1;
const int GOYOU_MATCH_2 = 2;
const int GOYOU_MATCH_3 = 3;
const int GOYOU_MATCH_LIST = 4; /* a sequence of words divided by '/', the last words of the phrases */

#endif
