/*
 * A button with two states, and what stManager and it use of each other to make radio buttons.
 */

#ifndef STTOGGLEBUTTON_H
#define STTOGGLEBUTTON_H

#include "st.h"

#ifdef __cplusplus
extern "C" {
#endif

/* stNindicatorType. */
enum {
	stIndicatorRadio, /* one of a group: turning it on turns the others off */
	stIndicatorToggle
};

extern stWidgetClass st_toggleButtonClass;

void stToggleButton_SetIndicatorType(stWidget widget, int type);
void stToggleButton_SetState(stWidget widget, int state);
int stToggleButton_GetIndicatorType(stWidget widget);
int stToggleButton_GetState(stWidget widget);

/* stManager.c: sets the state of all the toggle buttons of a manager but one. */
void stIsManager_RadioButtonOperation(stWidget widget, stWidget toggleButton, int state);

#ifdef __cplusplus
}
#endif

#endif
