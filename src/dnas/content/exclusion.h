/*
 * DNAS2 content module (12) exclusion-list lookup: 0 if target is in arr[0..count), 1 otherwise.
 */

#ifndef DNAS2_CONTENT_EXCLUSION_H
#define DNAS2_CONTENT_EXCLUSION_H

#include "dnas/dnas2_names.h"

int dnas2_content_not_excluded(int target, int count, const int *arr);

#endif
