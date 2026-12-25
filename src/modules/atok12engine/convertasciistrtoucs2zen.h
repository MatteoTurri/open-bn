/*
 * Conversions of characters and checks of the readings and of the written forms of the words.
 */

#ifndef ATOK12ENGINE_CONVERTASCIISTRTOUCS2ZEN_H
#define ATOK12ENGINE_CONVERTASCIISTRTOUCS2ZEN_H

/* The kana of the engine that JIS X 0201 does not have: these names are not used, kana.h has the others. */
const unsigned char READING_KANA_WI = 0xE0;
const unsigned char READING_KANA_WE = 0xE1;
const unsigned char READING_SMALL_KA = 0xE2;
const unsigned char READING_SMALL_KE = 0xE3;
const unsigned char READING_SMALL_WA = 0xE4;

/* What CheckReading() finds. */
const int READING_TOO_LONG = 4;
const int READING_BAD_START = 2;
const int READING_BAD_CHAR = 1;

void ConvertAsciiStrToUcs2Zen(unsigned short *dst, const unsigned char *src, int hira);
unsigned long UcsZenToUcsHan(unsigned short c); /* with UCSHAN_* (issonant.h) */

unsigned long CheckReading(const unsigned char *str);
int CheckStartReading(unsigned char c);
int CheckAvailableReading(unsigned char c);

int IsKatakana(unsigned short c);
int IsNumeric(unsigned short c);
int IsAlphabet(unsigned short c);
int IsSymbol(unsigned short c);

/* rule: RULE_TILDE and so on (issonant.h). */
int IsZenRuleCode(unsigned short c, unsigned long rule);
unsigned short GetZenRuleCode(unsigned short c);

int CheckProlong(unsigned short c, unsigned short next);
int IsHanKatakana(unsigned short c);

/* Whether the engine accepts a reading and a written form for a word; if not, err is one of the ATOKERR_ codes. */
int CheckKey(const unsigned char *key, unsigned long &err);
int CheckWord(const unsigned short *word, unsigned long &err);

#endif
