/*
 * CAnalysis: the new examination (again) of the phrases, when all the reading has been divided and converted: it looks
 * for the phrases that depend on a predicate and gives the words of a category to both. A sentence at a time (scope).
 * CSiji comes after it, then the choice by the field (SepBunyaCall).
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "cconvertengine.h"
#include "canalysis.h"

/* Returns 1 if some phrases got the words of a category, that can be the same that they had. */
int CAnalysis::SepAgain()
{
	short changed = 0;

	AgnSetBunsetuPos();
	AgnSetBunsetuInfo();
	if (agnBunsetuNum < 2)
		return 0;

	for (agnScopeStart = agnScopeEnd = 0; AgnScopeMain() == 1;) {
		if (AgnSetTotenPos(agnScopeStart, agnScopeEnd) != 1)
			continue;
		if (AgnKkrMain() == 1)
			changed = 1;
		if (AgnKakuMain() == 1)
			changed = 1;
	}
	return changed;
}

/* Goes to the next sentence with three phrases or more; returns 0 if there is none. */
int CAnalysis::AgnScopeMain()
{
	if (agnScopeEnd == 0 && agnActiveStart > 0) {
		if (AgnScopeNonActive() == 1)
			return 1;
	}
	for (;;) {
		if (agnBunsetuNum - agnScopeEnd < 2)
			return 0;
		if (AgnScopeActive() == 1)
			return 1;
	}
}

/* The sentence of the first phrase that can change, with those of its phrases that are decided. */
int CAnalysis::AgnScopeNonActive()
{
	short i;

	for (i = agnActiveStart - 1; i >= 0; i--) {
		if (agnBunsetu[i].kugiri & AGNKUGIRI_NOT_TOUTEN)
			break;
	}
	agnScopeStart = i + 1;

	for (i = agnActiveStart; i < agnBunsetuNum; i++) {
		if (agnBunsetu[i].kugiri & AGNKUGIRI_NOT_TOUTEN)
			break;
	}
	if (i >= agnBunsetuNum)
		agnScopeEnd = agnBunsetuNum - 1;
	else
		agnScopeEnd = i;

	if (agnScopeEnd < agnActiveStart)
		return 0;
	if (agnScopeEnd - agnScopeStart >= 2)
		return 1;
	return 0;
}

/* The one after agnScopeEnd; returns 0 if it has less than three phrases. */
int CAnalysis::AgnScopeActive()
{
	short start, i;

	if (agnScopeEnd == 0)
		start = 0;
	else
		start = agnScopeEnd + 1;

	for (i = start; i < agnBunsetuNum; i++) {
		if (!(agnBunsetu[i].kugiri & AGNKUGIRI_NOT_TOUTEN))
			break;
	}
	if (agnBunsetuNum - i < 2) {
		agnScopeEnd = agnBunsetuNum - 1;
		return 0;
	}

	agnScopeStart = i;
	for (i = agnScopeStart + 1; i < agnBunsetuNum; i++) {
		if (agnBunsetu[i].kugiri & AGNKUGIRI_NOT_TOUTEN)
			break;
	}
	if (i >= agnBunsetuNum)
		agnScopeEnd = agnBunsetuNum - 1;
	else
		agnScopeEnd = i;

	if (agnScopeEnd - agnScopeStart >= 2)
		return 1;
	return 0;
}
