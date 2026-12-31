/*
 * The loads of the pages, and the attributes of their elements.
 */

#if KIT >= 6 && KIT < 9
#include "dom.inc"
#endif

// Window of the new page
const XMLLOAD_MAIN = 0;
const XMLLOAD_BG = 1;
const XMLLOAD_MODAL = 2; // not for a window from the network

// Results of xmlLoadSync, given once
const XML_BUSY = 0;
const XML_DONE = 1;
const XML_FAILED = -1; // or no load

// Kinds of POST body
const XMLPOST_STRING = 0;
const XMLPOST_FORM = 1; // a string
const XMLPOST_DATA = 2; // bytes

// POST body of the next load
#if KIT == 5 || KIT == 6 // pages of version 1.0
native xmlLoadSetPost(const data[], escaped);
#else
native xmlLoadSetPost(kind, const data[], byte_count);
#endif
// target: XMLLOAD_*; name: of the window
native xmlLoadStart(const url[], const name[] = "", const arg[] = "", target);
native xmlLoadSync();
native xmlGetURI(uri[], maxlength);
#if KIT >= 5
// 1 when the page has the cookie
native GetCookie(const name[], value[], maxlength);
// "name=value"
native SetCookie(const cookie[]);
#endif
// From the page of this window
native xmlMakeFullPath(path[], maxlength);

// XML_DONE or XML_FAILED
/* @line 3:29 6:36 7:43 8:56 9:52 */
stock wait_xml_load()
{
	new status;

	for(;;) {
		status = xmlLoadSync();
		if(XML_BUSY != status) { return status; }
		sleep;
	}

	return 0;
}

// The way back to the top menu of PSBBN
/* @line 4:44 6:51 7:58 8:71 */
stock load_top_menu()
	return xmlLoadStart("$$BUILDIN_TOPMENU$$", _, _, XMLLOAD_MAIN);

#if KIT < 6
// To the page of the downloads
/* @line 4:47 */
stock load_download_page()
	return xmlLoadStart("$$BUILDIN_DOWNLOAD$$", _, _, XMLLOAD_MAIN);
#endif

#if KIT >= 6 && KIT < 9 // old_0.inc has these in the others
// Attribute of the element with that id; "src" and "href" become absolute
/* @line 6:55 7:62 8:75 */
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

// Elements with that "group"
/* @line 6:75 7:82 8:95 */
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
/* @line 6:91 7:98 8:111 */
stock get_group_tag_attr(tag[], group[], index, attr[], value[], maxlen)
{
	new count;
	new dom_root = domRoot();
	new node = domFirstChild(dom_root, tag);
	for(; node; node = domNext(node, tag))
	{
		new name[64];
		domGetData(node, "group", name, 64);

		if(0 == strcmp(name, group))
		{
			if(count == index)
			{
				new found = domGetData(node, attr, value, maxlen);


				if(0 == strcmp(attr, "src") || 0 == strcmp(attr, "href"))
				{
					xmlMakeFullPath(value, maxlen);
				}

				return found;
			}
			count++;
		}
	}
	return 0;
}

// Reads the text, 0 without the element. The names are the original ones
/* @line 6:121 7:128 8:141 */
stock xmlGetText(tagname[], id[], value[], bufsize)
{
	if(0 == tagname[0] || 0 == id[0]) return 0;

	new tag = domFindTag(domRoot(), tagname, id, 0);
	if(tag)
	{
		return domGetData(tag, "", value, bufsize);
	}
	return 0;
}
#endif
