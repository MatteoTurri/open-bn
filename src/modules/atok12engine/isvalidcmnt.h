/*
 * What a comment of the dictionaries is, and whether it has to be shown.
 */

#ifndef ATOK12ENGINE_ISVALIDCMNT_H
#define ATOK12ENGINE_ISVALIDCMNT_H

#include "constcmnt.h"

class CConvertEngine;

/*
 * Whether a comment can be shown: the user wants its kind, and what follows the phrase `no` (-1 = there is none) does
 * not make another word of a trademark (apwzSyouhyouException).
 */
int bIsValidCmnt(const tagCMNTGET &cmnt, const CConvertEngine *engine, int no);
/* A comment to show as it is. */
int bIsNormalCmnt(const tagCMNTGET &cmnt);
/* Data for the proofreading (kousei): CKouseiCmntData. */
int bIsKouseiDataCmnt(const tagCMNTGET &cmnt);
/* Whether its first sub string takes the place of the word by itself. */
int bIsAutoSubstCmnt(const tagCMNTGET &cmnt);
/* Whether a string is among those of a list, divided by CMNT_SEPARATOR. */
int IsSameCommentExist(const unsigned short *cmnt, short len, const unsigned short *list, short listLen);

#endif
