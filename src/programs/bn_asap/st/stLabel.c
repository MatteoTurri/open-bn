/*
 * A string on the background of a widget. The string is drawn with the font of stdDrawChar.
 */

#include "stLabel.h"
#include "stP.h"

#define LABEL_METHODS(widget) (((stTlabelClassRec *)(widget)->core.widgetClass)->label)

/* The first byte of a Shift_JIS character of two bytes. */
#define IS_SJIS_LEAD(c) ((u_char)(((u_char)(c) ^ 0x20) - 0xA1) < 0x3C)

#define TEXT_OFFSET_Y16 (8 << 4) /* the string is drawn so much above its position */
#define NUM_CALLBACKS 1

typedef struct {
	/* 0x128 */ void (*setString)(stWidget widget, char *string);
	/* 0x12C */ void *end;
} stTlabelClassPart; /* size = 0x8 */

typedef struct {
	/* 0x000 */ stTcoreClassPart core;
	/* 0x120 */ stTemptyClassPart primitive;
	/* 0x128 */ stTlabelClassPart label;
} stTlabelClassRec; /* size = 0x130 */

typedef struct {
	/* 0x890 */ int textWidth;
	/* 0x894 */ int textHeight;
	/* 0x898 */ int textX;
	/* 0x89C */ int textY;
	/* 0x8A0 */ int reserved_8A0; /* unused, but part of the layout */
	/* 0x8A4 */ char *string; /* copies of the resources */
	/* 0x8A8 */ char *omissionString;
	/* 0x8AC */ int numShownChars; /* when some are omitted */
	/* 0x8B0 */ int omissionWidth;
	/* 0x8B4 */ int reserved_8B4[2]; /* unused, but part of the layout */
	/* 0x8BC */ int isThereOmission;
	/* 0x8C0 */ stwCallbackList *unusedCallback; /* no resource sets it */
	/* 0x8C4 */ char *string_p;
	/* 0x8C8 */ char *omissionString_p; /* drawn in place of the end of a string that is too long */
	/* 0x8CC */ int marginLeft;
	/* 0x8D0 */ int marginRight;
	/* 0x8D4 */ int marginTop;
	/* 0x8D8 */ int marginBottom;
	/* 0x8DC */ int marginWidth;
	/* 0x8E0 */ int marginHeight;
	/* 0x8E4 */ int alignment;
	/* 0x8E8 */ int verticalAlignment;
	/* 0x8EC */ int asciiCharPitch;
	/* 0x8F0 */ int kanjiCharPitch;
	/* 0x8F4 */ int geometryDecidePolicy;
	/* 0x8F8 */ float labelScale;
	/* 0x900 */ stTcolor4 labelColor;
	/* 0x910 */ int labelOmission;
} stTlabelPart; /* size = 0x90 */

typedef struct {
	/* 0x000 */ stTcorePart core;
	/* 0x5E0 */ stTprimitivePart primitive;
	/* 0x890 */ stTlabelPart label;
} stTlabelRec, *stLabelWidget; /* size = 0x920 */

static void calcOmissionWidth(stWidget widget);
static void drawWithOmission(stLabelWidget label);
static void drawString(stLabelWidget label);
static void calcGeometry(stLabelWidget label);
static int getKanjiWidth(stLabelWidget label, u_char high, u_char low);
static int getAsciiWidth(stLabelWidget label, u_char c);

static void classInitialize(void);
static void classPartInitialize(stWidgetClass widgetClass);
static void preInitialize(stWidget widget, stWidget parent, stTarg *volatile args, volatile int numArgs);
static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs);
static void destroy(stWidget widget, stWidget topLevelShell);
static void draw(stWidget widget);
static void noDraw(stWidget widget);
static void updatePacket(stWidget widget);
static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs);
static void setLabelString(stWidget widget, char *string);

/* The default values of the resources. */
static const int defaultMarginWidth = 0;
static const int defaultMarginHeight = 0;
static const int defaultMarginLeft = 0;
static const int defaultMarginRight = 0;
static const int defaultMarginTop = 0;
static const int defaultMarginBottom = 0;
static const int defaultAlignment = stAlignmentLeft;
static const int defaultVerticalAlignment = stAlignmentCenter;
static const int defaultGeometryDecidePolicy = stGeometryFromLabel;
static const int defaultSensitive = 0;
static const int defaultHasBackground = 0;
static const int defaultAsciiCharPitch = -(3 << 4);
static const int defaultKanjiCharPitch = 0;
static const float defaultLabelScale = 0.5f;
static const stTcolor4 defaultLabelColor = {
	{
	    { 0xFF, 0xFF, 0xFF, 0x80 },
	    { 0xFF, 0xFF, 0xFF, 0x80 },
	    { 0x2C, 0x2C, 0x2C, 0x80 },
	    { 0x2C, 0x2C, 0x2C, 0x80 },
	},
};
static const int defaultLabelOmission = 1;
static const int defaultString_p = 0;

static const stTcolor4 *defaultLabelColor_p = &defaultLabelColor;
static const char *defaultOmissionString_p = "...";
static const stTcolor4 defaultLabelBackgroundColor = {
	{
	    { 0, 0, 0, 0 },
	},
}; /* unused, but part of the layout */

/* stNkanjiCharPitch, in pixels, is stored like stNkanjiCharPitch16; no character is placed with it. */
static stwResource resources[] = {
	STW_RESOURCE(stNstring_p, string_p, stTlabelRec, label.string_p, &defaultString_p),
	STW_RESOURCE(stNlabelOmissionString_p, string_p, stTlabelRec, label.omissionString_p, &defaultOmissionString_p),
	STW_RESOURCE(stNmarginWidth, pvalue, stTlabelRec, label.marginWidth, &defaultMarginWidth),
	STW_RESOURCE(stNmarginWidth16, pvalue16, stTlabelRec, label.marginWidth, &defaultMarginWidth),
	STW_RESOURCE(stNmarginHeight, pvalue, stTlabelRec, label.marginHeight, &defaultMarginHeight),
	STW_RESOURCE(stNmarginHeight16, pvalue16, stTlabelRec, label.marginHeight, &defaultMarginHeight),
	STW_RESOURCE(stNmarginLeft, pvalue, stTlabelRec, label.marginLeft, &defaultMarginLeft),
	STW_RESOURCE(stNmarginLeft16, pvalue16, stTlabelRec, label.marginLeft, &defaultMarginLeft),
	STW_RESOURCE(stNmarginRight, pvalue, stTlabelRec, label.marginRight, &defaultMarginRight),
	STW_RESOURCE(stNmarginRight16, pvalue16, stTlabelRec, label.marginRight, &defaultMarginRight),
	STW_RESOURCE(stNmarginTop, pvalue, stTlabelRec, label.marginTop, &defaultMarginTop),
	STW_RESOURCE(stNmarginTop16, pvalue16, stTlabelRec, label.marginTop, &defaultMarginTop),
	STW_RESOURCE(stNmarginBottom, pvalue, stTlabelRec, label.marginBottom, &defaultMarginBottom),
	STW_RESOURCE(stNmarginBottom16, pvalue16, stTlabelRec, label.marginBottom, &defaultMarginBottom),
	STW_RESOURCE(stNalignment, switch, stTlabelRec, label.alignment, &defaultAlignment),
	STW_RESOURCE(stNverticalAlignment, switch, stTlabelRec, label.verticalAlignment, &defaultVerticalAlignment),
	STW_RESOURCE(stNasciiCharPitch, pvalue, stTlabelRec, label.asciiCharPitch, &defaultAsciiCharPitch),
	STW_RESOURCE(stNasciiCharPitch16, pvalue16, stTlabelRec, label.asciiCharPitch, &defaultAsciiCharPitch),
	STW_RESOURCE(stNkanjiCharPitch, pvalue16, stTlabelRec, label.kanjiCharPitch, &defaultKanjiCharPitch),
	STW_RESOURCE(stNkanjiCharPitch16, pvalue16, stTlabelRec, label.kanjiCharPitch, &defaultKanjiCharPitch),
	STW_RESOURCE(stNgeometryDecidePolicy, switch, stTlabelRec, label.geometryDecidePolicy,
	    &defaultGeometryDecidePolicy),
	STW_RESOURCE(stNlabelScale, float, stTlabelRec, label.labelScale, &defaultLabelScale),
	STW_RESOURCE(stNsensitive, bool, stTcoreRec, core.sensitive, &defaultSensitive),
	STW_RESOURCE(stNhasBackground, bool, stTcoreRec, core.hasBackground, &defaultHasBackground),
	STW_RESOURCE(stNlabelColor, color4, stTlabelRec, label.labelColor, &defaultLabelColor_p),
	STW_RESOURCE(stNlabelOmission, bool, stTlabelRec, label.labelOmission, &defaultLabelOmission),
};

stTlabelClassRec st_labelClassRec = {
	{
	    (stWidgetClass)&st_primitiveClassRec,
	    "stLabel",
	    sizeof(stTlabelRec),
	    classInitialize,
	    classPartInitialize,
	    0,
	    preInitialize,
	    NULL,
	    initialize,
	    destroy,
	    resources,
	    sizeof(resources) / sizeof(resources[0]),
	    0,
	    1,
	    {
	        draw,
	        noDraw,
	        stInherit,
	        updatePacket,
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
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        setValues,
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
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        ST_END_OF_METHODS,
	    },
	},
	{
	    ST_END_OF_METHODS,
	},
	{
	    setLabelString,
	    ST_END_OF_METHODS,
	},
};

stWidgetClass st_labelClass = (stWidgetClass)&st_labelClassRec;

stWidget stCreateLabel(stWidget parent, const char *name, stTarg *args, int numArgs)
{
	return _stCreateWidget(st_labelClass, parent, name, args, numArgs);
}

/* Returns 1 when the string is too long for the widget; its width counts as 0. */
int stLabel__IsThereOmission(stWidget widget)
{
	stLabelWidget label = (stLabelWidget)widget;

	if (label->core.updateCount != 0) {
		PRIMITIVE_METHODS.updatePacket(widget);
		calcGeometry(label);
	}
	return label->label.isThereOmission;
}

void stLabel__SetString(stWidget widget, char *string)
{
	LABEL_METHODS(widget).setString(widget, string);
}

static void classInitialize(void)
{}

static void classPartInitialize(stWidgetClass widgetClass)
{
	stTlabelClassRec *labelClass = (stTlabelClassRec *)widgetClass;

	_stInitVirtualFunction(widgetClass, (void **)&labelClass->label, ST_NUM_METHODS(stTlabelClassPart));
}

static void preInitialize(stWidget widget, stWidget parent, stTarg *volatile args, volatile int numArgs)
{
	stLabelWidget label = (stLabelWidget)widget;

	stwCallbackList__ClearAll(&label->label.unusedCallback, NUM_CALLBACKS);
	label->label.string = NULL;
	label->label.omissionString = NULL;
}

static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs)
{
	stLabelWidget label = (stLabelWidget)widget;

	if (label->label.string_p != NULL)
		label->label.string = _stdStrdup(label->label.string_p);
	else
		label->label.string = NULL;
	label->label.string_p = NULL;
	if (label->label.omissionString_p != NULL)
		label->label.omissionString = _stdStrdup(label->label.omissionString_p);
	else
		label->label.omissionString = NULL;
	label->label.omissionString_p = NULL;
	calcOmissionWidth(widget);
}

/* The width is 0 in any case. */
static void calcOmissionWidth(stWidget widget)
{
	stLabelWidget label = (stLabelWidget)widget;

	if (label->label.omissionString != NULL)
		label->label.omissionWidth = 0;
	else
		label->label.omissionWidth = 0;
}

static void destroy(stWidget widget, stWidget topLevelShell)
{
	stLabelWidget label = (stLabelWidget)widget;

	stwCallbackList__DeleteAll(&label->label.unusedCallback, NUM_CALLBACKS);
	if (label->label.string != NULL)
		_stdFree(label->label.string);
	if (label->label.omissionString != NULL)
		_stdFree(label->label.omissionString);
}

static void draw(stWidget widget)
{
	stLabelWidget label = (stLabelWidget)widget;

	PRIMITIVE_METHODS.draw(widget);
	if (label->label.labelOmission)
		drawWithOmission(label);
	else
		drawString(label);
}

static void noDraw(stWidget widget)
{
	PRIMITIVE_METHODS.noDraw(widget);
}

static void updatePacket(stWidget widget)
{
	PRIMITIVE_METHODS.updatePacket(widget);
	calcGeometry((stLabelWidget)widget);
}

/* The omission string is not drawn: the whole string is, whatever its length. */
static void drawWithOmission(stLabelWidget label)
{
	if (label->label.string != NULL && label->label.string[0] != '\0')
		stdDrawChar__DrawString(label->label.textX, label->label.textY - TEXT_OFFSET_Y16, label->label.string);
}

static void drawString(stLabelWidget label)
{
	if (label->label.string != NULL && label->label.string[0] != '\0')
		stdDrawChar__DrawString(label->label.textX, label->label.textY - TEXT_OFFSET_Y16, label->label.string);
}

static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs)
{
	stLabelWidget label = (stLabelWidget)widget;
	stLabelWidget updatedLabel = (stLabelWidget)updated;
	stLabelWidget oldLabel = (stLabelWidget)old;
	int isChanged = PRIMITIVE_METHODS.setValues(widget, updated, old, args, numArgs);

	if (updatedLabel->label.string_p != oldLabel->label.string_p && updatedLabel->label.string_p != NULL) {
		if (label->label.string != NULL)
			_stdFree(label->label.string);
		label->label.string = _stdStrdup(updatedLabel->label.string_p);
		label->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	if (updatedLabel->label.omissionString_p != oldLabel->label.omissionString_p
	    && updatedLabel->label.omissionString_p != NULL) {
		if (label->label.omissionString != NULL)
			_stdFree(label->label.omissionString);
		label->label.omissionString = _stdStrdup(updatedLabel->label.omissionString_p);
		calcOmissionWidth(widget);
		label->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	if (updatedLabel->label.asciiCharPitch != oldLabel->label.asciiCharPitch) {
		label->label.asciiCharPitch = updatedLabel->label.asciiCharPitch;
		calcOmissionWidth(widget);
		label->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	if (updatedLabel->label.kanjiCharPitch != oldLabel->label.kanjiCharPitch) {
		label->label.kanjiCharPitch = updatedLabel->label.kanjiCharPitch;
		calcOmissionWidth(widget);
		label->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	if (!_stIsEqual_Color4(&updatedLabel->label.labelColor, &oldLabel->label.labelColor)) {
		label->label.labelColor = updatedLabel->label.labelColor;
		label->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	return isChanged;
}

static void setLabelString(stWidget widget, char *string)
{
	stLabelWidget label = (stLabelWidget)widget;

	if (label->label.string == NULL && string == NULL)
		return;
	if (label->label.string != NULL && string != NULL && strcmp(label->label.string, string) == 0)
		return;
	if (label->label.string != NULL)
		_stdFree(label->label.string);
	if (string != NULL)
		label->label.string = _stdStrdup(string);
	else
		label->label.string = NULL;
	label->core.updateCount = STLL_NUM_FRAME_BUFFERS;
}

/* Decides where the string is drawn, and the size of the widget when it depends on the string. */
static void calcGeometry(stLabelWidget label)
{
	int isWidthFixed = 0;
	int width, height;
	int x, y, left, borderWidth;

	if (label->label.string == NULL)
		return;
	switch (label->label.geometryDecidePolicy) {
	case stGeometryFromLabel:
		break;
	case stGeometryFromWidget:
		isWidthFixed = 1;
		width = label->core.width; /* redundant as written */
		break;
	}
	label->label.textWidth = 0;
	label->label.textHeight = 0;
	if (isWidthFixed && label->label.labelOmission) {
		width = label->core.width - (label->primitive.highlightThickness << 1) - (label->label.marginWidth << 1)
		    - label->label.marginLeft - label->label.marginRight;
		if (width < label->label.textWidth) {
			int shownWidth = 0;
			int numChars = 0;
			char *s = label->label.string;

			width -= label->label.omissionWidth;
			while (*s != '\0') {
				int charWidth, charBytes;

				if (IS_SJIS_LEAD(*s)) {
					charWidth = getKanjiWidth(label, s[0], s[1]);
					charBytes = 2;
				} else {
					charWidth = getAsciiWidth(label, s[0]);
					charBytes = 1;
				}
				shownWidth += charWidth;
				s += charBytes;
				if (width < shownWidth)
					break;
				numChars++;
			}
			label->label.isThereOmission = 1;
			label->label.numShownChars = numChars;
		} else {
			label->label.isThereOmission = 0;
		}
	} else {
		label->label.isThereOmission = 0;
	}
	if (!label->label.isThereOmission)
		label->label.numShownChars = 0;
	switch (label->label.geometryDecidePolicy) {
	case stGeometryFromLabel:
		width = label->label.textWidth + label->label.marginLeft + label->label.marginRight
		    + ((label->label.marginWidth + label->primitive.highlightThickness) << 1);
		height = label->label.textHeight + label->label.marginTop + label->label.marginBottom
		    + ((label->label.marginHeight + label->primitive.highlightThickness) << 1);
		x = label->core.x + label->core.borderWidth;
		y = label->core.y + label->core.borderWidth;
		x += label->primitive.highlightThickness;
		y += label->primitive.highlightThickness;
		x += label->label.marginWidth + label->label.marginLeft;
		y += label->label.marginHeight + label->label.marginTop;
		label->label.textX = x;
		label->label.textY = y;
		PRIMITIVE_METHODS.setSize16((stWidget)label, width, height);
		break;
	case stGeometryFromWidget:
		left = label->core.x;
		borderWidth = label->core.borderWidth;
		switch (label->label.alignment) {
		case stAlignmentRight:
			if (!label->label.isThereOmission) {
				x = left + borderWidth + label->core.width - label->primitive.highlightThickness
				    - label->label.marginWidth - label->label.marginRight - label->label.textWidth;
				break;
			}
			goto alignLeft;
		case stAlignmentCenter:
			if (!label->label.isThereOmission) {
				x = left + borderWidth + ((label->core.width - label->label.textWidth) >> 1);
				break;
			}
alignLeft:
		case stAlignmentLeft:
		default:
			x = left + borderWidth + label->primitive.highlightThickness + label->label.marginWidth
			    + label->label.marginLeft;
			break;
		}
		label->label.textX = x;
		switch (label->label.verticalAlignment) {
		case stAlignmentTop:
			y = label->core.y + label->core.borderWidth + label->primitive.highlightThickness
			    + label->label.marginHeight;
			break;
		case stAlignmentBottom:
			y = label->core.y + label->core.borderWidth + label->core.height
			    - label->primitive.highlightThickness - label->label.marginHeight - label->label.textHeight;
			break;
		case stAlignmentCenter:
		default:
			y = label->core.y + label->core.borderWidth
			    + ((label->core.height - label->label.textHeight) >> 1);
			break;
		}
		label->label.textY = y;
		break;
	}
}

/* The widths of the characters are not computed: they are always 0. */
static int getKanjiWidth(stLabelWidget label, u_char high, u_char low)
{
	int font;
	int width = 0;

	_stSjisToCharNumber(high << 8 | low, &font);
	return width * label->label.labelScale;
}

static int getAsciiWidth(stLabelWidget label, u_char c)
{
	int width = 0;

	return width * label->label.labelScale;
}
