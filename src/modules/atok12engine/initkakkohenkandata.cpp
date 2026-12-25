/*
 * CAnalysis: the written forms of the brackets (kakko) and of the signs (kigou), which are not in the dictionaries.
 * The form that the user chooses goes to the first place (gakushu). The engine has a copy of the tables, but not of the
 * lists of the signs: a choice there is for all the sessions, and InitKakkoHenkanData() does not take it back.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "kakkocnv.h"
#include "mstrlen.h"

void CAnalysis::InitKakkoHenkanData()
{
	short i;

	for (i = 0; i < KAKKO_KOSU; i++)
		copynum(sizeof(KAKKO_CNV), pKakkoHenkanDataCns[i], &engine->kakkoHenkan[i]);
	for (i = 0; i < KIGOU_KOSU; i++)
		copynum(sizeof(KIGOU_CNV), pKigouHenkanDataCns[i], &engine->kigouHenkan[i]);
}

int CAnalysis::IsKakkoYomi(const unsigned char *yomi, short len)
{
	return IsOpenKakkoYomi(yomi, len) || IsCloseKakkoYomi(yomi, len);
}

int CAnalysis::IsKakko(unsigned char c)
{
	return IsOpenKakko(c) || IsCloseKakko(c);
}

/* Whether a reading begins with an open bracket and has no other bracket. 0 if they are not converted. */
int CAnalysis::IsOpenKakkoYomi(const unsigned char *yomi, short len)
{
	if (!engine->kakkoHenkanOn)
		return 0;
	if (IsOpenKakko(yomi[0])) {
		for (short i = 1; i < len; i++) {
			if (IsKakko(yomi[i]))
				return 0;
		}
		return 1;
	}
	return 0;
}

int CAnalysis::IsOpenKakko(unsigned char c)
{
	for (short i = 0; i < KAKKO_KOSU; i++) {
		if (c == engine->kakkoHenkan[i].open)
			return 1;
	}
	return 0;
}

int CAnalysis::IsCloseKakkoYomi(const unsigned char *yomi, short len)
{
	if (!engine->kakkoHenkanOn)
		return 0;
	if (IsCloseKakko(yomi[0])) {
		for (short i = 1; i < len; i++) {
			if (IsKakko(yomi[i]))
				return 0;
		}
		return 1;
	}
	return 0;
}

int CAnalysis::IsCloseKakko(unsigned char c)
{
	for (short i = 0; i < KAKKO_KOSU; i++) {
		if (c == engine->kakkoHenkan[i].close)
			return 1;
	}
	return 0;
}

int CAnalysis::IsMatchKakko(unsigned char open, unsigned char close)
{
	if (IsOpenKakko(open) && IsCloseKakko(close)) {
		for (short i = 0; i < KAKKO_KOSU; i++) {
			if (open == engine->kakkoHenkan[i].open && close == engine->kakkoHenkan[i].close)
				return 1;
		}
	}
	return 0;
}

/* The written forms of a bracket, the last chosen first. Returns 0 if it is not one, or if they are not converted. */
unsigned short *CAnalysis::GetKakkoHenkanHyoki(unsigned char c)
{
	if (!engine->kakkoHenkanOn)
		return 0;
	for (short i = 0; i < KAKKO_KOSU; i++) {
		if (c == engine->kakkoHenkan[i].open)
			return engine->kakkoHenkan[i].openHyoki;
		else if (c == engine->kakkoHenkan[i].close)
			return engine->kakkoHenkan[i].closeHyoki;
	}
	return 0;
}

/* The other bracket of the pair, both as written forms. Returns 0 if c is not one. */
unsigned short CAnalysis::GetMatchKakkoHyoki(unsigned short c)
{
	for (short i = 0; swzOpenKakkoHyoki[i]; i++) {
		if (c == swzOpenKakkoHyoki[i])
			return swzCloseKakkoHyoki[i];
		else if (c == swzCloseKakkoHyoki[i])
			return swzOpenKakkoHyoki[i];
	}
	return 0;
}

/* The user has chosen a written form: both brackets take it. Returns 0 if it is not one of the forms. */
int CAnalysis::GakuKakkoOrder(unsigned char c, unsigned short hyoki)
{
	short i, j;
	KAKKO_CNV *kakko;

	for (i = 0; i < KAKKO_KOSU; i++) {
		kakko = &engine->kakkoHenkan[i];
		if (c == kakko->open) {
			for (j = 0; kakko->openHyoki[j]; j++) {
				if (hyoki == kakko->openHyoki[j]) {
					SetKakkoOrder(kakko, j);
					return 1;
				}
			}
		} else if (c == kakko->close) {
			for (j = 0; kakko->closeHyoki[j]; j++) {
				if (hyoki == kakko->closeHyoki[j]) {
					SetKakkoOrder(kakko, j);
					return 1;
				}
			}
		}
	}
	return 0;
}

/* Moves the pair of forms `no` to the first place. */
void CAnalysis::SetKakkoOrder(KAKKO_CNV *kakko, short no)
{
	if (no == 0)
		return;

	const unsigned short open = kakko->openHyoki[no];
	const unsigned short close = kakko->closeHyoki[no];

	copynum_w(no, kakko->openHyoki, kakko->openHyoki + 1);
	kakko->openHyoki[0] = open;
	copynum_w(no, kakko->closeHyoki, kakko->closeHyoki + 1);
	kakko->closeHyoki[0] = close;
}

/* Whether a reading begins with a sign and has no other sign. */
int CAnalysis::IsKigouYomi(const unsigned char *yomi, short len)
{
	if (!engine->kakkoHenkanOn)
		return 0;
	if (IsKigou(yomi[0])) {
		for (short i = 1; i < len; i++) {
			if (IsKigou(yomi[i]))
				return 0;
		}
		return 1;
	}
	return 0;
}

int CAnalysis::IsKigou(unsigned char c)
{
	for (short i = 0; i < KIGOU_KOSU; i++) {
		if (c == engine->kigouHenkan[i].yomi)
			return 1;
	}
	return 0;
}

/* The same as GetKakkoHenkanHyoki(), for a sign. */
unsigned short *CAnalysis::GetKigouHenkanHyoki(unsigned char c)
{
	if (!engine->kakkoHenkanOn)
		return 0;
	for (short i = 0; i < KIGOU_KOSU; i++) {
		if (c == engine->kigouHenkan[i].yomi)
			return engine->kigouHenkan[i].hyoki;
	}
	return 0;
}

/* The user has chosen a written form of a sign. Returns 0 if it is not one of the forms. */
int CAnalysis::GakuKigouOrder(unsigned char c, unsigned short hyoki)
{
	short i, j;
	KIGOU_CNV *kigou;

	for (i = 0; i < KIGOU_KOSU; i++) {
		kigou = &engine->kigouHenkan[i];
		if (c == kigou->yomi) {
			for (j = 0; kigou->hyoki[j]; j++) {
				if (hyoki == kigou->hyoki[j]) {
					if (j == 0)
						return 1;
					copynum_w(j, kigou->hyoki, kigou->hyoki + 1);
					kigou->hyoki[0] = hyoki;
					return 1;
				}
			}
		}
	}
	return 0;
}
