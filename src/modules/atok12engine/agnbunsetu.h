/*
 * AGN_BUNSETU: a phrase in the new examination of a division that is already there (agn = again). It looks for the
 * phrases that depend on another one (kakari) and for the predicate that they depend on (uke), and gives them the
 * words that go together.
 */

#ifndef ATOK12ENGINE_AGNBUNSETU_H
#define ATOK12ENGINE_AGNBUNSETU_H

/* AGN_BUNSETU::kugiri: the punctuation */
#define AGNKUGIRI_KUTEN 0x80 /* a full stop at the end */
#define AGNKUGIRI_KUTEN_ONLY 0x40 /* only a full stop */
#define AGNKUGIRI_TOUTEN 0x20 /* a comma at the end */
#define AGNKUGIRI_TOUTEN_ONLY 0x10 /* only a comma */
#define AGNKUGIRI_QUESTION 0x08
#define AGNKUGIRI_EXCLAMATION 0x04
#define AGNKUGIRI_OPEN 0x02 /* an open bracket at the beginning */
#define AGNKUGIRI_CLOSE 0x01
/* A phrase that is only the end of a sentence. */
#define AGNKUGIRI_SENTENCE \
	(AGNKUGIRI_KUTEN_ONLY | AGNKUGIRI_QUESTION | AGNKUGIRI_EXCLAMATION)
/* All but the commas. */
#define AGNKUGIRI_NOT_TOUTEN \
	(AGNKUGIRI_KUTEN | AGNKUGIRI_SENTENCE | AGNKUGIRI_OPEN | AGNKUGIRI_CLOSE)

/* AGN_BUNSETU::kakari. The bits _2 are those of the second candidate. */
#define AGNKAKARI_OK 0x80 /* it can depend on a predicate */
#define AGNKAKARI_JOSI 0x40 /* with only a particle of a case after the word */
#define AGNKAKARI_OK_2 0x08
#define AGNKAKARI_JOSI_2 0x04

/* AGN_BUNSETU::uke: the word can be a predicate */
#define AGNUKE_DOSI 0x80 /* a verb */
#define AGNUKE_KEIYOSI 0x40 /* an adjective */
#define AGNUKE_SAHEN 0x20 /* with DOSI: the noun of a verb with "suru", which is not there */
#define AGNUKE_DOSI_2 0x08
#define AGNUKE_KEIYOSI_2 0x04

struct AGN_BUNSETU {
	unsigned long josi;   /* CATJOSI_*: the particle at the end */
	unsigned char catPos; /* CATPOS_*: if it is in a category already */
	unsigned char unk_5;  /* unused, but part of the layout */
	unsigned char kugiri; /* AGNKUGIRI_* */
	unsigned char kakari; /* AGNKAKARI_* */
	unsigned char uke;    /* AGNUKE_* */
	/* How far the phrase it goes with is: after it if this one is the kakari, before it if it is the uke. */
	unsigned char distance; /* set, never read */
};

#define TOTEN_MAX 10

/* CAnalysis::agnKakariKoho, agnUkeKoho ...: the word of the phrase or the second candidate */
#define AGNKOHO_1 1
#define AGNKOHO_2 2

/* CAnalysis::agnYogenType: what the words attached to the predicate make of it */
#define YOGENTYPE_NORMAL 0x80
#define YOGENTYPE_PASSIVE 0x40 /* "reru" */
#define YOGENTYPE_CAUSATIVE 0x20 /* "seru" */
#define YOGENTYPE_KIBO 0x10 /* a wish: "tai" */
#define YOGENTYPE_KEKKA 0x04 /* a result: "te aru" */

#endif
