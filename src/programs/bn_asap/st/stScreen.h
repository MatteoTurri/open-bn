/*
 * The screen for a program that has only ST: opens and closes the fw framework (stScreen.c).
 */

#ifndef STSCREEN_H
#define STSCREEN_H

void stScreen__Init(void);
void stScreen__SyncV(void);
void stScreen__WaitDma(void);
void stScreen__Terminate(void);

#endif
