// The elements of the page

#if defined _ikuneko_page_included
	#endinput
#endif
#define _ikuneko_page_included

new g_page; // its root

stock init_page()
{
	g_page = domRoot();
}

// Bytes of a character, from its first one
stock utf8_size(first)
{
	if(first < 128) return 1;
	if(first < 224) return 2;
	if(first < 240) return 3;
	if(first < 248) return 4;
	if(first < 252) return 5;
	return 6;
}

// The first element of that name, or the one after tag; 0 is the page
stock find_tag(parent, &tag, name[], id[] = "")
{
	new tag_id[4];
	if(0 == tag) {
		tag = domFindTag(0 == parent ? g_page : parent, name, _, 0);
	} else {
		tag = domNext(tag, name);
	}

	// Goes on until the id is that one
	if(0 != tag && 0 != strcmp(id, "")) {
		for(;;) {
			if(domGetData(tag, "id", tag_id, 4) == 1) {
				if(0 == strcmp(id, tag_id)) break;
			}
			if(0 == (tag = domNext(tag, name))) break;
		}
	}
	return 0 != tag ? 1 : 0;
}

// The same for elements of any name
stock next_tag(name[], parent, &tag, maxlen)
{
	if(0 == tag) {
		tag = domFindTag(0 == parent ? g_page : parent, "", _, 0);
	} else {
		tag = domNext(tag, "");
	}
	if(0 == tag) {
		copy_string(name, "", maxlen);
		return 0;
	}
	domGetTagName(tag, name, maxlen);
	return 1;
}

stock get_tag_data(value[], tag, name[], maxlen)
{
	return domGetData(tag, name, value, maxlen);
}

stock get_text(text[], tag, maxlen)
{
	return domGetData(tag, "", text, maxlen);
}
