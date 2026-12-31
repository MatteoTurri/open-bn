/*
 * The lists of callbacks of the widgets.
 */

#include "stP.h"

/* Returns the list with a new callback before the others, NULL without memory. */
stwCallbackList *stwCallbackList__new(stwCallbackList *next, stTcallbackProc proc, long long clientData,
    char *resourceName)
{
	stwCallbackList *this = STD_MALLOC(sizeof(stwCallbackList));

	if (this == NULL)
		return NULL;
	this->next = next;
	this->proc = proc;
	this->clientData = clientData;
	this->resourceName = resourceName;
	return this;
}

static void stwCallbackList__delete(stwCallbackList *this)
{
	if (this->next != NULL)
		stwCallbackList__delete(this->next);
	_stdFree(this);
}

void stwCallbackList__ClearAll(stwCallbackList **lists, u_int num)
{
	while (num--)
		*lists++ = NULL;
}

void stwCallbackList__DeleteAll(stwCallbackList **lists, u_int num)
{
	while (num--) {
		if (*lists != NULL) {
			stwCallbackList__delete(*lists);
			*lists = NULL;
		}
		lists++;
	}
}

void stwCallbackList__CallThem(stwCallbackList *list, stWidget widget, void *callData)
{
	while (list != NULL) {
		if (list->proc != NULL) {
			__ST_DEBUG_CalledCallbackCount++;
			list->proc(widget, list->clientData, callData);
		}
		list = list->next;
	}
}
