/*
 * The strings: packed or unpacked, with their sizes in cells.
 */

#if defined _string_included
	#endinput
#endif
#define _string_included

#include <core>

native strcmp(const str1[], const str2[]);
native strncmp(const str1[], const str2[], count);
native getstring(const str[], maxlength);
native atoi(const str[]);
native Float:atof(const str[]);

/* @line 1:15 6:21 7:22 9:16 */
stock is_packed(const str[])
{
	return str[0] <= 0 || str[0] > 255;
}

// maxlen: cells of dest; a longer src is cut and not terminated
/* @line 1:22 6:28 7:29 9:23 */
stock copy_string(dest[], const src[], maxlen)
{
	new len = strlen(src) + 1;
	if(is_packed(src)) { len = (len + 3) / 4; }
	len = min(len, maxlen);
	for(new i; i < len; i++) { dest[i] = src[i]; }
}

#if KIT < 2
// dest stays packed or unpacked
/* @line 68 */
stock append_string(dest[], const src[], maxlen)
{
	new dest_len, src_len, i, room;
	dest_len = strlen(dest);
	src_len = strlen(src);

	if(is_packed(dest)) {
		room = maxlen * 4 - dest_len - 1;
		if(is_packed(src)) {
			for(i = 0; i < src_len && i < room; i++) {
				dest{dest_len + i} = src{i};
			}
		} else {
			for(i = 0; i < src_len && i < room; i++) {
				dest{dest_len + i} = src[i];
			}
		}
		dest{dest_len + i} = 0;
	} else {
		room = maxlen - dest_len - 1;
		if(is_packed(src)) {
			for(i = 0; i < src_len && i < room; i++) {
				dest[dest_len + i] = src{i};
			}
		} else {
			for(i = 0; i < src_len && i < room; i++) {
				dest[dest_len + i] = src[i];
			}
		}
		dest[dest_len + i] = 0;
	}

	return;
}
#else
// The same, with zeros up to the end of the last cell
/* @line 2:44 6:50 7:51 */
stock append_string(dest[], const src[], maxlen)
{
	new dest_len, src_len, i, room;
	dest_len = strlen(dest);
	src_len = strlen(src);

	if(is_packed(dest))
	{
		room = maxlen * 4 - dest_len - 1;
		if(is_packed(src)) {
			for(i = 0; i < src_len && i < room; i++)
				dest{dest_len + i} = src{i};
		}
		else {
			for(i = 0; i < src_len && i < room; i++)
				dest{dest_len + i} = src[i];
		}

		// End of the last cell

		new pad = 4 - (dest_len + i) % 4;
		for(new j; j < pad; j++) { dest{dest_len + i + j} = 0; }
	}
	else {
		room = maxlen - dest_len - 1;
		if(is_packed(src)) {
			for(i = 0; i < src_len && i < room; i++)
				dest[dest_len + i] = src{i};
		}
		else {
			for(i = 0; i < src_len && i < room; i++)
				dest[dest_len + i] = src[i];
		}

		dest[dest_len + i] = 0;
	}

	return;
}
#endif
