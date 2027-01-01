// The page of the downloads

#if defined _download_included
	#endinput
#endif
#define _download_included

// With the attributes of a DOWNLOAD element; 0 without its "cref"
/* @line 14 */
stock open_download(node)
{
	new arg[128];
	new value[128];


	value[0] = 0;
	domGetData(node, "title", value, 128);
	append_string(arg, "title=", 128);
	append_string(arg, value, 128);



	value[0] = 0;
	domGetData(node, "album", value, 128);
	append_string(arg, ";album=", 128);
	append_string(arg, value, 128);



	value[0] = 0;
	domGetData(node, "cref", value, 128); // what to download
	if(0 == value[0])
	{
		printf("cref must be set.\n");
		return 0;
	}
	xmlMakeFullPath(value, 128);
	append_string(arg, ";cref=", 128);
	append_string(arg, value, 128);



	value[0] = 0;
	domGetData(node, "thumbnail_image", value, 128);
	xmlMakeFullPath(value, 128);
	append_string(arg, ";thumbnail_image=", 128);
	append_string(arg, value, 128);



	value[0] = 0;
	domGetData(node, "nextref", value, 128); // where to go after it: this page, without the attribute



	if(0 == value[0]) { xmlGetURI(value, 128); }

	xmlMakeFullPath(value, 128);
	append_string(arg, ";nextref=", 128);
	append_string(arg, value, 128);


	xmlLoadStart("$$BUILDIN_DOWNLOAD2$$", "", arg, XMLLOAD_MAIN);
	wait_xml_load();

	return 1;
}
