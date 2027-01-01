// To the page of the downloads

#if defined _download_included
	#endinput
#endif
#define _download_included

// With the attributes of a Download element; 0 without its "cref"
/* @line 8 */
stock open_download(node)
{
	new arg[512];
	new value[300];



	value[0] = 0;
	domGetData(node, "title", value, 300);
	append_string(arg, "title=", 512);
	append_string(arg, value, 512);



	value[0] = 0;
	domGetData(node, "album", value, 300);
	append_string(arg, ";album=", 512);
	append_string(arg, value, 512);



	value[0] = 0;
	domGetData(node, "cref", value, 300); // what to download
	if(0 == value[0])
	{
		printf("cref must be set.\n");
		return 0;
	}
	xmlMakeFullPath(value, 300);
	append_string(arg, ";cref=", 512);
	append_string(arg, value, 512);



	value[0] = 0;
	domGetData(node, "thumbnail_image", value, 300);
	xmlMakeFullPath(value, 300);
	append_string(arg, ";thumbnail_image=", 512);
	append_string(arg, value, 512);



	value[0] = 0;
	domGetData(node, "nextref", value, 300); // where to go after it: this page, without the attribute



	if(0 == value[0]) { xmlGetURI(value, 300); }

	xmlMakeFullPath(value, 300);
	append_string(arg, ";nextref=", 512);
	append_string(arg, value, 512);


	xmlLoadStart("$$BUILDIN_DOWNLOAD2$$", "", arg, XMLLOAD_MAIN);
	wait_xml_load();


	return 1;
}
