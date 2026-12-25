/*
 * Conversion between the engine's 8-bit characters (JIS X 0201 and a few kana of its own from 0xE0) and
 * UCS-2, and between the half-width (han) and full-width (zen) forms.
 */

#ifndef ATOK12ENGINE_ISSONANT_H
#define ATOK12ENGINE_ISSONANT_H

#include "kana.h"

/* The kinds of a character: the high half of the result of UCSToAscii(). */
#define KIND_KATAKANA 0x0001
#define KIND_ALPHA 0x0002
#define KIND_DIGIT 0x0004
#define KIND_SYMBOL 0x0008
#define KIND_HIRAGANA 0x0010
#define KIND_KANA_SYMBOL 0x0020
#define KIND_UPPER 0x0040
#define KIND_ZEN 0x0080
#define KIND_RARE_HIRAGANA 0x0100 /* wi, we, small wa */
#define KIND_RARE_KATAKANA 0x0200 /* wi, we, small wa, ka, ke */
/* Only from GetUCSStringAttrForConvert(). */
#define KIND_USER_DEFINED 0x2000
#define KIND_NOT_JIS 0x4000  /* outside the characters of JIS X 0208 */
#define KIND_NOT_SJIS 0x8000 /* it does not survive the conversion to Shift JIS */

/* The choice between the two full-width forms of a symbol. */
#define RULE_TILDE 0x0001     /* '~' is U+FF5E, not U+FFE3 */
#define RULE_BACKQUOTE 0x0002 /* '`' is U+2018, not U+FF40 */
#define RULE_ASTERISK 0x0004  /* '*' is U+203B, not U+FF0A */
#define RULE_ALL 0x0007

/* What UCSZorHUnity() converts, for each kind. */
#define UNITY_KANA_HAN 0x00000001
#define UNITY_KANA_ZEN 0x00000002
#define UNITY_KANA (UNITY_KANA_HAN | UNITY_KANA_ZEN)
#define UNITY_ALPHA_HAN 0x00000100
#define UNITY_ALPHA_ZEN 0x00000200
#define UNITY_ALPHA (UNITY_ALPHA_HAN | UNITY_ALPHA_ZEN)
#define UNITY_DIGIT_HAN 0x00010000
#define UNITY_DIGIT_ZEN 0x00020000
#define UNITY_DIGIT (UNITY_DIGIT_HAN | UNITY_DIGIT_ZEN)
#define UNITY_SYMBOL_HAN 0x01000000 /* only in CConvertEngine::zenHanKoho */
#define UNITY_SYMBOL_ZEN 0x02000000

#define UNITY_SYMBOL_MAX 40 /* length of a list of symbols to convert */

/* What UCSZorHUnity() did: the high half of its result. */
#define UNITY_DONE_ZEN 0x0001
#define UNITY_DONE_HAN 0x0002
#define UNITY_ADD_DAKUTEN 0x0010
#define UNITY_ADD_HANDAKUTEN 0x0020
#define UNITY_JOINED 0x0040 /* the voicing mark that follows is included */

/* The mode of KCONVE_w() and UCSHanToUCSZen(). */
#define HANZEN_HIRAGANA 0x0001 /* else katakana */
#define HANZEN_DAKUTEN 0x0100  /* the kana with the mark */
#define HANZEN_HANDAKUTEN 0x0200

/* What UCSZenToUCSHan() and UcsZenToUcsHan() add to the half-width character. */
#define UCSHAN_KANA 0x00010000 /* a kana of kanaToHan (kanatohan.h); from UCSZenToUCSHan() only a hiragana */
/* The half-width form has two characters: the voicing mark follows the kana. */
#define UCSHAN_DAKUTEN 0x01000000
#define UCSHAN_HANDAKUTEN 0x02000000
#define UCSHAN_SAME 0x80000000 /* the character was half-width already */

/* The mode of GetUCSStringAttrForConvert() and GetUCSStringAttrForRegister(). */
#define UCSATTR_KIND 0 /* the KIND_* that UCSToAscii() gives */
#define UCSATTR_CODE 1 /* KIND_USER_DEFINED, KIND_NOT_JIS and KIND_NOT_SJIS */
#define UCSATTR_ALL 2

int isSonant(unsigned char c, unsigned char mark, int hira);
unsigned short KCONVE_w(unsigned short c, unsigned short mode, unsigned short rule);
unsigned short HANCVT_w(unsigned char c);
unsigned short AsciiToUCS(unsigned char c);
unsigned short UCSHanToUCSZen(unsigned short c, unsigned short mode, unsigned short rule);
unsigned long UCSZenToUCSHan(unsigned short c, unsigned short hira, unsigned short rule);
unsigned long UCSToAscii(unsigned short c, unsigned short rule);
int SingleByteToWideCharWithCpatchRule(const char *src, int len, unsigned short *dst, int hira, unsigned short rule);
unsigned long UCSZorHUnity(unsigned short c, unsigned short next, unsigned short rule, unsigned long flags,
    const unsigned char *hanSymbols, const unsigned char *zenSymbols);
int UCSZorHUnityString(unsigned short *src, short len, unsigned short *dst, short *dstLen, short max,
    unsigned short rule, unsigned long flags, const unsigned char *hanSymbols, const unsigned char *zenSymbols);
unsigned long GetUCSStringAttrForRegister(int mode, const unsigned short *str, short len, unsigned short *attr);
unsigned long GetUCSStringAttrForConvert(int mode, const unsigned short *str, short len, unsigned short *attr,
    unsigned short rule);
int MbyteKorH(unsigned char c);
int WcharKorH(unsigned short c);
int StrnKorH(unsigned char *str, int pos);

#endif
