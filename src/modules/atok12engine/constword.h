/*
 * The parts of speech (hinsi), by the numbers that the user sees.
 */

#ifndef ATOK12ENGINE_CONSTWORD_H
#define ATOK12ENGINE_CONSTWORD_H

/*
 * Nouns (meishi) and proper nouns (koyu meishi): family name, first name, other name, place, organization, product,
 * other.
 */
const unsigned char HINSI_MEISHI = 1;
const unsigned char HINSI_KOYU_SEI = 2;
const unsigned char HINSI_KOYU_MEI = 3;
const unsigned char HINSI_KOYU_HOKA = 4;
const unsigned char HINSI_KOYU_CHIMEI = 5;
const unsigned char HINSI_KOYU_SOSHIKI = 6;
const unsigned char HINSI_KOYU_SHOHIN = 7;
const unsigned char HINSI_KOYU_IPPAN = 8;

/* Nouns that make a verb with suru (sahen) or zuru (zahen), or an adjective with na (keido). */
const unsigned char HINSI_MEISHI_SAHEN = 9;
const unsigned char HINSI_MEISHI_ZAHEN = 0xA;
const unsigned char HINSI_MEISHI_KEIDO = 0xB;
const unsigned char HINSI_MEISHI_SAHEN_KEIDO = 0xC;

/* Numeral, adverb, adnominal, conjunction, interjection, word that stands alone. */
const unsigned char HINSI_SUSHI = 0xD;
const unsigned char HINSI_FUKUSHI = 0xE;
const unsigned char HINSI_RENTAISHI = 0xF;
const unsigned char HINSI_SETSUZOKUSHI = 0x10;
const unsigned char HINSI_KANDOSHI = 0x11;
const unsigned char HINSI_DOKURITSUGO = 0x12;

/* Prefix, prefix of a numeral, suffix, counter. */
const unsigned char HINSI_SETTOGO = 0x13;
const unsigned char HINSI_KANSUSHI = 0x14;
const unsigned char HINSI_SETSUBIGO = 0x15;
const unsigned char HINSI_JOSUSHI = 0x16;

/* Verbs: five steps (godan) by row, four steps, one step (ichidan), kuru (kahen), suru, zuru. */
const unsigned char HINSI_KA5 = 0x17;
const unsigned char HINSI_GA5 = 0x18;
const unsigned char HINSI_SA5 = 0x19;
const unsigned char HINSI_TA5 = 0x1A;
const unsigned char HINSI_NA5 = 0x1B;
const unsigned char HINSI_BA5 = 0x1C;
const unsigned char HINSI_MA5 = 0x1D;
const unsigned char HINSI_RA5 = 0x1E;
const unsigned char HINSI_WA5 = 0x1F;
const unsigned char HINSI_HA4 = 0x20;
const unsigned char HINSI_ICHIDAN = 0x21;
const unsigned char HINSI_KAHEN = 0x22;
const unsigned char HINSI_SAHEN = 0x23;
const unsigned char HINSI_ZAHEN = 0x24;

/* Adjectives: in i (keiyoshi), the same with the u of the west, in na (keiyodoshi), in taru. */
const unsigned char HINSI_KEIYOSHI = 0x25;
const unsigned char HINSI_KEIYOSHI_U = 0x26;
const unsigned char HINSI_KEIYODOSHI = 0x27;
const unsigned char HINSI_KEIDO_TARI = 0x28;

/* A single character. */
const unsigned char HINSI_TANKANJI = 0x29;

#endif
