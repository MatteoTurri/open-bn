/*
 * How a word is written: the okurigana and the half width and full width characters.
 */

#ifndef ATOK12ENGINE_HYOKIMODE_H
#define ATOK12ENGINE_HYOKIMODE_H

/* The members that a caller wants, in items. */
#define HYOKIMODE_OKURI 1
#define HYOKIMODE_HNZN 2
#define HYOKIMODE_HNZN_KIND 4
#define HYOKIMODE_HAN_KIGO 8
#define HYOKIMODE_ZEN_KIGO 0x10
#define HYOKIMODE_HNZN_TANGO_KIND 0x20
#define HYOKIMODE_ZEN_CODE_RULE 0x40

#define HYOKI_KIGO_SIZE 42

/* The value of okuri that takes the forms with any okurigana, one after the other; 0, 1 and 2 are one form each. */
#define OKURI_ANY 3

struct tagHYOKIMODE {
	unsigned long items; /* HYOKIMODE_* */
	unsigned long okuri;
	/* 1 if the characters of a word are made all half width or full width, as the members below say. */
	unsigned long hnZn;
	/* UNITY_*: the classes of characters, for UCSZorHUnityString(). */
	unsigned long hnZnKind;
	/* The symbols that are written in half width and in full width. */
	unsigned char hanKigo[HYOKI_KIGO_SIZE];
	unsigned char zenKigo[HYOKI_KIGO_SIZE];
	unsigned long hnZnTangoKind; /* the words for which it is done, TANGOKIND_* */
	unsigned long zenCodeRule; /* the codes of the full width characters, RULE_* */
};

#endif
