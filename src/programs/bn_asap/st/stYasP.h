/*
 * The class records and the widget records of the YAS widgets, the ones with the rounded look: the button, the
 * decorations and the pane they are drawn on.
 */

#ifndef STYASP_H
#define STYASP_H

#include "stP.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Class records
 */

typedef struct {
	/* 0x000 */ stTcoreClassPart core;
	/* 0x120 */ stTemptyClassPart primitive;
	/* 0x128 */ stTemptyClassPart yasButton;
} stTyasButtonClassRec; /* size = 0x130 */

typedef struct {
	/* 0x000 */ stTcoreClassPart core;
	/* 0x120 */ stTemptyClassPart primitive;
	/* 0x128 */ stTemptyClassPart decoration;
	/* 0x130 */ stTemptyClassPart yasDecoration;
} stTyasDecorationClassRec; /* size = 0x138 */

typedef struct {
	/* 0x128 */ void *end;
} stTyasPaneClassPart; /* size = 0x4 */

typedef struct {
	/* 0x000 */ stTcoreClassPart core;
	/* 0x120 */ stTemptyClassPart primitive;
	/* 0x128 */ stTyasPaneClassPart yasPane;
} stTyasPaneClassRec; /* size = 0x12C */

extern stTyasButtonClassRec st_yasButtonClassRec;
extern stWidgetClass st_yasButtonClass;
extern stTyasDecorationClassRec st_yasDecorationClassRec;
extern stWidgetClass st_yasDecorationClass;
extern stTyasPaneClassRec st_yasPaneClassRec;
extern stWidgetClass st_yasPaneClass;

/*
 * Widget records
 */

/* The value of stNyasButtonState. */
enum {
	stYasButtonNormal,
	stYasButtonActivated,
	stYasButtonActivated2 /* drawn like the one before */
};

typedef struct {
	/* 0x890 */ stWidget pane; /* the parts */
	/* 0x894 */ stWidget label;
	/* 0x898 */ stwCallbackList *unusedCallback; /* no resource sets it */
	/* 0x89C */ int state;                       /* stYasButton* */
	/* 0x8A0 */ int isAnimating;                 /* from the look of the other state to the one of this */
	/* 0x8A8 */ stwInterpolation animator;
	/* 0x8D0 */ stTcolor4 activatedBackgroundColor;
	/* 0x8E0 */ stTcolor4 activatedEdgeColor;
	/* 0x8F0 */ int activatedEdgeWidth;
	/* 0x900 */ stTcolor4 activatedLabelColor;
	/* 0x910 */ stTcolor4 normalBackgroundColor;
	/* 0x920 */ stTcolor4 normalEdgeColor;
	/* 0x930 */ int normalEdgeWidth;
	/* 0x940 */ stTcolor4 normalLabelColor;
	/* 0x950 */ int noEdgeColor;
	/* 0x954 */ int marginLeft;
	/* 0x958 */ int marginRight;
	/* 0x95C */ int marginTop;
	/* 0x960 */ int marginBottom;
	/* 0x964 */ int topLeftCornerType;
	/* 0x968 */ int topRightCornerType;
	/* 0x96C */ int bottomLeftCornerType;
	/* 0x970 */ int bottomRightCornerType;
	/* 0x974 */ int edgeSemiTrans;
	/* 0x978 */ char *labelString_p; /* NULL once the label has it */
	/* 0x97C */ char *labelOmissionString_p;
	/* 0x980 */ float labelScale;
	/* 0x984 */ int alignment;
	/* 0x988 */ int verticalAlignment;
	/* 0x98C */ int marginWidth;
	/* 0x990 */ int marginHeight;
	/* 0x994 */ int topEdge;
	/* 0x998 */ int bottomEdge;
	/* 0x99C */ int leftEdge;
	/* 0x9A0 */ int rightEdge;
	/* 0x9A4 */ int asciiCharPitch;
	/* 0x9A8 */ int kanjiCharPitch;
} stTyasButtonPart; /* size = 0x120 */

typedef struct {
	/* 0x8A0 */ int edgeWidth;
	/* 0x8B0 */ stTcolor4 drawColor; /* the edge now */
	/* 0x8C0 */ stTcolor4 edgeColor;
	/* 0x8D0 */ stTcolor4 oldEdgeColor; /* where the animation starts */
	/* 0x8E0 */ int edgeSemiTrans;
} stTyasDecorationPart; /* size = 0x50 */

/* The values of the resources stNtopLeftCornerType, ... */
enum {
	stYasCornerSquare,
	stYasCornerRound,
	stYasCornerFlareX, /* curved outwards, to the end of the margin at the side */
	stYasCornerFlareY  /* curved outwards, to the end of the margin above or below */
};

/* The background in a corner: a fan around the corner of the body. */
typedef struct {
	/* 0x000 */ stllGifTag tag;
	/* 0x010 */ stllAD_PRIM prim;
	/* 0x020 */ stllVertex vertex[12];
} stTyasPaneFan; /* size = 0x1A0 */

/* The background: a cross around the center, and the corners. */
typedef struct {
	/* 0x000 */ stllGifTag tag;
	/* 0x010 */ stllAD_TEST test;
	/* 0x020 */ stllAD_CLAMP clamp;
	/* 0x030 */ stllAD_ALPHA alpha;
	/* 0x040 */ stllAD_PABE pabe;
	/* 0x050 */ stllAD_PRIM prim;
	/* 0x060 */ stllVertex vertex[14];
	/* 0x220 */ stTyasPaneFan topLeft;
	/* 0x3C0 */ stTyasPaneFan topRight;
	/* 0x560 */ stTyasPaneFan bottomLeft;
	/* 0x700 */ stTyasPaneFan bottomRight;
} stTyasPaneBodyPacket; /* size = 0x8A0 */

/* One of the bands of the edge in a corner. */
typedef struct {
	/* 0x000 */ stllGifTag tag;
	/* 0x010 */ stllAD_PRIM prim;
	/* 0x020 */ stllVertex vertex[18];
} stTyasPaneBand; /* size = 0x260 */

/* The edge in a corner. The bands go from the color i of the edge to the color i + 1. */
typedef struct {
	/* 0x000 */ stTyasPaneBand band[3];
} stTyasPaneCornerPacket; /* size = 0x720 */

/* The edge along a side: a pair of vertices for each color. */
typedef struct {
	/* 0x000 */ stllGifTag tag;
	/* 0x010 */ stllAD_PRIM prim;
	/* 0x020 */ stllVertex vertex[8];
} stTyasPaneEdgePacket; /* size = 0x120 */

typedef struct {
	/* 0x0890 */ stTyasPaneBodyPacket bodyPacket[STLL_NUM_FRAME_BUFFERS];
	/* 0x19D0 */ stTyasPaneCornerPacket topLeftPacket[STLL_NUM_FRAME_BUFFERS];
	/* 0x2810 */ stTyasPaneCornerPacket topRightPacket[STLL_NUM_FRAME_BUFFERS];
	/* 0x3650 */ stTyasPaneCornerPacket bottomLeftPacket[STLL_NUM_FRAME_BUFFERS];
	/* 0x4490 */ stTyasPaneCornerPacket bottomRightPacket[STLL_NUM_FRAME_BUFFERS];
	/* 0x52D0 */ stTyasPaneEdgePacket topEdgePacket[STLL_NUM_FRAME_BUFFERS];
	/* 0x5510 */ stTyasPaneEdgePacket bottomEdgePacket[STLL_NUM_FRAME_BUFFERS];
	/* 0x5750 */ stTyasPaneEdgePacket leftEdgePacket[STLL_NUM_FRAME_BUFFERS];
	/* 0x5990 */ stTyasPaneEdgePacket rightEdgePacket[STLL_NUM_FRAME_BUFFERS];
	/* 0x5BD0 */ int noEdgeColor;     /* the edge has the background color, and the alpha of edgeColor */
	/* 0x5BE0 */ stTcolor4 edgeColor; /* from the inside of the edge to the outside */
	/* 0x5BF0 */ int marginLeft;      /* from the widget to the edge; the corners are as big */
	/* 0x5BF4 */ int marginRight;
	/* 0x5BF8 */ int marginTop;
	/* 0x5BFC */ int marginBottom;
	/* 0x5C00 */ int topLeftCornerType; /* stYasCorner* */
	/* 0x5C04 */ int topRightCornerType;
	/* 0x5C08 */ int bottomLeftCornerType;
	/* 0x5C0C */ int bottomRightCornerType;
	/* 0x5C10 */ int edgeWidth;
	/* 0x5C14 */ int topEdge; /* the parts to draw */
	/* 0x5C18 */ int bottomEdge;
	/* 0x5C1C */ int leftEdge;
	/* 0x5C20 */ int rightEdge;
	/* 0x5C24 */ int edgeSemiTrans;
	/* 0x5C28 */ int topLeftCorner;
	/* 0x5C2C */ int topRightCorner;
	/* 0x5C30 */ int bottomLeftCorner;
	/* 0x5C34 */ int bottomRightCorner;
	/* 0x5C38 */ int paneBody;
} stTyasPanePart; /* size = 0x53B0 */

typedef struct {
	/* 0x000 */ stTcorePart core;
	/* 0x5E0 */ stTprimitivePart primitive;
	/* 0x890 */ stTyasButtonPart yasButton;
} stTyasButtonRec, *stYasButtonWidget; /* size = 0x9B0 */

typedef struct {
	/* 0x000 */ stTcorePart core;
	/* 0x5E0 */ stTprimitivePart primitive;
	/* 0x890 */ stTdecorationPart decoration;
	/* 0x8A0 */ stTyasDecorationPart yasDecoration;
} stTyasDecorationRec, *stYasDecorationWidget; /* size = 0x8F0 */

typedef struct {
	/* 0x000 */ stTcorePart core;
	/* 0x5E0 */ stTprimitivePart primitive;
	/* 0x890 */ stTyasPanePart yasPane;
} stTyasPaneRec, *stYasPaneWidget; /* size = 0x5C40 */

#ifdef __cplusplus
}
#endif

#endif
