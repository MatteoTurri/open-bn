/*
 * The results of SearchWord() of CDicFile, CDicContEdit and CDicSet, that go up to the dictionary utility.
 */

#ifndef ATOK12ENGINE_SEARCHWORD_H
#define ATOK12ENGINE_SEARCHWORD_H

/* What of the word is not there. */
enum {
	SEARCHWORD_OK = 0,
	SEARCHWORD_NO_HINSI = 3,
	SEARCHWORD_NO_HYOKI = 4,
	SEARCHWORD_NO_YOMI = 5,
	SEARCHWORD_NO_KIND = 6
};

#endif
