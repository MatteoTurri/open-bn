/*
 * stComposite, the class of the widgets that contain others: it keeps the list of the children, clips and draws them,
 * and passes them the events.
 */

#include "stP.h"

#define NUM_CALLBACKS 1

static void drawChildren(stCompositeWidget composite);
static void checkChildrenVisible(stCompositeWidget composite);

static void initPackets(stCompositeWidget composite);
static void initClipPacket(stCompositeWidget composite);
static void initNoClipPacket(stCompositeWidget composite);
static void updateClipPacket(stCompositeWidget composite);
static void updateOffset(stCompositeWidget composite);
static void updateScissor(stCompositeWidget composite);
static void beginDraw(stCompositeWidget composite);

static void clipChildren(stCompositeWidget composite);
static void setChildrenClipRegion(stCompositeWidget composite);

static int newChild(stCompositeWidget composite, stWidget child);
static int wantsEvent(stTevent *event, unsigned long long mask);
static int handleCompositeEvent(stCompositeWidget composite, stTevent *event, int offsetX16, int offsetY16,
    stWidget child, int isThereGrabber);
static void focusOut(stWidget *focusedChild);
static int handleMouseEvent(stCompositeWidget composite, stTevent *event, int offsetX16, int offsetY16, stWidget child,
    int isThereGrabber, int *isInside, int *hasLeft);
static int handleKeyboardEvent(stCompositeWidget composite, stTevent *event, int offsetX16, int offsetY16,
    stWidget child);
static stwWidgetElement *getPreviousChild(stCompositeWidget composite, stwWidgetElement *element);

static void classInitialize(void);
static void classPartInitialize(stWidgetClass widgetClass);
static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs);
static void destroy(stWidget widget, stWidget topLevelShell);
static void draw(stWidget widget);
static void noDraw(stWidget widget);
static void updatePacket(stWidget widget);
static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs);
static void childResized(stWidget widget, stWidget child);
static void childMoved(stWidget widget, stWidget child);
static void setMetaAlphaValue(stWidget widget, int alpha);
static void resetMetaFader(stWidget widget, int mode);
static void setPosition16(stWidget widget, int x16, int y16);
static void setSize16(stWidget widget, int width16, int height16);
static void calcOffset(stWidget widget);
static void calcClipRegion(stWidget widget);
static void calcChildrenDrawableRect(stWidget widget, int *x, int *y, int *width, int *height);
static void setParentClipRegion(stWidget widget, int originX, int originY, stTclipRegion *parentClip);
static void setChildClipRegion(stWidget widget, stWidget child);
static void addChild(stWidget widget, stWidget child);
static void deleteChild(stWidget widget, stWidget child);
static void removeChild(stWidget widget, stWidget child);
static int eventProc(stWidget widget, stTevent *event, int offsetX16, int offsetY16);
static int checkVisible(stWidget widget);
static void dumpResources(stWidget widget, stWidgetClass widgetClass);

/* The default values of the resources. */
static const int defaultDrawChildrenCallback = 0;
static const int defaultDrawBackgroundAndBorder = 1;
static const int defaultEventPropagation = 0;

static stwResource resources[] = {
	STW_RESOURCE(stNdrawChildrenCallback, callback, stTcompositeRec, composite.drawChildrenCallback,
	    &defaultDrawChildrenCallback),
	STW_RESOURCE(stNdrawBackgroundAndBorder, bool, stTcompositeRec, composite.drawBackgroundAndBorder,
	    &defaultDrawBackgroundAndBorder),
	STW_RESOURCE(stNeventPropagation, bool, stTcompositeRec, composite.eventPropagation, &defaultEventPropagation),
};

stTcompositeClassRec st_compositeClassRec = {
	{
	    (stWidgetClass)&st_coreClassRec,
	    "stComposite",
	    sizeof(stTcompositeRec),
	    classInitialize,
	    classPartInitialize,
	    0,
	    NULL,
	    NULL,
	    initialize,
	    destroy,
	    resources,
	    sizeof(resources) / sizeof(resources[0]),
	    1,
	    1,
	    {
	        draw,
	        noDraw,
	        stInherit,
	        updatePacket,
	        setPosition16,
	        stInherit,
	        setSize16,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        eventProc,
	        addChild,
	        deleteChild,
	        setValues,
	        stInherit,
	        childResized,
	        childMoved,
	        stInherit,
	        checkVisible,
	        stInherit,
	        stInherit,
	        dumpResources,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        setMetaAlphaValue,
	        stInherit,
	        resetMetaFader,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        ST_END_OF_METHODS,
	    },
	},
	{
	    removeChild,
	    setParentClipRegion,
	    setChildClipRegion,
	    calcOffset,
	    calcClipRegion,
	    calcChildrenDrawableRect,
	    ST_END_OF_METHODS,
	},
};

stWidgetClass st_compositeClass = (stWidgetClass)&st_compositeClassRec;

stWidget stCreateComposite(stWidget parent, const char *name, stTarg *args, int numArgs)
{
	return _stCreateWidget(st_compositeClass, parent, name, args, numArgs);
}

/* The position of the origin of the children on the screen. */
void stComposite__GetScrollPosition16(stWidget widget, int *x16, int *y16)
{
	stCompositeWidget composite = (stCompositeWidget)widget;

	*x16 = composite->composite.originX + composite->core.x + composite->core.borderWidth;
	*y16 = composite->composite.originY + composite->core.y + composite->core.borderWidth;
}

/* Above all the other children. */
void stComposite__SendToTop(stWidget composite, stWidget child)
{
	stwWidgetElement *head = &((stCompositeWidget)composite)->composite.children;
	stwWidgetElement *element = head;

	while (element->next != head) {
		element = element->next;
		if (child == element->widget) {
			stwWidgetElement__move_to_tail(head, element);
			break;
		}
	}
}

/* Below all the other children. */
void stComposite__SendToBottom(stWidget composite, stWidget child)
{
	stwWidgetElement *head = &((stCompositeWidget)composite)->composite.children;
	stwWidgetElement *element = head;

	while (element->next != head) {
		element = element->next;
		if (child == element->widget) {
			stwWidgetElement__move_to_head(head, element);
			break;
		}
	}
}

/* Just above another child. */
void stComposite__SendToFront(stWidget composite, stWidget child, stWidget sibling)
{
	stwWidgetElement *head, *element;
	stwWidgetElement *childElement = NULL;

	if (child == sibling)
		return;
	element = &((stCompositeWidget)composite)->composite.children;
	head = element;
	for (element = element->next; element != head; element = element->next) {
		if (child == element->widget) {
			childElement = element;
			break;
		}
	}
	if (childElement == NULL)
		return;
	element = head;
	while (element->next != head) {
		element = element->next;
		if (sibling == element->widget) {
			if (element->next != childElement)
				stwWidgetElement__move_to_tail(element->next, childElement);
			break;
		}
	}
}

/* Just below another child. */
void stComposite__SendToBack(stWidget composite, stWidget child, stWidget sibling)
{
	stwWidgetElement *head, *element;
	stwWidgetElement *childElement = NULL;

	if (child == sibling)
		return;
	element = &((stCompositeWidget)composite)->composite.children;
	head = element;
	for (element = element->next; element != head; element = element->next) {
		if (child == element->widget) {
			childElement = element;
			break;
		}
	}
	if (childElement == NULL)
		return;
	element = head;
	while (element->next != head) {
		element = element->next;
		if (sibling == element->widget) {
			stwWidgetElement__move_to_tail(element, childElement);
			break;
		}
	}
}

/* The part of the widget where its children are visible, relative to the parent of the widget. */
void stComposite__CalcChildrenDrawableRect(stWidget composite, int *x, int *y, int *width, int *height)
{
	COMPOSITE_METHODS(composite).calcChildrenDrawableRect(composite, x, y, width, height);
}

int stComposite__GetNumChildren(stWidget composite)
{
	return ((stCompositeWidget)composite)->composite.numChildren;
}

static void classInitialize(void)
{}

static void classPartInitialize(stWidgetClass widgetClass)
{
	stTcompositeClassRec *compositeClass = (stTcompositeClassRec *)widgetClass;

	_stInitVirtualFunction(widgetClass, (void **)&compositeClass->composite, ST_NUM_METHODS(stTcompositeClassPart));
}

static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs)
{
	stCompositeWidget composite = (stCompositeWidget)widget;

	initPackets(composite);
	stwWidgetElement__Init(&composite->composite.children);
	composite->composite.numChildren = 0;
	composite->composite.isDrawable = 1;
	composite->composite.originX = 0;
	composite->composite.originY = 0;
	composite->composite.clip.parentX0 = 0;
	composite->composite.clip.parentY0 = 0;
	composite->composite.clip.parentX1 = stllScreenWidth << 4;
	composite->composite.clip.parentY1 = stllScreenHeight << 4;
	composite->composite.focusedChild = NULL;
	COMPOSITE_METHODS(composite).calcClipRegion(widget);
	COMPOSITE_METHODS(composite).calcOffset(widget);
}

static void destroy(stWidget widget, stWidget topLevelShell)
{
	stwCallbackList__DeleteAll(&((stCompositeWidget)widget)->composite.drawChildrenCallback, NUM_CALLBACKS);
}

static void draw(stWidget widget)
{
	stCompositeWidget composite = (stCompositeWidget)widget;
	stTanyCallbackData data;

	beginDraw(composite);
	if (composite->composite.drawBackgroundAndBorder)
		CORE_METHODS.draw(widget);
	else
		CORE_METHODS.noDraw(widget);
	if (composite->composite.drawChildrenCallback != NULL) {
		data.reason = stCR_DRAW_CHILDREN;
		stwCallbackList__CallThem(composite->composite.drawChildrenCallback, widget, &data);
	}
	if (composite->composite.isDrawable)
		drawChildren(composite);
	stllXOffset16 = composite->composite.savedXOffset16;
	stllYOffset16 = composite->composite.savedYOffset16;
}

static void noDraw(stWidget widget)
{
	stCompositeWidget composite = (stCompositeWidget)widget;

	beginDraw(composite);
	CORE_METHODS.noDraw(widget);
	stllXOffset16 = composite->composite.savedXOffset16;
	stllYOffset16 = composite->composite.savedYOffset16;
}

static void updatePacket(stWidget widget)
{
	CORE_METHODS.updatePacket(widget);
	updateClipPacket((stCompositeWidget)widget);
}

static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs)
{
	stCompositeWidget composite = (stCompositeWidget)widget;
	stCompositeWidget updatedComposite = (stCompositeWidget)updated;
	stCompositeWidget oldComposite = (stCompositeWidget)old;
	int isChanged = CORE_METHODS.setValues(widget, updated, old, args, numArgs);

	if (updated->core.x != old->core.x || updated->core.y != old->core.y || updated->core.width != old->core.width
	    || updated->core.height != old->core.height) {
		COMPOSITE_METHODS(composite).calcClipRegion(widget);
		COMPOSITE_METHODS(composite).calcOffset(widget);
		clipChildren(composite);
		checkChildrenVisible(composite);
		isChanged = 1;
	}
	if (updatedComposite->composite.eventPropagation != oldComposite->composite.eventPropagation) {
		composite->composite.eventPropagation = updatedComposite->composite.eventPropagation;
		isChanged = 1;
	}
	return isChanged;
}

static void childResized(stWidget widget, stWidget child)
{
	if (METHODS(child).checkVisible != NULL)
		METHODS(child).checkVisible(child);
}

static void childMoved(stWidget widget, stWidget child)
{
	if (METHODS(child).checkVisible != NULL)
		METHODS(child).checkVisible(child);
}

static void setMetaAlphaValue(stWidget widget, int alpha)
{
	stCompositeWidget composite = (stCompositeWidget)widget;
	stwWidgetElement *head, *element;

	CORE_METHODS.setMetaAlphaValue(widget, alpha);
	head = &composite->composite.children;
	element = head;
	if (composite->composite.numChildren == 0)
		return;
	while (element->next != head) {
		element = element->next;
		if (element->isWidget)
			METHODS(element->widget).setMetaAlphaValue(element->widget, alpha);
	}
}

static void resetMetaFader(stWidget widget, int mode)
{
	stCompositeWidget composite = (stCompositeWidget)widget;
	stwWidgetElement *head, *element;

	CORE_METHODS.resetMetaFader(widget, mode);
	head = &composite->composite.children;
	element = head;
	if (composite->composite.numChildren == 0)
		return;
	while (element->next != head) {
		element = element->next;
		if (element->isWidget)
			METHODS(element->widget).resetMetaFader(element->widget, mode);
	}
}

static void drawChildren(stCompositeWidget composite)
{
	stwWidgetElement *head, *element;

	stllDma__AddRefGifData(ST_FIELD_CLIP_PACKET(composite, composite->core.packetIndex ^ 1),
	    sizeof(stTclipPacket) / 16);
	head = &composite->composite.children;
	element = head;
	if (composite->composite.numChildren != 0) {
		while (element->next != head) {
			element = element->next;
			if (element->isWidget && element->widget->core.isVisible && element->widget->core.isShown) {
				stDraw(element->widget);
				if (stIsSubclass(element->widget, st_compositeClass)
				    || element->widget->core.widgetClass->core.clipsChildren
				    || element->widget->core.widgetClass->core.changesGsRegisters)
					stllDma__AddRefGifData(
					    ST_FIELD_CLIP_PACKET(composite, composite->core.packetIndex ^ 1),
					    sizeof(stTclipPacket) / 16);
			}
		}
	}
	stllDma__AddRefGifData(&composite->composite.noClipPacket[composite->core.packetIndex ^ 1],
	    sizeof(stTclipPacket) / 16);
}

static void checkChildrenVisible(stCompositeWidget composite)
{
	stwWidgetElement *head, *element;

	head = &composite->composite.children;
	element = head;
	if (composite->composite.numChildren == 0)
		return;
	while (element->next != head) {
		element = element->next;
		if (stIsSubclass(element->widget, st_compositeClass))
			checkChildrenVisible((stCompositeWidget)element->widget);
		_stCheckVisible(element->widget);
	}
}

static void initPackets(stCompositeWidget composite)
{
	initClipPacket(composite);
	initNoClipPacket(composite);
	composite->composite.clipPacket[1][0] = composite->composite.clipPacket[1][1] =
	    composite->composite.clipPacket[0][1] = composite->composite.clipPacket[0][0];
	composite->composite.noClipPacket[1] = composite->composite.noClipPacket[0];
}

static void initClipPacket(stCompositeWidget composite)
{
	stTclipPacket *packet = composite->composite.clipPacket[composite->core.packetIndex];

	stllGif__MakeGifPacketHeader_PACKED_AD(&packet->tag, 2);
	stllGs__RegisterAddrAndParameters(&packet->offset, stllGsXYOFFSET, stllGsEnd);
	stllGs__RegisterAddrAndParameters(&packet->scissor, stllGsSCISSOR, stllGsEnd);
	packet[1] = packet[0];
}

static void initNoClipPacket(stCompositeWidget composite)
{
	stTclipPacket *packet = composite->composite.noClipPacket;

	stllGif__MakeGifPacketHeader_PACKED_AD(&packet->tag, 2);
	stllGs__RegisterAddrAndParameters(&packet->offset, stllGsXYOFFSET, stllGsEnd);
	stllGs__RegisterAddrAndParameters(&packet->scissor, stllGsSCISSOR, stllGsEnd);
	packet->offset.d.OFX = ST_CENTER_OFFSET16(stllScreenWidth);
	packet->offset.d.OFY = ST_CENTER_OFFSET16(stllScreenHeight);
	packet->scissor.d.SCAX0 = 0;
	packet->scissor.d.SCAX1 = stllScreenWidth - 1;
	packet->scissor.d.SCAY0 = 0;
	packet->scissor.d.SCAY1 = stllScreenHeight - 1;
}

static void setPosition16(stWidget widget, int x16, int y16)
{
	CORE_METHODS.setPosition16(widget, x16, y16);
	COMPOSITE_METHODS(widget).calcClipRegion(widget);
	COMPOSITE_METHODS(widget).calcOffset(widget);
	clipChildren((stCompositeWidget)widget);
}

static void setSize16(stWidget widget, int width16, int height16)
{
	CORE_METHODS.setSize16(widget, width16, height16);
	COMPOSITE_METHODS(widget).calcClipRegion(widget);
	COMPOSITE_METHODS(widget).calcOffset(widget);
	clipChildren((stCompositeWidget)widget);
}

static void updateClipPacket(stCompositeWidget composite)
{
	updateOffset(composite);
	updateScissor(composite);
}

static void updateOffset(stCompositeWidget composite)
{
	stTclipPacket *packet = composite->composite.clipPacket[composite->core.packetIndex];

	packet[0].offset.d.OFX = ST_CENTER_OFFSET16(stllScreenWidth) - composite->composite.clip.offsetX;
	packet[0].offset.d.OFY = ST_CENTER_OFFSET16(stllScreenHeight) - composite->composite.clip.offsetY;
	packet[1].offset.d = packet[0].offset.d;
}

static void updateScissor(stCompositeWidget composite)
{
	stTclipPacket *packet = composite->composite.clipPacket[composite->core.packetIndex];
	stTclipPacket *otherField = packet + 1;

	if (composite->composite.isDrawable) {
		packet->scissor.d.SCAX0 = composite->composite.clip.x0 >> 4;
		packet->scissor.d.SCAX1 = (composite->composite.clip.x1 >> 4) - 1;
		packet->scissor.d.SCAY0 = (composite->composite.clip.y0 + 7) >> 4;
		packet->scissor.d.SCAY1 = ((composite->composite.clip.y1 + 15) >> 4) - 1;
	} else {
		packet->scissor.d.SCAX0 = 0;
		packet->scissor.d.SCAX1 = 0;
		packet->scissor.d.SCAY0 = 0;
		packet->scissor.d.SCAY1 = 0;
	}
	otherField->scissor.d = packet->scissor.d;
}

/* The origin of the children, which half line output moves in the other field. */
static inline int childrenOriginY16(int offsetY)
{
	int centerY = ST_CENTER_OFFSET16(stllScreenHeight);

	if (stllHalfOffset) {
		int halfLineY = centerY + 8;

		return halfLineY - offsetY;
	}
	return centerY - offsetY;
}

/* Adjusts the packets to the field of the frame, and moves the origin of the drawing layer to the widget. */
static void beginDraw(stCompositeWidget composite)
{
	stTclipPacket *packet = ST_FIELD_CLIP_PACKET(composite, composite->core.packetIndex);
	stTclipPacket *noClipPacket = &composite->composite.noClipPacket[composite->core.packetIndex];

	packet->offset.d.OFY = childrenOriginY16(composite->composite.clip.offsetY);
	noClipPacket->offset.d.OFY = packet->offset.d.OFY;
	composite->composite.savedXOffset16 = stllXOffset16;
	composite->composite.savedYOffset16 = stllYOffset16;
	setDrawingOffset16(packet->offset.d.OFX, packet->offset.d.OFY);
	packet->scissor.d.SCAY0 = (composite->composite.clip.y0 + (stllHalfOffset << 3)) >> 4;
	packet->scissor.d.SCAY1 = ((composite->composite.clip.y1 + (stllHalfOffset << 3) + 7) >> 4) - 1;
}

static void calcOffset(stWidget widget)
{
	stCompositeWidget composite = (stCompositeWidget)widget;

	composite->composite.clip.offsetX =
	    composite->composite.originX + composite->core.x + composite->core.borderWidth;
	composite->composite.clip.offsetY =
	    composite->composite.originY + composite->core.y + composite->core.borderWidth;
}

static void calcClipRegion(stWidget widget)
{
	stCompositeWidget composite = (stCompositeWidget)widget;

	composite->composite.clip.x0 = composite->composite.originX + composite->core.x + composite->core.borderWidth;
	composite->composite.clip.y0 = composite->composite.originY + composite->core.y + composite->core.borderWidth;
	composite->composite.clip.x1 =
	    composite->composite.originX + composite->core.x + composite->core.width + composite->core.borderWidth;
	composite->composite.clip.y1 =
	    composite->composite.originY + composite->core.y + composite->core.height + composite->core.borderWidth;
	_stBoxAndBox(composite->composite.clip.parentX0, composite->composite.clip.parentY0,
	    composite->composite.clip.parentX1, composite->composite.clip.parentY1, &composite->composite.clip.x0,
	    &composite->composite.clip.y0, &composite->composite.clip.x1, &composite->composite.clip.y1);
	if (composite->composite.clip.x1 <= composite->composite.clip.x0
	    || composite->composite.clip.y1 <= composite->composite.clip.y0)
		composite->composite.isDrawable = 0;
	else
		composite->composite.isDrawable = 1;
}

static void calcChildrenDrawableRect(stWidget widget, int *x, int *y, int *width, int *height)
{
	*x = widget->core.x + widget->core.borderWidth;
	*y = widget->core.y + widget->core.borderWidth;
	*width = widget->core.width;
	*height = widget->core.height;
}

static void setParentClipRegion(stWidget widget, int originX, int originY, stTclipRegion *parentClip)
{
	stCompositeWidget composite = (stCompositeWidget)widget;

	composite->composite.originX = originX;
	composite->composite.originY = originY;
	composite->composite.clip.parentX0 = parentClip->x0;
	composite->composite.clip.parentY0 = parentClip->y0;
	composite->composite.clip.parentX1 = parentClip->x1;
	composite->composite.clip.parentY1 = parentClip->y1;
	COMPOSITE_METHODS(composite).calcClipRegion(widget);
	COMPOSITE_METHODS(composite).calcOffset(widget);
	composite->core.updateCount = STLL_NUM_FRAME_BUFFERS;
	setChildrenClipRegion(composite);
}

static void clipChildren(stCompositeWidget composite)
{
	setChildrenClipRegion(composite);
}

static void setChildrenClipRegion(stCompositeWidget composite)
{
	stwWidgetElement *head, *element;

	head = &composite->composite.children;
	element = head;
	if (composite->composite.numChildren == 0)
		return;
	while (element->next != head) {
		element = element->next;
		if (stIsSubclass(element->widget, st_compositeClass)) {
			COMPOSITE_METHODS(composite).setChildClipRegion((stWidget)composite, element->widget);
		} else if (element->widget->core.widgetClass->core.clipsChildren
		    && METHODS(element->widget).setClipRegion != NULL) {
			METHODS(element->widget)
			    .setClipRegion(element->widget, composite->composite.clip.x0, composite->composite.clip.y0,
			        composite->composite.clip.x1, composite->composite.clip.y1);
		}
	}
}

static void setChildClipRegion(stWidget widget, stWidget child)
{
	stCompositeWidget composite = (stCompositeWidget)widget;

	COMPOSITE_METHODS(composite).setParentClipRegion(child,
	    composite->composite.originX + composite->core.x + composite->core.borderWidth,
	    composite->composite.originY + composite->core.y + composite->core.borderWidth, &composite->composite.clip);
}

static void addChild(stWidget widget, stWidget child)
{
	stCompositeWidget composite = (stCompositeWidget)widget;

	newChild(composite, child);
	if (stIsSubclass(child, st_compositeClass)) {
		COMPOSITE_METHODS(composite).setChildClipRegion(widget, child);
	} else if (child->core.widgetClass->core.clipsChildren && METHODS(child).setClipRegion != NULL) {
		METHODS(child).setClipRegion(child, composite->composite.clip.x0, composite->composite.clip.y0,
		    composite->composite.clip.x1, composite->composite.clip.y1);
	}
	_stCheckVisible(child);
	_stCalcSensitiveRegion(child);
	_stMakePseudoEvent(widget);
}

static void deleteChild(stWidget widget, stWidget child)
{
	COMPOSITE_METHODS(widget).removeChild(widget, child);
}

/* A new child is below the others. Returns 0 without memory. */
static int newChild(stCompositeWidget composite, stWidget child)
{
	if (child == NULL || stwWidgetElement__new(child, composite->composite.children.next) == NULL)
		return 0;
	composite->composite.numChildren++;
	return 1;
}

static void removeChild(stWidget widget, stWidget child)
{
	stCompositeWidget composite = (stCompositeWidget)widget;
	stwWidgetElement *head = &composite->composite.children;
	stwWidgetElement *element = head;

	if (composite->composite.focusedChild == child)
		composite->composite.focusedChild = NULL;
	while (element->next != head) {
		element = element->next;
		if (element->widget == child) {
			stwWidgetElement__delete(element);
			composite->composite.numChildren--;
			break;
		}
	}
}

/* Offers the event to the children, from the top one, then to the widget itself. */
static int eventProc(stWidget widget, stTevent *event, int offsetX16, int offsetY16)
{
	stCompositeWidget composite = (stCompositeWidget)widget;
	int isMouseEvent = stwEvent__IsThisMouseEvent(event);
	int isThereGrabber = _stIsThereGrabber(widget);
	stwWidgetElement *element;
	int isInside, hasLeft;

	offsetX16 += composite->core.x + composite->core.borderWidth;
	offsetY16 += composite->core.y + composite->core.borderWidth;
	for (element = getPreviousChild(composite, NULL); element != NULL;
	    element = getPreviousChild(composite, element)) {
		if (!element->widget->core.isShown || !element->widget->core.sensitive)
			continue;
		if (!wantsEvent(event, element->widget->core.eventMask))
			continue;
		if (!element->widget->core.isVisible || element->widget->core.isDestroying)
			continue;
		if (stIsSubclass(element->widget, st_compositeClass)) {
			if (handleCompositeEvent(composite, event, offsetX16, offsetY16, element->widget,
			        isThereGrabber)) {
				if (composite->composite.focusedChild != element->widget) {
					focusOut(&composite->composite.focusedChild);
					stApplicationShell__FocusIn(stGetAncestor(widget), element->widget);
					composite->composite.focusedChild = element->widget;
				}
				return 1;
			}
		} else if (isMouseEvent) {
			if (handleMouseEvent(composite, event, offsetX16, offsetY16, element->widget, isThereGrabber,
			        &isInside, &hasLeft)) {
				if (isInside && composite->composite.focusedChild != element->widget) {
					focusOut(&composite->composite.focusedChild);
					stApplicationShell__FocusIn(stGetAncestor(widget), element->widget);
					composite->composite.focusedChild = element->widget;
				}
				return 1;
			}
		} else {
			if (handleKeyboardEvent(composite, event, offsetX16, offsetY16, element->widget))
				return 1;
		}
	}

	focusOut(&composite->composite.focusedChild);
	if (composite->composite.eventPropagation)
		return 0;
	CORE_METHODS.eventProc(widget, event, offsetX16, offsetY16);
	_stCore__SetMouseCursorType(widget);
	__ST_DEBUG_pInstanceName = composite->core.instanceName;
	__ST_DEBUG_pClassName = composite->core.widgetClass->core.className;
	__ST_DEBUG_EventX = (event->x - offsetX16) >> 4;
	__ST_DEBUG_EventY = (event->y - offsetY16) >> 4;
	__ST_DEBUG_Number = 0;
	__ST_DEBUG_EventTypeName = stEventTypeName[event->type];
	return !isThereGrabber;
}

static int wantsEvent(stTevent *event, unsigned long long mask)
{
	int type;

	if (((mask ^ ST_EVENT_MASK_ALL) & ST_EVENT_MASK_ALL) == 0)
		return 1;
	type = event->type;
	if (type == stEventNone)
		return 0;
	return mask & ST_EVENT_MASK(type);
}

static int handleCompositeEvent(stCompositeWidget composite, stTevent *event, int offsetX16, int offsetY16,
    stWidget child, int isThereGrabber)
{
	int isInside = METHODS(child).isInside(child, offsetX16, offsetY16, event->x, event->y);

	if (!stwEvent__IsThisMouseEvent(event) || isThereGrabber || isInside)
		return METHODS(child).eventProc(child, event, offsetX16, offsetY16);
	return 0;
}

/* Takes the focus away from a child, and from what has it inside the child. */
static void focusOut(stWidget *focusedChild)
{
	stwWidgetElement *element;

	if (*focusedChild == NULL)
		return;
	if (stIsSubclass(*focusedChild, st_compositeClass)) {
		element = NULL;
		while ((element = getPreviousChild((stCompositeWidget)*focusedChild, element)) != NULL) {
			if (element->widget == ((stCompositeWidget)*focusedChild)->composite.focusedChild) {
				focusOut(&((stCompositeWidget)*focusedChild)->composite.focusedChild);
				break;
			}
		}
	}
	stApplicationShell__FocusOut(stGetAncestor(*focusedChild), *focusedChild);
	*focusedChild = NULL;
}

/* An event of the mouse goes to a child when the pointer is on it, or when it is the grabber. */
static int handleMouseEvent(stCompositeWidget composite, stTevent *event, int offsetX16, int offsetY16, stWidget child,
    int isThereGrabber, int *isInside, int *hasLeft)
{
	int canHandle = 0;
	int isGrabber = 0;
	int inside;

	*hasLeft = 0;
	inside = *isInside = METHODS(child).isInside(child, offsetX16, offsetY16, event->x, event->y);
	if (isThereGrabber) {
		if (_stIsThisGrabber(child)) {
			canHandle = 1;
			isGrabber = 1;
		}
	} else {
		canHandle = 1;
	}
	if (!canHandle)
		return 0;
	if (!isGrabber && !inside)
		return 0;

	switch (event->type) {
	case stEventMouseButton1Press:
	case stEventMouseButton2Press:
	case stEventMouseButton3Press:
		if (!_stGrab(child))
			return 0;
		_stCore__SetMouseCursorType(child);
		break;
	case stEventMouseButton1Release:
	case stEventMouseButton2Release:
	case stEventMouseButton3Release:
		if (!_stUnGrab(child))
			return 1;
		_stMakePseudoEvent((stWidget)composite);
		if (!inside) {
			*hasLeft = 1;
			if (isGrabber) {
				stApplicationShell__FocusOut(stGetAncestor((stWidget)composite),
				    composite->composite.focusedChild);
				composite->composite.focusedChild = NULL;
			}
		}
		break;
	case stEventMouseMotion:
	case stEventMouseButton1Motion:
	case stEventMouseButton2Motion:
	case stEventMouseButton3Motion:
		if (inside)
			_stCore__SetMouseCursorType(child);
		else if (isGrabber)
			_stCore__SetMouseCursorType(child);
		break;
	}
	return METHODS(child).eventProc(child, event, offsetX16, offsetY16);
}

static int handleKeyboardEvent(stCompositeWidget composite, stTevent *event, int offsetX16, int offsetY16,
    stWidget child)
{
	if (!child->core.hasFocus)
		return 0;
	return METHODS(child).eventProc(child, event, offsetX16, offsetY16);
}

/* The child below element, the top one for NULL; NULL after the last one. */
static stwWidgetElement *getPreviousChild(stCompositeWidget composite, stwWidgetElement *element)
{
	if (element == NULL) {
		element = composite->composite.children.prev;
		do {
			if (element->isWidget)
				return element;
			element = element->prev;
		} while (element != &composite->composite.children);
		return NULL;
	}
	element = element->prev;
	while (element != NULL) {
		if (element == &composite->composite.children)
			return NULL;
		if (element->isWidget)
			return element;
		element = element->prev;
	}
	return NULL;
}

/* The children on the screen; the composite itself counts as visible. */
static int checkVisible(stWidget widget)
{
	CORE_METHODS.checkVisible(widget);
	checkChildrenVisible((stCompositeWidget)widget);
	widget->core.isVisible = 1;
	return 1;
}

static void dumpResources(stWidget widget, stWidgetClass widgetClass)
{
	stwWidgetElement *head = &((stCompositeWidget)widget)->composite.children;
	stwWidgetElement *element;

	CORE_METHODS.dumpResources(widget, widgetClass);
	_stFPrintf("#### CHILDREN ####\n");
	element = head;
	while (element->next != head) {
		element = element->next;
		stDumpResources(element->widget);
	}
}
