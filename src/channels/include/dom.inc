/*
 * The elements of the page.
 */

#if defined _dom_included
	#endinput
#endif
#define _dom_included

native domRoot();
// First element under tag with that name and "id" (empty: any); deep: the whole subtree
native domFindTag(tag, const name[], const id[] = "", deep);
// Neighbours named name (empty: any)
native domFirstChild(tag, const name[] = "");
native domLastChild(tag, const name[] = "");
native domNext(tag, const name[] = "");
native domPrev(tag, const name[] = "");
native domParent(tag);
native domGetTagName(tag, name[], maxlength);
// An attribute, or the text of the element without a name
native domGetData(tag, const name[] = "", value[], maxlength); // 1 when it has it
// The same
native domSetData(tag, const name[], const value[]);
native domAddTag(tag, const name[]);
// New element before tag
native domInsertTag(tag, const name[]);
native domDump(tag, name[], maxlength);

#if KIT >= 6 && KIT < 9 // the others have it in cdl.inc
// Queues the download that the element tag describes
native cdlQueAdd(tag, reserved);
#endif
