/*
 * The grab of the mouse, kept in the application shell.
 */

#include "stP.h"

/* Finds the shell of a widget and where it keeps the grabber; without one the calling function returns failure.
   The last test is redundant as written: it checks the address of a field. */
#define FIND_GRABBER(shell, grabber, widget, failure) \
	{ \
		(shell) = (stApplicationShellWidget)stGetAncestor(widget); \
		if ((shell) == NULL) \
			return failure; \
		if (!stIsSubclass((stWidget)(shell), st_applicationShellClass)) \
			return failure; \
		(grabber) = &(shell)->applicationShell.grabber; \
		if ((grabber) == NULL) \
			return failure; \
	}

void _stGrabInit(stWidget widget)
{
	stApplicationShellWidget shell = (stApplicationShellWidget)stGetAncestor(widget);

	if (shell == NULL)
		return;
	if (!stIsSubclass((stWidget)shell, st_applicationShellClass))
		return;
	shell->applicationShell.grabber = NULL;
}

int _stIsThisGrabber(stWidget widget)
{
	stApplicationShellWidget shell;
	stWidget *grabber;

	FIND_GRABBER(shell, grabber, widget, 0);
	return *grabber == widget;
}

int _stIsThisGrabber_forParts(stWidget part, stWidget owner)
{
	stApplicationShellWidget shell;
	stWidget *grabber;

	FIND_GRABBER(shell, grabber, owner, 0);
	return *grabber == part;
}

int _stIsThereGrabber(stWidget widget)
{
	stApplicationShellWidget shell;
	stWidget *grabber;

	FIND_GRABBER(shell, grabber, widget, 0);
	return *grabber != NULL;
}

int _stIsThereGrabber_forParts(stWidget part, stWidget owner)
{
	stApplicationShellWidget shell;
	stWidget *grabber;

	FIND_GRABBER(shell, grabber, owner, 0);
	return *grabber != NULL;
}

stWidget _stGetGrabber(stWidget widget)
{
	stApplicationShellWidget shell;
	stWidget *grabber;

	FIND_GRABBER(shell, grabber, widget, NULL);
	return *grabber;
}

int _stGrab(stWidget widget)
{
	stApplicationShellWidget shell;
	stWidget *grabber;

	FIND_GRABBER(shell, grabber, widget, 0);
	if (*grabber != NULL)
		return 0;
	*grabber = widget;
	__stGrab(widget);
	stwEvent__AddEvent_PseudoMouseMotion(&shell->applicationShell.event);
	return 1;
}

int _stGrab_forParts(stWidget part, stWidget owner)
{
	stApplicationShellWidget shell;
	stWidget *grabber;

	FIND_GRABBER(shell, grabber, owner, 0);
	if (*grabber != NULL)
		return 0;
	*grabber = part;
	__stGrab(part);
	stwEvent__AddEvent_PseudoMouseMotion(&shell->applicationShell.event);
	return 1;
}

int _stUnGrab(stWidget widget)
{
	stApplicationShellWidget shell;
	stWidget *grabber;

	FIND_GRABBER(shell, grabber, widget, 0);
	if (*grabber == NULL)
		return 0;
	__stUnGrab(*grabber);
	stwEvent__AddEvent_PseudoMouseMotion(&shell->applicationShell.event);
	*grabber = NULL;
	return 1;
}

int _stUnGrab_forParts(stWidget part, stWidget owner)
{
	stApplicationShellWidget shell;
	stWidget *grabber;

	FIND_GRABBER(shell, grabber, owner, 0);
	if (*grabber == NULL)
		return 0;
	__stUnGrab(*grabber);
	stwEvent__AddEvent_PseudoMouseMotion(&shell->applicationShell.event);
	*grabber = NULL;
	return 1;
}

/* Queues a motion of the mouse where it is, to find the widget under it again after a change. */
void _stMakePseudoEvent(stWidget widget)
{
	stApplicationShellWidget shell = (stApplicationShellWidget)stGetAncestor(widget);

	if (shell == NULL)
		return;
	if (!stIsSubclass((stWidget)shell, st_applicationShellClass))
		return;
	stwEvent__AddEvent_PseudoMouseMotion(&shell->applicationShell.event);
}
