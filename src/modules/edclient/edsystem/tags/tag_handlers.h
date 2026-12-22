/*
 * The common parts of the tag handlers. Each request has a file with the handlers of the tags of its answer and its
 * table. The handler of the tag of the request creates the answer after the context; the others fill it: a string is
 * stored where the tag starts, its length where it ends, and its terminator only at the end of the record, because
 * the text is still being parsed.
 */

#ifndef TAG_HANDLERS_H
#define TAG_HANDLERS_H

#include <stdlib.h>
#include <string.h>

#include "../edanswer.h"
#include "../edres.h"
#include "../tag_tables.h"

/* The context of an answer with a list. */
typedef struct {
	/* 0x00 */ XMLContext base;
	/* 0x0C */ int index; /* of the current entry */
} ListContext; /* size = 0x10 */

/* The answer under construction; the context itself before the tag of the request creates it. */
static __inline__ void *get_answer(XMLContext *ctx)
{
	return ctx != 0 ? (char *)ctx + ctx->answer : 0;
}

/* Creates the answer after a context of context_size bytes: server_status is -1, the other fields 0. */
static __inline__ void *create_answer(XMLContext *ctx, int context_size, int answer_size)
{
	EDAnswer *answer = (EDAnswer *)((char *)ctx + context_size);

	ctx->answer = context_size;
	bzero(answer, answer_size);
	answer->server_status = -1;
	return answer;
}

/* Creates the entry index of a list of the answer, in the free memory, with its fields at 0. */
static __inline__ void *create_entry(XMLContext *ctx, void *list, int index, int size)
{
	void *entry = ctx->next;

	((void **)list)[index] = entry;
	ctx->next += size;
	bzero(entry, size);
	return entry;
}

/* The current entry of a list of record: ctx, a context of the given type, keeps its index. 0 if either is null. */
#define GET_ENTRY(record, list, ctx, type, index) \
	((record) != 0 && (ctx) != 0 ? (record)->list[((type *)(ctx))->index] : 0)

/* Terminates a string of the record. */
#define END_STRING(record, field) \
	if ((record)->field.text != 0) { \
		(record)->field.text[(record)->field.len] = '\0'; \
	}

/* The handlers of a field: get(ctx) returns the record of the given type that has it. */
#define ENTER_INT(tag, type, get, field) \
	static void enter_##tag(char *text, XMLContext *ctx) { \
		type *record = get(ctx); \
\
		if (record != 0) { \
			record->field = atoi(text); \
		} \
	}

#define ENTER_STRING(tag, type, get, field) \
	static void enter_##tag(char *text, XMLContext *ctx) { \
		type *record = get(ctx); \
\
		if (record != 0) { \
			record->field.text = text; \
		} \
	}

#define LEAVE_STRING(tag, type, get, field) \
	static void leave_##tag(char *text, XMLContext *ctx) { \
		type *record = get(ctx); \
\
		if (record != 0) { \
			record->field.len = text - record->field.text; \
		} \
	}

#endif
