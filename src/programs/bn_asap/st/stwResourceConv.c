/*
 * The values of the resources: from the lists of arguments and the defaults to the fields of the widgets.
 */

#include "stP.h"

static int compareResource(const void *a, const void *b);

/* NOTE: bug: 195 to 197 and stNradioButtonOperation have no name here, so from 195 on a resource gets the name of
 * another one. */
static char *resourceName[] = {
	"stNdummy",
	"stNdebug",
	"stNcreateCallback",
	"stNdestroyCallback",
	"stNdrawCallback",
	"stNnoDrawCallback",
	"stNfocusInCallback",
	"stNfocusOutCallback",
	"stNx",
	"stNx16",
	"stNy",
	"stNy16",
	"stNz",
	"stNwidth",
	"stNwidth16",
	"stNheight",
	"stNheight16",
	"stNsensitive",
	"stNbackgroundColor",
	"stNhasBackground",
	"stNborderWidth",
	"stNborderWidth16",
	"stNborderColor",
	"stNtimeOut",
	"stNbackgroundTexture_p",
	"stNbackgroundShadeType",
	"stNbackgroundSemiTrans",
	"stNnumUserDataList",
	"stNuserDataList",
	"stNuserDrawProc",
	"stNsticky",
	"stNmetaAlphaValue",
	"stNconvenienceAnimation",
	"stNhaveHelpMessage",
	"stNhelpMessage",
	"stNinitialDelay",
	"stNrepeatDelay",
	"stNmultiClickDelay",
	"stNmultiClickMaximumCount",
	"stNeventMask",
	"stNhighlightColor",
	"stNhighlightThickness",
	"stNhighlightThickness16",
	"stNhightlightOnEnter",
	"stNforegroundColor",
	"stNshadowThickness",
	"stNshadowThickness16",
	"stNshadowColor",
	"stNtopShadowValue",
	"stNbottomShadowValue",
	"stNshadowShadeType",
	"stNuserData",
	"stNfocusAnimationStep",
	"stNvalueChangedCallback",
	"stNprogressValue",
	"stNprogressValueMin",
	"stNprogressValueMax",
	"stNedgeColor",
	"stNnoEdgeColor",
	"stNmarginLeft",
	"stNmarginLeft16",
	"stNmarginRight",
	"stNmarginRight16",
	"stNmarginTop",
	"stNmarginTop16",
	"stNmarginBottom",
	"stNmarginBottom16",
	"stNtopLeftCornerType",
	"stNtopRightCornerType",
	"stNbottomLeftCornerType",
	"stNbottomRightCornerType",
	"stNedgeWidth",
	"stNedgeWidth16",
	"stNedgeSemiTrans",
	"stNtopEdge",
	"stNbottomEdge",
	"stNleftEdge",
	"stNrightEdge",
	"stNtopLeftCorner",
	"stNtopRightCorner",
	"stNbottomLeftCorner",
	"stNbottomRightCorner",
	"stNpaneBody",
	"stNmouseButtonPressCallback",
	"stNmouseButtonReleaseCallback",
	"stNmousePointerMotionCallback",
	"stNmouseButtonMotionCallback",
	"stNmouseWheelRotateCallback",
	"stNselectCallback",
	"stNgrabCallback",
	"stNunGrabCallback",
	"stNyasButtonState",
	"stNactivatedBackgroundColor",
	"stNactivatedEdgeColor",
	"stNactivatedEdgeWidth",
	"stNactivatedEdgeWidth16",
	"stNactivatedLabelColor",
	"stNnormalBackgroundColor",
	"stNnormalEdgeColor",
	"stNnormalEdgeWidth",
	"stNnormalEdgeWidth16",
	"stNnormalLabelColor",
	"stNlabelString_p",
	"stNpltmFontID",
	"stNlineDirection",
	"stNlineLength",
	"stNlineLength16",
	"stNcoreColor",
	"stNdrawEdge",
	"stNbarColor",
	"stNhighLightPos",
	"stNprogressColor",
	"stNtogglePoint",
	"stNtogglePoint16",
	"stNtoggleWidth",
	"stNtoggleWidth16",
	"stNtoggleHeight",
	"stNtoggleHeight16",
	"stNtoggleEdgeColor",
	"stNtoggleColor",
	"stNbarEdgeColor",
	"stNbarLeftColor",
	"stNbarRightColor",
	"stNtoggleEdgeWidth",
	"stNtoggleEdgeWidth16",
	"stNbarEdgeWidth",
	"stNbarEdgeWidth16",
	"stNtoggleTopLeftCornerType",
	"stNtoggleTopRightCornerType",
	"stNtoggleBottomLeftCornerType",
	"stNtoggleBottomRightCornerType",
	"stNtoggleMarginLeft",
	"stNtoggleMarginLeft16",
	"stNtoggleMarginRight",
	"stNtoggleMarginRight16",
	"stNtoggleMarginTop",
	"stNtoggleMarginTop16",
	"stNtoggleMarginBottom",
	"stNtoggleMarginBottom16",
	"stNorientation",
	"stNimageSizeX",
	"stNimageSizeX1",
	"stNimageSizeX2",
	"stNimageSizeX3",
	"stNimageSizeY",
	"stNimageSizeY1",
	"stNimageSizeY2",
	"stNimageSizeY3",
	"stNimageAspectRate",
	"stNpictVHRate1",
	"stNpictVHRate2",
	"stNpictVHRate3",
	"stNimageType",
	"stNimageType1",
	"stNimageType2",
	"stNimageType3",
	"stNimageAddr",
	"stNimageAddr1",
	"stNimageAddr2",
	"stNimageAddr3",
	"stNclutAddr",
	"stNpictColor1",
	"stNpictColor2",
	"stNpictColor3",
	"stNimageAlpha",
	"stNpictMargin1",
	"stNpictMargin2",
	"stNpictMargin3",
	"stNpictShiftY16",
	"stNpictShiftX",
	"stNpictShiftY",
	"stNpictShiftX16_1",
	"stNpictShiftY16_1",
	"stNpictShiftX_1",
	"stNpictShiftY_1",
	"stNpictShiftX16_2",
	"stNpictShiftY16_2",
	"stNpictShiftX_2",
	"stNpictShiftY_2",
	"stNpictShiftX16_3",
	"stNpictShiftY16_3",
	"stNpictShiftX_3",
	"stNpictShiftY_3",
	"stNpictRotate1",
	"stNpictRotate2",
	"stNpictRotate3",
	"stNhorizontalMirror",
	"stNverticalMirror",
	"stNvertexNumX",
	"stNvertexNumY",
	"stNdebugMode",
	"stNtexRepeat",
	"stNparticleNum",
	"stNalphaMode",
	"stNanimationCallback",
	"stNdrawChildrenCallback",
	"stNdrawBackgroundAndBorder",
	"stNeventPropagation",
	"stNstring_p",
	"stNlabelScale",
	"stNlabelColor",
	"stNmarginWidth",
	"stNmarginWidth16",
	"stNmarginHeight",
	"stNmarginHeight16",
	"stNalignment",
	"stNverticalAlignment",
	"stNasciiCharPitch",
	"stNasciiCharPitch16",
	"stNkanjiCharPitch",
	"stNkanjiCharPitch16",
	"stNlabelBackgroundColor",
	"stNgeometryDecidePolicy",
	"stNlabelOmission",
	"stNlabelOmissionString_p",
	"stNgridXOffset",
	"stNgridXOffset16",
	"stNgridYOffset",
	"stNgridYOffset16",
	"stNgridXStep",
	"stNgridXStep16",
	"stNgridYStep",
	"stNgridYStep16",
	"stNgridColor",
	"stNgridDotSize",
	"stNgridDotSize16",
	"stNtextString_p",
	"stNtextCursorBlinkRate",
	"stNtextCursorWidth",
	"stNtextCursorWidth16",
	"stNtextCursorColor",
	"stNtextScale",
	"stNtextColor",
	"stNtextCursorSwitch",
	"stNtextFieldSelectedRegionColor",
	"stNtextFieldBufferSize",
	"stNtextFieldAsciiCharPitch",
	"stNtextFieldAsciiCharPitch16",
	"stNtextFieldKanjiCharPitch",
	"stNtextFieldKanjiCharPitch16",
	"stNtextFieldCursorBlinkRate",
	"stNtextFieldCursorWidth",
	"stNtextFieldCursorWidth16",
	"stNtextFieldCursorSwitch",
	"stNtextFieldCursorColor",
	"stNverifyCallback",
	"stNmodifyVerifyCallback",
	"stNpreActionCallback",
	"stNselectable",
	"stNscrollLeftMargin",
	"stNscrollLeftMargin16",
	"stNscrollRightMargin",
	"stNscrollRightMargin16",
	"stNautoScrollStep",
	"stNautoScrollStep16",
	"stNautoScrollDelay",
	"stNmargin",
	"stNmargin16",
	"stNitem0SelectCallback",
	"stNitem1SelectCallback",
	"stNdestinationX",
	"stNdestinationX16",
	"stNdestinationY",
	"stNdestinationY16",
	"stNstartSkipLength",
	"stNstartSkipLength16",
	"stNendSkipLength",
	"stNendSkipLength16",
	"stNshrunkX",
	"stNshrunkX16",
	"stNshrunkY",
	"stNshrunkY16",
	"stNshrunkWidth",
	"stNshrunkWidth16",
	"stNshrunkHeight",
	"stNshrunkHeight16",
	"stNresizeLeft",
	"stNresizeRight",
	"stNresizeTop",
	"stNresizeBottom",
	"stNfocusedImageType",
	"stNfocusedImageAddr",
	"stNfocusedImageAlpha",
	"stNactivatedImageType",
	"stNactivatedImageAddr",
	"stNactivatedImageAlpha",
	"stNiconOffsetX",
	"stNiconOffsetX16",
	"stNiconOffsetY",
	"stNiconOffsetY16",
	"stNiconWidth",
	"stNiconWidth16",
	"stNiconHeight",
	"stNiconHeight16",
	"stNendX",
	"stNendX16",
	"stNendY",
	"stNendY16",
	"stNbeginDotSize",
	"stNbeginDotSize16",
	"stNbeginDotEdgeColor",
	"stNbeginDotColor",
	"stNendDotSize",
	"stNendDotSize16",
	"stNendDotEdgeColor",
	"stNendDotColor",
	"stNendCircleASize",
	"stNendCircleASize16",
	"stNendCircleBSize",
	"stNendCircleBSize16",
	"stNendCircleColor",
	"stNhandColor",
	"stNcrossColor",
	"stNtopItem",
	"stNbottomItem",
	"stNleftItem",
	"stNrightItem",
	"stNlineSpace",
	"stNlineSpace16",
	"stNlabelMarginWidth",
	"stNlabelMarginWidth16",
	"stNlabelMarginHeight",
	"stNlabelMarginHeight16",
	"stNlabelMarginLeft",
	"stNlabelMarginLeft16",
	"stNlabelMarginRight",
	"stNlabelMarginRight16",
	"stNlabelMarginTop",
	"stNlabelMarginTop16",
	"stNlabelMarginBottom",
	"stNlabelMarginBottom16",
	"stNlabelHasBackground",
	"stNindicatorType",
	"stNtoggleButtonState",
	"stNchangeButtonStateCallback",
	"stNarmIndicatorColor",
	"stNdisarmIndicatorColor",
	"stNarmIndicatorEdgeColor",
	"stNdisarmIndicatorEdgeColor",
	"stNindicatorSize",
	"stNindicatorSize16",
	"stNspacing",
	"stNspacing16",
	"stNarmIndicatorEdgeWidth",
	"stNarmIndicatorEdgeWidth16",
	"stNdisarmIndicatorEdgeWidth",
	"stNdisarmIndicatorEdgeWidth16",
	"stNarmLabelColor",
	"stNdisarmLabelColor",
	"stNvisibleItemCount",
	"stNlistLineHeight",
	"stNlistLineHeight16",
	"stNlistSpacing",
	"stNlistSpacing16",
	"stNlistMarginHeight",
	"stNlistMarginHeight16",
	"stNlistMarginWidth",
	"stNlistMarginWidth16",
	"stNprogressBarOnColor",
	"stNprogressBarOffColor",
	"stNyasProgressBarMode",
	"stNdotSpace",
	"stNdotSpace16",
	"stNnumStep",
	"stNyasProgressBarOnDotEdgeColor",
	"stNyasProgressBarOffDotEdgeColor",
	"stNdotColor",
	"stNdotAspectRatio4096",
	"stNmaxPoints",
	"stNpopsNumRow",
	"stNpopsNumColumn",
	"stNpopsTextColor",
	"stNpopsColor0",
	"stNpopsColor1",
	"stNpopsColor2",
	"stNpopsColor3",
	"stNpopsColor4",
	"stNpopsColor5",
	"stNpopsColor6",
	"stNpopsColor7",
	"stNshadowWidth",
	"stNshadowWidth16",
	"stNshadeType",
	"stNshadowType",
	"stNchangeMouseCursorCallback",
	"stNdrawMouseCursorCallback",
	"stNenableDebugInformationWindow",
	"stNenableDitherControl",
	"stNditherMatrix",
	"stNindicatorState",
	"stNselectColor",
	"stNdeselectColor",
	"stNset",
	"stNactivateCallback",
	"stNarmCallback",
	"stNdisarmCallback",
	"stNarmColor",
	"stNshowAsDefault",
	"stNshowAsDefaultMargin",
	"stNshowAsDefaultMargin16",
	"stNshowAsDefaultShadowType",
	"stNshowAsDefaultShadowThickness",
	"stNshowAsDefaultShadowThickness16",
	"stNshowAsDefaultColor",
	"stNbaseColor",
	"stNdeactivateCallback",
	"stNarrowDirection",
	"stNresizePolicy",
	"stNhaveArrow",
	"stNsliderSize",
	"stNsliderSize16",
	"stNmaximum",
	"stNminimum",
	"stNvalue",
	"stNsmallStep",
	"stNlargeStep",
	"stNprocessingDirection",
	"stNtopButtonWidth",
	"stNtopButtonWidth16",
	"stNtopButtonHeight",
	"stNtopButtonHeight16",
	"stNbottomButtonWidth",
	"stNbottomButtonWidth16",
	"stNbottomButtonHeight",
	"stNbottomButtonHeight16",
	"stNminimumWidth",
	"stNminimumWidth16",
	"stNminimumHeight",
	"stNminimumHeight16",
	"stNscrolledWindowOffsetX",
	"stNscrolledWindowOffsetX16",
	"stNscrolledWindowOffsetY",
	"stNscrolledWindowOffsetY16",
	"stNscrolledWindowVirtualWidth",
	"stNscrolledWindowVirtualWidth16",
	"stNscrolledWindowVirtualHeight",
	"stNscrolledWindowVirtualHeight16",
	"stNscrolledWindowScrollBarSize",
	"stNscrolledWindowScrollBarSize16",
	"stNscrolledWindowMarginWidth",
	"stNscrolledWindowMarginWidth16",
	"stNscrolledWindowMarginHeight",
	"stNscrolledWindowMarginHeight16",
	"stNvalueChangeCallback",
};

#define NUM_RESOURCE_NAMES (sizeof(resourceName) / sizeof(resourceName[0]))

/* The resources are looked for with a binary search. */
void stwResourceConv__SortResourceTable(stwResource *resources, int num)
{
	qsort(resources, num, sizeof(stwResource), compareResource);
}

void stwResourceConv__SetDefaultValue(stWidget widget, stwResource *resources, int num)
{
	int i;

	for (i = 0; i < num; i++) {
		if (resources->defaultValue != NULL && resources->proc != NULL)
			resources->proc((char *)widget + resources->offset, resources->defaultValue);
		resources++;
	}
}

/* The list of callbacks of a resource; NULL when the resource is not one. */
stwCallbackList **stwResourceConv__GetCallbackListResource(int id, stWidget widget, stwResource *resources, int num)
{
	stwResource key;
	stwResource *resource;

	key.id = id;
	resource = bsearch(&key, resources, num, sizeof(stwResource), compareResource);
	if (resource == NULL)
		return NULL;
	if (resource->proc != stwResourceConv__F_callback)
		return NULL;
	return (stwCallbackList **)((char *)widget + resource->offset);
}

/* Sets the resources that the table has; the others are for another class. */
void stwResourceConv__Store(stWidget widget, stwResource *resources, int num, stTarg *args, int numArgs)
{
	int i;
	stwResource key;
	stwResource *resource;

	if (args == NULL)
		return;
	for (i = 0; i < numArgs; i++) {
		key.id = args->id;
		resource = bsearch(&key, resources, num, sizeof(stwResource), compareResource);
		if (resource != NULL && resource->proc != NULL)
			resource->proc((char *)widget + resource->offset, &args->value);
		args++;
	}
}

char *stwResourceConv__GetResourceNameString(int id)
{
	return resourceName[id];
}

void stwResourceConv__Dump(stWidget widget, stwResource *resources, int num)
{
	int i;

	if (NUM_RESOURCE_NAMES != stNnumResources) {
		_stFPrintf("!!!! WRONG RESOURCE_NAME_FILE.\n");
		_stFPrintf("!!!! CHECK RESOURCE_NAME_FILE, AND COMPILE THE ST AGAIN.\n");
	}
	for (i = 0; i < num; i++) {
		/* NOTE: bug: the offset is in bytes, but it is added as a number of words. */
		void *field = (int *)widget + resources->offset;

		_stFPrintf("  %s = ", resourceName[resources->id]);
		if (resources->proc == stwResourceConv__F_bool) {
			_stFPrintf("%d", *(int *)field);
			_stFPrintf(" (F_bool)");
		} else if (resources->proc == stwResourceConv__F_ivalue) {
			_stFPrintf("%d", *(int *)field);
			_stFPrintf(" (F_ivalue)");
		} else if (resources->proc == stwResourceConv__F_uivalue) {
			_stFPrintf("%d", *(u_int *)field);
			_stFPrintf(" (F_uivalue)");
		} else if (resources->proc == stwResourceConv__F_cvalue) {
			_stFPrintf("%d", *(int *)field);
			_stFPrintf(" (F_cvalue)");
		} else if (resources->proc == stwResourceConv__F_pvalue) {
			_stFPrintf("%d", *(int *)field >> 4);
			_stFPrintf(" (F_pvalue)");
		} else if (resources->proc == stwResourceConv__F_pvalue16) {
			_stFPrintf("%d", *(int *)field);
			_stFPrintf(" (F_pvalue16)");
		} else if (resources->proc == stwResourceConv__F_lvalue) {
			_stFPrintf("%ld", *(long long *)field);
			_stFPrintf(" (F_lvalue)");
		} else if (resources->proc == stwResourceConv__F_ulvalue) {
			_stFPrintf("%lu", *(unsigned long long *)field);
			_stFPrintf(" (F_ulvalue)");
		} else if (resources->proc == stwResourceConv__F_switch) {
			_stFPrintf("%d", *(int *)field);
			_stFPrintf(" (F_switch)");
		} else if (resources->proc == stwResourceConv__F_color1) {
			stTcolor *color = field;

			_stFPrintf("r=%d, g=%d, b=%d, a=%d", color->r, color->g, color->b, color->a);
			_stFPrintf(" (F_color1)");
		} else if (resources->proc == stwResourceConv__F_color4) {
			stTcolor *color = field;
			int j;

			_stFPrintf("\n");
			for (j = 0; j < 4; j++) {
				_stFPrintf("    r=%d, g=%d, b=%d, a=%d", color->r, color->g, color->b, color->a);
				_stFPrintf("\n");
				color++;
			}
			_stFPrintf("    (F_color4)");
		} else if (resources->proc == stwResourceConv__F_string_p) {
			if (*(char **)field != NULL)
				_stFPrintf("%s", *(char **)field);
			else
				_stFPrintf("NULL");
			_stFPrintf(" (F_string_p)");
		} else if (resources->proc == stwResourceConv__F_pointer) {
			if (*(void **)field != NULL)
				_stFPrintf("0x%8.8x", *(void **)field);
			else
				_stFPrintf("NULL");
			_stFPrintf(" (F_pointer)");
		} else if (resources->proc == stwResourceConv__F_float) {
			_stFPrintf("%f", *(float *)field);
			_stFPrintf(" (F_float)");
		} else {
			if (*(void **)field != NULL)
				_stFPrintf("<0x%8.8x>", *(void **)field);
			else
				_stFPrintf("<NULL>");
			_stFPrintf(" (OTHER)");
		}
		_stFPrintf("\n");
		resources++;
	}
}

void stwResourceConv__F_bool(void *field, void *value)
{
	*(int *)field = *(int *)value;
}

void stwResourceConv__F_ivalue(void *field, void *value)
{
	*(int *)field = *(int *)value;
}

void stwResourceConv__F_uivalue(void *field, void *value)
{
	*(u_int *)field = *(u_int *)value;
}

void stwResourceConv__F_cvalue(void *field, void *value)
{
	*(int *)field = *(int *)value;
}

void stwResourceConv__F_pvalue(void *field, void *value)
{
	*(int *)field = *(int *)value << 4;
}

void stwResourceConv__F_pvalue16(void *field, void *value)
{
	*(int *)field = *(int *)value;
}

void stwResourceConv__F_lvalue(void *field, void *value)
{
	*(long long *)field = *(long long *)value;
}

void stwResourceConv__F_ulvalue(void *field, void *value)
{
	*(unsigned long long *)field = *(unsigned long long *)value;
}

void stwResourceConv__F_switch(void *field, void *value)
{
	*(int *)field = *(int *)value;
}

void stwResourceConv__F_color1(void *field, void *value)
{
	*(stTcolor1 *)field = **(stTcolor1 **)value;
}

void stwResourceConv__F_color4(void *field, void *value)
{
	*(stTcolor4 *)field = **(stTcolor4 **)value;
}

void stwResourceConv__F_string_p(void *field, void *value)
{
	*(char **)field = *(char **)value;
}

void stwResourceConv__F_widget(void *field, void *value)
{
	*(stWidget *)field = *(stWidget *)value;
}

void stwResourceConv__F_proc(void *field, void *value)
{
	*(void **)field = *(void **)value;
}

/* A callback set as a resource has no client data; NULL empties the list. */
void stwResourceConv__F_callback(void *field, void *value)
{
	stwCallbackList **list = field;
	stTcallbackProc proc = *(stTcallbackProc *)value;

	if (proc == NULL)
		*list = NULL;
	else
		*list = stwCallbackList__new(*list, proc, 0, NULL);
}

void stwResourceConv__F_pointer(void *field, void *value)
{
	*(void **)field = *(void **)value;
}

void stwResourceConv__F_float(void *field, void *value)
{
	*(float *)field = *(float *)value;
}

static int compareResource(const void *a, const void *b)
{
	return ((const stwResource *)a)->id - ((const stwResource *)b)->id;
}
