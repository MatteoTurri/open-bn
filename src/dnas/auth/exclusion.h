/*
 * DNAS2 auth module (11) exclusion-list lookup: 0 if target is in arr[0..count), 1 otherwise.
 */

#ifndef DNAS2_AUTH_EXCLUSION_H
#define DNAS2_AUTH_EXCLUSION_H

#include "dnas/dnas2_names.h"

int dnas2_auth_not_excluded(int target, int count, const int *arr);

#endif
