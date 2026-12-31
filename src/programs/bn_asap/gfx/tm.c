/*
 * Texture manager core: initialization, object allocation, reference counting
 * and deferred destruction. Released objects go to a pending list, and tmSync
 * frees them one call later.
 */

#include <string.h>

#include "programs/bn_asap/gfx/tm_int.h"

static struct TmObject *g_active_list;
static struct TmInitInfo g_defaultInitInfo; /* the object allocator, set by tmInitialize */
static struct TmObject *g_pending_list;
static struct TmObject *g_processing_list;

/* Frees every node of a list. */
static void _tmProcessDestroyList(struct TmObject *list)
{
	struct TmObject *node = list;
	struct TmObject *next;

	if (node == 0)
		return;
	do {
		next = node->list_next;
		g_defaultInitInfo.freeFn(node);
		node = next;
	} while (node != 0);
}

int tmInitialize(struct TmInitInfo *info)
{
	g_defaultInitInfo = *info;
	g_active_list = 0;
	g_pending_list = 0;
	g_processing_list = 0;
	return 0;
}

void tmShutdown(void)
{
	tmSync();
	tmSync();
	_tmProcessDestroyList(g_active_list);
}

TmHandle tmDuplicate(TmHandle h)
{
	struct TmObject *obj = (struct TmObject *)h;

	if (obj != 0)
		obj->ref_count++;
	return h;
}

int tmRelease(TmHandle h)
{
	struct TmObject *obj = (struct TmObject *)h;
	int rc;
	struct TmObject *node, *prev;

	if (h == 0)
		return 0;
	rc = obj->ref_count - 1;
	obj->ref_count = rc;
	if (rc <= 0) {
		if (obj->sync_free_cb != 0)
			obj->sync_free_cb((struct TmImage *)obj);

		prev = 0;
		for (node = g_active_list; node != obj; node = node->list_next)
			prev = node;
		if (prev != 0)
			prev->list_next = obj->list_next;
		else
			g_active_list = obj->list_next;

		obj->list_next = g_pending_list;
		g_pending_list = obj;
	}
	return rc;
}

void tmSync(void)
{
	struct TmObject *pending;

	_tmProcessDestroyList(g_processing_list);
	pending = g_pending_list;
	g_pending_list = 0;
	g_processing_list = pending;
}

/* Allocates and zeroes an object and puts it at the head of the active list. */
void *_tmAlloc(int allocSize, int clearSize)
{
	struct TmObject *obj;

	obj = (struct TmObject *)g_defaultInitInfo.allocFn(allocSize);
	if (obj == 0)
		return 0;
	memset(obj, 0, clearSize);
	obj->list_next = g_active_list;
	g_active_list = obj;
	return obj;
}
