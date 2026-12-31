// Attributes with several numbers

#if defined _tags_included
	#endinput
#endif
#define _tags_included

/* @line 30 */
stock get_tag_floats(tag[], id[], attr[], Float:values[], count)
{
	new text[64];

	// Values stay as they are
	if(0 == get_tag_attr(tag, id, attr, text, 64)) {
		return 0;
	}
	split_floats(text, values, ',', count);

	return 1;
}

/* @line 58 */
stock get_tag_ints(tag[], id[], attr[], values[], count)
{
	new text[64];

	// Values stay as they are
	if(0 == get_tag_attr(tag, id, attr, text, 64)) {
		return 0;
	}
	split_ints(text, values, ',', count);

	return 1;
}
