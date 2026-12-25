/*
 * tagPRONOUN: the marks that a dictionary has for the names, in the place of a word that goes together with another.
 */

#ifndef ATOK12ENGINE_PRONOUN_H
#define ATOK12ENGINE_PRONOUN_H

/* Nothing reads them: no code calls CAnalysis::GetCatProNoun(). */
struct tagPRONOUN {
	unsigned short nameSei;
	unsigned short nameMei;
	unsigned short nameEtc;
	unsigned short place;
	unsigned short system;
	unsigned short goods;
	unsigned short humanAll;
};

#endif
