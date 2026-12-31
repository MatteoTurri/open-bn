/*
 * The private side of ST: the records of the classes and of the widgets, for the files that implement them.
 * A class record is made of the parts of its superclasses, in order, and of its own; so is a widget record.
 */

#ifndef STP_H
#define STP_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "programs/bn_asap/fw/fw.h"
#include "std.h"
#include "stll.h"
#include "stw.h"
#include "stwInterpolation.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Class records
 */

/* A method that the class takes from its superclass. */
#define stInherit ((void *)_stInherit)

/* The last entry of the methods of a part, which _stInitVirtualFunction checks. */
#define ST_END_OF_METHODS ((void *)-1)

/* The number of entries of a part of a class record, the end included. */
#define ST_NUM_METHODS(part) (sizeof(part) / sizeof(void *))
#define ST_NUM_EMPTY_METHODS 1 /* for a stTemptyClassPart */

typedef void (*stTclassProc)(stWidgetClass widgetClass);
typedef void (*stTwidgetProc)(stWidget widget);
typedef void (*stTsetPairProc)(stWidget widget, int a, int b);
typedef void (*stTgetPairProc)(stWidget widget, int *a, int *b);
typedef void (*stTchildProc)(stWidget widget, stWidget child);
typedef void (*stTinitProc)(stWidget widget, stWidget parent, stTarg *args, int numArgs);

/* The methods that every widget has; NULL where nothing is to be done. */
typedef struct {
	/* 0x74 */ stTwidgetProc draw;
	/* 0x78 */ stTwidgetProc noDraw; /* in place of draw when nothing is to be seen */
	/* 0x7C */ stTwidgetProc noDrawParts;
	/* 0x80 */ stTwidgetProc updatePacket; /* rebuilds the packet of this frame after a change */
	/* 0x84 */ stTsetPairProc setPosition16;
	/* 0x88 */ stTgetPairProc getPosition16;
	/* 0x8C */ stTsetPairProc setSize16;
	/* 0x90 */ stTgetPairProc getSize16;
	/* 0x94 */ stTsetPairProc setOffset16;
	/* 0x98 */ stTgetPairProc getOffset16;
	/* 0x9C */ stTgetPairProc getAbsolutePosition16;
	/* 0xA0 */ stTgetPairProc getOuterSize16;
	/* 0xA4 */ void (*setBorderWidth16)(stWidget widget, int width16);
	/* 0xA8 */ void (*getBorderWidth16)(stWidget widget, int *width16);
	/* 0xAC */ void (*setBackgroundColor)(stWidget widget, stTcolor4 *color);
	/* 0xB0 */ void (*getBackgroundColor)(stWidget widget, stTcolor4 *color);
	/* 0xB4 */ void (*setBorderColor)(stWidget widget, stTcolor1 *color);
	/* 0xB8 */ void (*getBorderColor)(stWidget widget, stTcolor1 *color);
	/* 0xBC */ int (*eventProc)(stWidget widget, stTevent *event, int offsetX16, int offsetY16);
	/* 0xC0 */ stTchildProc addChild;
	/* 0xC4 */ stTchildProc deleteChild;
	/* 0xC8 */ int (*setValues)(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs);
	/* 0xCC */ int (*getValues)(stWidget widget, stTarg *args, int numArgs);
	/* 0xD0 */ stTchildProc childResized;
	/* 0xD4 */ stTchildProc childMoved;
	/* 0xD8 */ int (*isInside)(stWidget widget, int offsetX16, int offsetY16, int x16, int y16);
	/* 0xDC */ int (*checkVisible)(stWidget widget);
	/* 0xE0 */ stTwidgetProc calcSensitiveRegion;
	/* 0xE4 */ stTwidgetProc reserved_E4; /* unused, but part of the layout */
	/* 0xE8 */ void (*dumpResources)(stWidget widget, stWidgetClass widgetClass);
	/* 0xEC */ void (*setClipRegion)(stWidget widget, int x0, int y0, int x1, int y1);
	/* 0xF0 */ stTwidgetProc reserved_F0; /* unused, but part of the layout */
	/* 0xF4 */ void (*setFocus)(stWidget widget, int hasFocus);
	/* 0xF8 */ stTwidgetProc grab;
	/* 0xFC */ stTwidgetProc unGrab;
	/* 0x100 */ void (*setMetaAlphaValue)(stWidget widget, int alpha);
	/* 0x104 */ void (*getMetaAlphaValue)(stWidget widget, int *alpha);
	/* 0x108 */ void (*resetMetaFader)(stWidget widget, int mode);
	/* 0x10C */ stTwidgetProc stepMetaFader;
	/* 0x110 */ stTwidgetProc startConvenienceAnimation;
	/* 0x114 */ stTwidgetProc stopConvenienceAnimation;
	/* 0x118 */ stTwidgetProc stepConvenienceAnimation;
	/* 0x11C */ void *end;
} stTcoreMethods; /* size = 0xAC */

typedef struct {
	/* 0x00 */ stWidgetClass superclass;
	/* 0x04 */ char className[64];
	/* 0x44 */ u_int widgetSize;
	/* 0x48 */ void (*classInitialize)(void);
	/* 0x4C */ stTclassProc classPartInitialize; /* called for the subclasses too */
	/* 0x50 */ int classInited;
	/* 0x54 */ stTinitProc preInitialize;  /* before the resources are set; superclass first, like the next two */
	/* 0x58 */ stTinitProc postInitialize; /* when the widget is ready and in the tree */
	/* 0x5C */ stTinitProc initialize;
	/* 0x60 */ void (*destroy)(stWidget widget, stWidget topLevelShell); /* this class first */
	/* 0x64 */ stwResource *resources;
	/* 0x68 */ int numResources;
	/* 0x6C */ int clipsChildren; /* the widget draws other widgets, setClipRegion tells it the visible part */
	/* 0x70 */ int changesGsRegisters; /* the offset and the scissor of the parent are to be set again after it */
	/* 0x74 */ stTcoreMethods methods;
} stTcoreClassPart; /* size = 0x120 */

/* The visible part of a composite widget, relative to the screen; all in 1/16 pixel. */
typedef struct {
	/* 0x00 */ int parentX0; /* what the parent leaves to the widget */
	/* 0x04 */ int parentY0;
	/* 0x08 */ int parentX1;
	/* 0x0C */ int parentY1;
	/* 0x10 */ int offsetX; /* where the origin of the children is */
	/* 0x14 */ int offsetY;
	/* 0x18 */ int x0; /* what the widget leaves to its children */
	/* 0x1C */ int y0;
	/* 0x20 */ int x1;
	/* 0x24 */ int y1;
} stTclipRegion; /* size = 0x28 */

typedef struct {
	/* 0x120 */ stTchildProc removeChild;
	/* 0x124 */ void (*setParentClipRegion)(stWidget widget, int originX, int originY, stTclipRegion *parentClip);
	/* 0x128 */ stTchildProc setChildClipRegion;
	/* 0x12C */ stTwidgetProc calcOffset;
	/* 0x130 */ stTwidgetProc calcClipRegion;
	/* 0x134 */ void (*calcChildrenDrawableRect)(stWidget widget, int *x, int *y, int *width, int *height);
	/* 0x138 */ void *end;
} stTcompositeClassPart; /* size = 0x1C */

/* A part without methods of its own. */
typedef struct {
	/* 0x00 */ void *end;
	/* 0x04 */ int pad_04; /* unused, but part of the layout */
} stTemptyClassPart; /* size = 0x8 */

typedef struct {
	/* 0x144 */ void (*inputMouse)(stWidget widget, stTmouseInput *input);
	/* 0x148 */ void (*changeMouseCursor)(stWidget widget, int type);
	/* 0x14C */ void *end;
} stTapplicationShellClassPart; /* size = 0xC */

typedef struct _stClassRec {
	/* 0x000 */ stTcoreClassPart core;
} stTcoreClassRec; /* size = 0x120 */

typedef struct {
	/* 0x000 */ stTcoreClassPart core;
	/* 0x120 */ stTcompositeClassPart composite;
} stTcompositeClassRec; /* size = 0x13C */

typedef struct {
	/* 0x000 */ stTcoreClassPart core;
	/* 0x120 */ stTcompositeClassPart composite;
	/* 0x13C */ stTemptyClassPart shell;
} stTshellClassRec; /* size = 0x144 */

typedef struct {
	/* 0x000 */ stTcoreClassPart core;
	/* 0x120 */ stTcompositeClassPart composite;
	/* 0x13C */ stTemptyClassPart shell;
	/* 0x144 */ stTapplicationShellClassPart applicationShell;
} stTapplicationShellClassRec; /* size = 0x150 */

typedef struct {
	/* 0x000 */ stTcoreClassPart core;
	/* 0x120 */ stTcompositeClassPart composite;
	/* 0x13C */ stTemptyClassPart manager;
} stTmanagerClassRec; /* size = 0x144 */

typedef struct {
	/* 0x000 */ stTcoreClassPart core;
	/* 0x120 */ stTemptyClassPart primitive;
} stTprimitiveClassRec; /* size = 0x128 */

typedef struct {
	/* 0x000 */ stTcoreClassPart core;
	/* 0x120 */ stTemptyClassPart primitive;
	/* 0x128 */ stTemptyClassPart decoration;
} stTdecorationClassRec; /* size = 0x130 */

extern stTcoreClassRec st_coreClassRec;
extern stWidgetClass st_coreClass;
extern stTcompositeClassRec st_compositeClassRec;
extern stWidgetClass st_compositeClass;
extern stTshellClassRec st_shellClassRec;
extern stWidgetClass st_shellClass;
extern stTapplicationShellClassRec st_applicationShellClassRec;
extern stWidgetClass st_applicationShellClass;
extern stTmanagerClassRec st_managerClassRec;
extern stWidgetClass st_managerClass;
extern stTprimitiveClassRec st_primitiveClassRec;
extern stWidgetClass st_primitiveClass;
extern stTdecorationClassRec st_decorationClassRec;
extern stWidgetClass st_decorationClass;

/*
 * Widget records
 */

/* The vertices of a frame around a rectangle, drawn as a triangle strip. */
#define ST_NUM_FRAME_VERTICES 10

/* The border: a frame around the widget. */
typedef struct {
	/* 0x000 */ stllGifTag tag;
	/* 0x010 */ stllAD_TEST test;
	/* 0x020 */ stllAD_CLAMP clamp;
	/* 0x030 */ stllAD_ALPHA alpha;
	/* 0x040 */ stllAD_PABE pabe;
	/* 0x050 */ stllAD_PRIM prim;
	/* 0x060 */ stllAD_RGBAQ color;
	/* 0x070 */ stllAD_XYZ vertex[ST_NUM_FRAME_VERTICES];
} stTborderPacket; /* size = 0x110 */

typedef struct {
	/* 0x000 */ stllGifTag tag;
	/* 0x010 */ stllAD_TEST test;
	/* 0x020 */ stllAD_ALPHA alpha;
	/* 0x030 */ stllAD_PABE pabe;
	/* 0x040 */ stllAD_PRIM prim;
	/* 0x050 */ stllVertex corner[4]; /* top left, top right, bottom left, bottom right */
} stTbackgroundPacket; /* size = 0x0D0 */

/* The packet that draws a widget. */
typedef struct {
	/* 0x000 */ stTborderPacket border;
	/* 0x110 */ stTbackgroundPacket background;
} stTcorePacket; /* size = 0x1E0 */

typedef struct {
	/* 0x000 */ stWidget helpLabel; /* a part, NULL without help message */
	/* 0x004 */ int pad_04; /* unused, but part of the layout */
	/* 0x008 */ int haveHelpMessage;
	/* 0x00C */ char helpMessage[64]; /* unused, but part of the layout */
	/* 0x04C */ stWidgetClass widgetClass;
	/* 0x050 */ stWidget parent;
	/* 0x054 */ stWidget ancestor; /* the widget at the root of the tree, once it has been looked for */
	/* 0x058 */ char instanceName[64];
	/* 0x098 */ int updateCount; /* packets still to be rebuilt after a change */
	/* 0x09C */ int hasFocus;
	/* 0x0A0 */ int hadFocus; /* hasFocus of the last frame drawn */
	/* 0x0A4 */ int isShown;
	/* 0x0A8 */ int isVisible; /* some of it is in the visible part of all its parents */
	/* 0x0AC */ int isDestroying; /* in the delete list */
	/* 0x0B0 */ int destroyPhase; /* a widget is freed the second time its shell finds it in the list */
	/* 0x0B4 */ int destroyFailed; /* not in an application shell: freed the second time it is drawn */
	/* 0x0B8 */ int sensitiveX0; /* the region that gets the events of the mouse */
	/* 0x0BC */ int sensitiveY0;
	/* 0x0C0 */ int sensitiveX1;
	/* 0x0C4 */ int sensitiveY1;
	/* 0x0C8 */ stTtimeOutID repeatTimer;
	/* 0x0D0 */ stTcorePacket packet[STLL_NUM_FRAME_BUFFERS] __attribute__((aligned(16)));
	/* 0x490 */ int mouseCursorType; /* stdCursor*, the shape over the widget */
	/* 0x494 */ int drawY; /* y and height of what is drawn */
	/* 0x498 */ int drawHeight;
	/* 0x49C */ int offsetX; /* from the coordinates of the widget to the ones of the GS */
	/* 0x4A0 */ int offsetY;
	/* 0x4A4 */ int screenWidth; /* pixels */
	/* 0x4A8 */ int screenHeight;
	/* 0x4AC */ int packetIndex;
	/* 0x4B0 */ int lastEventType;
	/* 0x4B4 */ int pointerX; /* relative to the widget */
	/* 0x4B8 */ int pointerY;
	/* 0x4BC */ int buttonX; /* of the last motion or press of a button */
	/* 0x4C0 */ int buttonY;
	/* 0x4C4 */ int metaFaderMode; /* stMetaFader* */
	/* 0x4C8 */ int metaFaderFrom;
	/* 0x4CC */ int metaFaderTo;
	/* 0x4D0 */ int metaFaderHide; /* the widget is hidden when the fade ends */
	/* 0x4D4 */ int reserved_4D4; /* unused, but part of the layout */
	/* 0x4D8 */ stwInterpolation metaFader;
	/* 0x4F8 */ int convenienceAnimation;
	/* 0x4FC */ int isConvenienceAnimating;
	/* 0x500 */ stwInterpolation convenienceAnimator;
	/* 0x520 */ stTtimeOutID multiClickTimer;
	/* 0x524 */ int multiClickCount;
	/* 0x528 */ int debug;

	/* The lists of callbacks. */
	/* 0x52C */ stwCallbackList *createCallback;
	/* 0x530 */ stwCallbackList *destroyCallback;
	/* 0x534 */ stwCallbackList *drawCallback;
	/* 0x538 */ stwCallbackList *noDrawCallback;
	/* 0x53C */ stwCallbackList *focusInCallback;
	/* 0x540 */ stwCallbackList *focusOutCallback;
	/* 0x544 */ stwCallbackList *grabCallback;
	/* 0x548 */ stwCallbackList *unGrabCallback;
	/* 0x54C */ stwCallbackList *mouseButtonPressCallback;
	/* 0x550 */ stwCallbackList *mouseButtonReleaseCallback;
	/* 0x554 */ stwCallbackList *mouseWheelRotateCallback;
	/* 0x558 */ stwCallbackList *mousePointerMotionCallback;
	/* 0x55C */ stwCallbackList *mouseButtonMotionCallback;
	/* 0x560 */ stwCallbackList *selectCallback;

	/* 0x564 */ int x;
	/* 0x568 */ int y;
	/* 0x56C */ u_int z;
	/* 0x570 */ int width; /* without the border */
	/* 0x574 */ int height;
	/* 0x578 */ int hasBackground;
	/* 0x580 */ stTcolor4 backgroundColor;
	/* 0x590 */ stTcolor1 borderColor;
	/* 0x594 */ int borderWidth;
	/* 0x598 */ void *backgroundTexture_p;
	/* 0x59C */ int backgroundSemiTrans;
	/* 0x5A0 */ int numUserDataList;
	/* 0x5A4 */ void *userDataList;
	/* 0x5A8 */ stTuserDrawProc userDrawProc;
	/* 0x5B0 */ unsigned long long timeOut;
	/* 0x5B8 */ int sensitive;
	/* 0x5BC */ int sticky; /* always visible, gets the events wherever the mouse is */
	/* 0x5C0 */ u_int initialDelay; /* frames before the callback of a button that is held down is repeated */
	/* 0x5C4 */ u_int repeatDelay;
	/* 0x5C8 */ u_int multiClickDelay;
	/* 0x5CC */ u_int multiClickMaximumCount;
	/* 0x5D0 */ unsigned long long eventMask; /* ST_EVENT_MASK */
	/* 0x5D8 */ int metaAlphaValue; /* 0 to ST_META_ALPHA_MAX, applied to the alpha of all the colors */
} stTcorePart; /* size = 0x5E0 */

#define ST_NUM_CORE_CALLBACKS 14 /* from createCallback on */
#define ST_META_ALPHA_MAX 255    /* leaves the alpha as it is */

/* The packet that sets the origin and the clipping of the children of a composite widget. */
typedef struct {
	/* 0x00 */ stllGifTag tag;
	/* 0x10 */ stllAD_XYOFFSET offset;
	/* 0x20 */ stllAD_SCISSOR scissor;
} stTclipPacket; /* size = 0x30 */

typedef struct {
	/* 0x5E0 */ stwCallbackList *drawChildrenCallback;
	/* 0x5F0 */ stTclipPacket clipPacket[STLL_NUM_FRAME_BUFFERS][2] __attribute__((aligned(16))); /* [][field] */
	/* 0x6B0 */ stTclipPacket noClipPacket[STLL_NUM_FRAME_BUFFERS]; /* back to the whole screen */
	/* 0x710 */ int originX; /* of the parent */
	/* 0x714 */ int originY;
	/* 0x718 */ stTclipRegion clip;
	/* 0x740 */ stwWidgetElement children; /* head of the list */
	/* 0x754 */ int numChildren;
	/* 0x758 */ int isDrawable; /* the clip region is not empty */
	/* 0x75C */ int savedXOffset16;
	/* 0x760 */ int savedYOffset16;
	/* 0x764 */ stWidget focusedChild;
	/* 0x768 */ int drawBackgroundAndBorder;
	/* 0x76C */ int eventPropagation; /* what no child takes goes to the widgets below */
} stTcompositePart; /* size = 0x190 */

typedef struct {
	/* 0x770 */ int pad_770[8]; /* unused, but part of the layout */
	/* 0x790 */ int dummy; /* stNdummy; never used */
	/* 0x794 */ int pad_794[3]; /* unused, but part of the layout */
} stTshellPart; /* size = 0x30 */

/* An element of the delete list of an application shell: a ring whose head is in the shell. */
typedef struct _stTdestroyElement stTdestroyElement;

struct _stTdestroyElement {
	/* 0x00 */ stTdestroyElement *next;
	/* 0x04 */ stTdestroyElement *prev;
	/* 0x08 */ stWidget widget; /* NULL in the head */
}; /* size = 0xC */

/* The packet that sets the dithering. */
typedef struct {
	/* 0x00 */ stllGifTag tag;
	/* 0x10 */ stllAD_DTHE dthe;
	/* 0x20 */ STLL_AD(unsigned long long) dimx;
} stTditherPacket; /* size = 0x30 */

typedef struct {
	/* 0x7A0 */ stTditherPacket ditherPacket[STLL_NUM_FRAME_BUFFERS] __attribute__((aligned(16)));
	/* 0x800 */ int enableDitherControl;
	/* 0x808 */ unsigned long long ditherMatrix; /* a DIMX register */
	/* 0x810 */ int ditherChanged;
	/* 0x814 */ int ditherUpdateCount;
	/* 0x818 */ int mouseX;
	/* 0x81C */ int mouseY;
	/* 0x820 */ int mouseButtons; /* the state the events have been made for */
	/* 0x824 */ int mouseWheel;
	/* 0x828 */ stWidget grabber;
	/* 0x82C */ stwCallbackList *changeMouseCursorCallback;
	/* 0x830 */ stwCallbackList *drawMouseCursorCallback;
	/* 0x834 */ int enableDebugInformationWindow;
	/* 0x838 */ stTdestroyElement destroyList;
	/* 0x844 */ stTmouseInput input; /* collected since the last frame */
	/* 0x858 */ stwEvent event;
	/* 0x1840 */ stWidget debugInformationWindow;
} stTapplicationShellPart; /* size = 0x10B0 */

typedef struct {
	/* 0x770 */ stwCallbackList *unusedCallback; /* no resource sets it */
	/* 0x774 */ int radioButtonOperation; /* at most one of the toggle buttons in the widget is on */
	/* 0x778 */ int marginWidth;
	/* 0x77C */ int marginHeight;
	/* 0x780 */ int marginLeft;
	/* 0x784 */ int marginRight;
	/* 0x788 */ int marginTop;
	/* 0x78C */ int marginBottom;
} stTmanagerPart; /* size = 0x20 */

/* The packet that draws the frame of a widget that has the focus. */
typedef struct {
	/* 0x000 */ stllGifTag tag;
	/* 0x010 */ stllAD_TEST test;
	/* 0x020 */ stllAD_CLAMP clamp;
	/* 0x030 */ stllAD_ALPHA alpha;
	/* 0x040 */ stllAD_PABE pabe;
	/* 0x050 */ stllAD_PRIM prim;
	/* 0x060 */ stllAD_RGBAQ color;
	/* 0x070 */ stllAD_XYZ vertex[ST_NUM_FRAME_VERTICES];
} stThighlightPacket; /* size = 0x110 */

typedef struct {
	/* 0x5E0 */ stThighlightPacket packet[STLL_NUM_FRAME_BUFFERS] __attribute__((aligned(16)));
	/* 0x800 */ stwInterpolation focusAnimator;
	/* 0x820 */ int isFocusAnimating;
	/* 0x830 */ stTcolor1 drawColor; /* the highlight now */
	/* 0x840 */ stTcolor1 noFocusColor; /* highlightColor, transparent */
	/* 0x850 */ stTcolor1 highlightColor; /* with the focus */
	/* 0x854 */ int highlightThickness;
	/* 0x858 */ int highlightOnEnter;
	/* 0x860 */ stTcolor1 foregroundColor;
	/* 0x864 */ int shadowThickness;
	/* 0x870 */ stTcolor1 shadowColor;
	/* 0x874 */ int topShadowValue;
	/* 0x878 */ int bottomShadowValue;
	/* 0x87C */ int shadowShadeType;
	/* 0x880 */ void *userData;
	/* 0x884 */ u_int focusAnimationStep;
} stTprimitivePart; /* size = 0x2B0 */

typedef struct {
	/* 0x890 */ int pad_890[4]; /* unused, but part of the layout */
} stTdecorationPart; /* size = 0x10 */

typedef struct _stWidgetRec {
	/* 0x000 */ stTcorePart core;
} stTcoreRec; /* size = 0x5E0 */

typedef struct {
	/* 0x000 */ stTcorePart core;
	/* 0x5E0 */ stTcompositePart composite;
} stTcompositeRec, *stCompositeWidget; /* size = 0x770 */

typedef struct {
	/* 0x000 */ stTcorePart core;
	/* 0x5E0 */ stTcompositePart composite;
	/* 0x770 */ stTshellPart shell;
} stTshellRec, *stShellWidget; /* size = 0x7A0 */

typedef struct {
	/* 0x0000 */ stTcorePart core;
	/* 0x05E0 */ stTcompositePart composite;
	/* 0x0770 */ stTshellPart shell;
	/* 0x07A0 */ stTapplicationShellPart applicationShell;
} stTapplicationShellRec, *stApplicationShellWidget; /* size = 0x1850 */

typedef struct {
	/* 0x000 */ stTcorePart core;
	/* 0x5E0 */ stTcompositePart composite;
	/* 0x770 */ stTmanagerPart manager;
} stTmanagerRec, *stManagerWidget; /* size = 0x790 */

typedef struct {
	/* 0x000 */ stTcorePart core;
	/* 0x5E0 */ stTprimitivePart primitive;
} stTprimitiveRec, *stPrimitiveWidget; /* size = 0x890 */

typedef struct {
	/* 0x000 */ stTcorePart core;
	/* 0x5E0 */ stTprimitivePart primitive;
	/* 0x890 */ stTdecorationPart decoration;
} stTdecorationRec, *stDecorationWidget; /* size = 0x8A0 */

/* The methods of a class, for the subclasses that call them from their own. */
#define CORE_METHODS st_coreClassRec.core.methods
#define COMPOSITE_CORE_METHODS st_compositeClassRec.core.methods
#define SHELL_METHODS st_shellClassRec.core.methods
#define MANAGER_METHODS st_managerClassRec.core.methods
#define PRIMITIVE_METHODS st_primitiveClassRec.core.methods
#define DECORATION_METHODS st_decorationClassRec.core.methods

/* The methods of the class of a widget: the ones of every widget, and the ones of the parts that add some. */
#define METHODS(widget) ((widget)->core.widgetClass->core.methods)
#define COMPOSITE_METHODS(widget) (((stTcompositeClassRec *)(widget)->core.widgetClass)->composite)
#define APPLICATION_SHELL_METHODS(shell) \
	(((stTapplicationShellClassRec *)(shell)->core.widgetClass)->applicationShell)

/*
 * Functions
 */

/* st.c */
void _stInherit(void);
void _stInitVirtualFunction(stWidgetClass widgetClass, void **methods, int num);
stWidget _stCreateWidget(stWidgetClass widgetClass, stWidget parent, const char *name, stTarg *args, int numArgs);
void stDestroyWidget_forParts(stWidget part, stWidget topLevelShell);
void _stScreenToWidget16(stWidget widget, int x16, int y16, int *widgetX16, int *widgetY16);
void _stDestroyWidget(stWidget widget, stWidget topLevelShell);
void __stGrab(stWidget widget);
void __stUnGrab(stWidget widget);
void _stStoreResource(stWidgetClass widgetClass, stWidget widget, stTarg *args, int numArgs);
int _stIsEqual_Color1(stTcolor1 *a, stTcolor1 *b);
int _stIsEqual_Color2(void *a, void *b);
int _stIsEqual_Color4(stTcolor4 *a, stTcolor4 *b);

void _stBoxAndBox(int x0, int y0, int x1, int y1, int *x2, int *y2, int *x3, int *y3);

void _stColorInterP4(int width, int height, stTcolor4 *color, int x, int y, stTcolor *out);
void _stColorInterP4_GsRgbaq(int width, int height, stTcolor4 *color, int x, int y, stTcolor *out);
void _stColorInterP4_GsRgbaq_WithMetaAlpha(int width, int height, stTcolor4 *color, int metaAlpha, int x, int y,
    ps2_gsreg_rgbaq *out);
void _stColorInterP4_GsRgb(int width, int height, stTcolor4 *color, int x, int y, ps2_gsreg_rgbaq *out);

int _stSjisToCharNumber(int sjis, int *font);

int _stFPrintf(const char *format, ...);

/* stCore.c */
void _stCore__SetMouseCursorType(stWidget widget);
void _stCore__SetMouseCursorType_forParts(stWidget part, stWidget owner);

float _stGetTableSin(int angle);
float _stGetTableCos(int angle);
void _stChildResized(stWidget widget, stWidget child);
void _stChildMoved(stWidget widget, stWidget child);
void _stSetFocus(stWidget widget, int hasFocus);
void _stCalcSensitiveRegion(stWidget widget);
void _stCheckVisible(stWidget widget);

int _stEventProc_forParts(stWidget owner, stTevent *event, int offsetX16, int offsetY16, stWidget part);

/* stApplicationShell.c */
void stApplicationShell__AddDestroy(stWidget shell, stWidget widget);
void stApplicationShell__MoveFocus(stWidget shell, stWidget from, stWidget to);
void stApplicationShell__FocusOut(stWidget shell, stWidget widget);
void stApplicationShell__FocusIn(stWidget shell, stWidget widget);

/* The value of the GS offset that puts FW_GS_ORIGIN, the origin of the primitives, at the center of the screen. */
#define ST_CENTER_OFFSET16(screenSize) ((FW_GS_ORIGIN - ((screenSize) >> 1)) << 4)

/* The clip packet of a composite widget for the field being drawn. */
#define ST_FIELD_CLIP_PACKET(widget, index) (&(widget)->composite.clipPacket[index][stllOddEven ? 0 : 1])

/* Moves the origin of the drawing layer. */
static inline void setDrawingOffset16(u_short x16, int y16)
{
	stllXOffset16 = x16;
	stllYOffset16 = y16;
}

/* stComposite.c */
void stComposite__SendToTop(stWidget composite, stWidget child);
void stComposite__SendToBottom(stWidget composite, stWidget child);
void stComposite__SendToFront(stWidget composite, stWidget child, stWidget sibling);
void stComposite__SendToBack(stWidget composite, stWidget child, stWidget sibling);
void stComposite__CalcChildrenDrawableRect(stWidget composite, int *x, int *y, int *width, int *height);

/* For debugging: the last event handled, and what has been done. */
extern char *__ST_DEBUG_pInstanceName;
extern char *__ST_DEBUG_pClassName;
extern int __ST_DEBUG_EventX;
extern int __ST_DEBUG_EventY;
extern int __ST_DEBUG_Number;
extern char *__ST_DEBUG_EventTypeName;
extern int __ST_DEBUG_DrewWidgetCount;
extern int __ST_DEBUG_CreatedWidgetCount;
extern int __ST_DEBUG_DestroyQueueedWidgetCount;
extern int __ST_DEBUG_DestroyFailedWidgetCount;
extern int __ST_DEBUG_DumpResourcesFD;
extern int __ST_DEBUG_CalledCallbackCount;
extern int __ST_DEBUG_EventCount;
extern int __ST_DEBUG_EventCount_PseudoMouseMotion;
extern int __ST_DEBUG_EventCount_FocusIn;
extern int __ST_DEBUG_EventCount_FocusOut;
extern int __ST_DEBUG_NoEffectSetValuesCount;

#ifdef __cplusplus
}
#endif

#endif
