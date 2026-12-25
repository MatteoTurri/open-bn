/*
 * The particles (josi) that a word can have at its end or not, as "asu" and "asu wa": the fields of such a word say
 * which one it is (BUNSUFFIX_NO_MASK, from 1).
 */

#ifndef ATOK12ENGINE_BUNJOSI_H
#define ATOK12ENGINE_BUNJOSI_H

#define BUNJOSI_KOSU 11

const unsigned char BUNJOSI_GA[] = "\xB6\xDE";
const unsigned char BUNJOSI_TO[] = "\xC4";
const unsigned char BUNJOSI_NI[] = "\xC6";
const unsigned char BUNJOSI_MO[] = "\xD3";
const unsigned char BUNJOSI_KA[] = "\xB6";
const unsigned char BUNJOSI_DA[] = "\xC0\xDE";
const unsigned char BUNJOSI_NO[] = "\xC9";
const unsigned char BUNJOSI_HA[] = "\xCA";
const unsigned char BUNJOSI_KARA[] = "\xB6\xD7";
const unsigned char BUNJOSI_NA[] = "\xC5";
const unsigned char BUNJOSI_NE[] = "\xC8";

#endif
