/*
 * The handlers of the tags that all the answers have.
 */

#include "tag_handlers.h"

void _enter_ServerStatus(char *text, XMLContext *ctx)
{
	EDAnswer *answer = get_answer(ctx);

	if (answer != 0) {
		answer->server_status = atoi(text);
	}
}

void _enter_NowDate(char *text, XMLContext *ctx)
{
	EDAnswer *answer = get_answer(ctx);

	if (answer != 0) {
		answer->now_date.text = text;
	}
}

void _leave_NowDate(char *text, XMLContext *ctx)
{
	EDAnswer *answer = get_answer(ctx);

	if (answer != 0) {
		answer->now_date.len = text - answer->now_date.text;
	}
}
