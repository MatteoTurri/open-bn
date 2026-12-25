/*
 * The default table from letters (romaji) to kana.
 */

#include "cromakana.h"

/* It has the layout of tag_RomaKanaInfo. */
unsigned char stRKDefault[sizeof(tag_RomaKanaInfo)] = {
#include "../../../assets/modules/atok12engine/romakanadefault.inc"
};
