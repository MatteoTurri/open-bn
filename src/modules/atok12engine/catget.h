/*
 * tagCATGET: the words that go together with a word (kyoki), as a dictionary gives them to the analysis.
 */

#ifndef ATOK12ENGINE_CATGET_H
#define ATOK12ENGINE_CATGET_H

struct tagCATGET {
	unsigned char *buf; /* the words of the system, then those of the user: the lists of CCatInfo */
	unsigned long size; /* the room in buf */
	unsigned long systemSize; /* in bytes, also when there is not so much room */
	unsigned long userSize;
};

#endif
