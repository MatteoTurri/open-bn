/*
 * The lists of children of the composite widgets.
 */

#include "stP.h"

void stwWidgetElement__Init(stwWidgetElement *head)
{
	head->next = head->prev = head;
	head->widget = NULL;
	head->isWidget = 0;
}

/* Adds a widget between next and the element before it; NULL without memory. */
stwWidgetElement *stwWidgetElement__new(stWidget widget, stwWidgetElement *next)
{
	stwWidgetElement *prev = next->prev;
	stwWidgetElement *this = STD_MALLOC(sizeof(stwWidgetElement));

	if (this == NULL)
		return NULL;
	this->widget = widget;
	this->isWidget = 1;
	this->next = next;
	this->prev = prev;
	next->prev = this;
	prev->next = this;
	return this;
}

void stwWidgetElement__delete(stwWidgetElement *element)
{
	element->prev->next = element->next;
	element->next->prev = element->prev;
	_stdFree(element);
}

void stwWidgetElement__move_to_tail(stwWidgetElement *head, stwWidgetElement *element)
{
	stwWidgetElement *next = element->next;

	next->prev = element->prev;
	element->prev->next = next;
	head->prev->next = element;
	element->prev = head->prev;
	element->next = head;
	head->prev = element;
}

void stwWidgetElement__move_to_head(stwWidgetElement *head, stwWidgetElement *element)
{
	stwWidgetElement *next = element->next;

	next->prev = element->prev;
	element->prev->next = next;
	head->next->prev = element;
	element->prev = head;
	element->next = head->next;
	head->next = element;
}
