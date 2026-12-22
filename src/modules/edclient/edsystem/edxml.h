/*
 * The XML parser of the EDSystem library: it walks the answer of the server and calls the handlers of the tags
 * listed in a table, which build the answer in memory.
 */

#ifndef EDXML_H
#define EDXML_H

#ifdef __cplusplus
extern "C" {
#endif

struct XMLTag;

/* The work area of ParseXMLContents. A command may continue it with fields of its own; the answer follows. */
typedef struct {
	/* 0x00 */ int answer; /* offset of the answer from here; 0: not created yet */
	/* 0x04 */ char *next; /* free memory after the answer, for the entries of the lists */
	/* 0x08 */ const struct XMLTag *tags; /* the table of the command */
} XMLContext; /* size = 0x0C */

/* The answer under construction, 0 if it was not created. */
#define XML_ANSWER(ctx) ((ctx)->answer != 0 ? (void *)((char *)(ctx) + (ctx)->answer) : 0)

/* A known tag; a table ends with a null name. */
typedef struct XMLTag {
	/* 0x00 */ char *name;
	/* 0x04 */ int unused; /* unused, but part of the layout */
	/* 0x08 */ void (*enter)(char *text, XMLContext *ctx); /* text: what follows the tag */
	/* 0x0C */ void (*leave)(char *text, XMLContext *ctx); /* text: the "<" of the closing tag */
} XMLTag; /* size = 0x10 */

void *ParseXMLContents(char *text, void *work, const XMLTag *tags);

#ifdef __cplusplus
}
#endif

#endif
