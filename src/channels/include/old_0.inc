/*
 * The attributes of the elements, in xml.inc for versions 6 to 8, and other names of functions.
 */

#if KIT < 6 || KIT >= 9 // the others have these in xml.inc

#if KIT < 4
// Attribute of the element with that id
/* @line 11 */
stock get_tag_attr(tag[], id[], attr[], value[], maxlen)
{
	if(0 == tag[0] || 0 == id[0]) { return 0; }

	new node = domFindTag(domRoot(), tag, id, 0);
	if(node)
	{
		return domGetData(node, attr, value, maxlen);
	}
	return 0;
}
#else
// Attribute of the element with that id; "src" and "href" become absolute
/* @line 13 */
stock get_tag_attr(tag[], id[], attr[], value[], maxlen)
{
	if(0 == tag[0] || 0 == id[0]) { return 0; }

	new node = domFindTag(domRoot(), tag, id, 0);
	if(node)
	{
		new found = domGetData(node, attr, value, maxlen);


		if(0 == strcmp(attr, "src") || 0 == strcmp(attr, "href"))
		{
			xmlMakeFullPath(value, maxlen);
		}

		return found;
	}
	return 0;
}
#endif

// Elements with that "group"
/* @line 35 */
stock count_group_tags(tag[], group[])
{
	new count;
	new dom_root = domRoot();
	for(new node = domFirstChild(dom_root, tag); node; node = domNext(node, tag))
	{
		new name[64];
		domGetData(node, "group", name, 64);
		if(0 == strcmp(name, group))
		{
			count++;
		}
	}
	return count;
}

// Attribute of element index of the group
/* @line 53 */
stock get_group_tag_attr(tag[], group[], index, attr[], value[], maxlen)
{
	new count;
	new dom_root = domRoot();
	for(new node = domFirstChild(dom_root, tag); node; node = domNext(node, tag))
	{
		new name[64];
		domGetData(node, "group", name, 64);

		if(0 == strcmp(name, group))
		{
			if(count == index)
			{
#if KIT < 4
				return domGetData(node, attr, value, maxlen);
#else
				new found = domGetData(node, attr, value, maxlen);


				if(0 == strcmp(attr, "src") || 0 == strcmp(attr, "href"))
				{
					xmlMakeFullPath(value, maxlen);
				}

				return found;
#endif
			}
			count++;
		}
	}
	return 0;
}

// Reads the text, 0 without the element. The names are the original ones
/* @line 84 ranking:90 */
stock xmlGetText(tagname[], id[], value[], bufsize)
{
	if(0 == tagname[0] || 0 == id[0]) { return 0; }

	new tag = domFindTag(domRoot(), tagname, id, 0);
	if(tag)
	{
#if KIT < 4
		return domGetData(tag, _, value, bufsize);
#else
		return domGetData(tag, "", value, bufsize);
#endif
	}
	return 0;
}
#endif

#if KIT < 7 || KIT >= 9
// TM2 images, now decoded like the others
/* @line 1:201 6:121 9:201 */
stock start_tm2_decode(url[])
{
	return imgDecStart(url, 0, 0, -1, 100, 0);
}

// IMG_DONE or IMG_FAILED
/* @line 1:207 6:127 9:207 */
stock wait_tm2_decode()
{
	return wait_image_decode();
}

/* @line 1:214 6:134 9:214 */
stock create_null(parent)
{
	return CreateNull(parent);
}
#endif
