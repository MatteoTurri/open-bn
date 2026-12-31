/*
 * A copy of a string in the memory of the drawing layer.
 */

#include <string.h>
#include "std.h"

char *_stdStrdup(const char *s)
{
	int size = strlen(s) + 1;
	char *copy = _stdMalloc(size);

	if (copy == NULL)
		return NULL;
	memcpy(copy, s, size);
	return copy;
}
