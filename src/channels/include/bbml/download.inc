// The start of a download

// The kinds of download, by their element
const DOWNLOAD_CONTENT = 0; // <Download>: a file
const DOWNLOAD_GAME = 1;    // <DNAS_Download_nokey>: a game

// Opens the download page of bn; returns 1 when it does
/* @line 8:16 */
stock start_download(node)
{
	if(!node) return 0;

	new type; // DOWNLOAD_*
	{
		new name[8];
		domGetTagName(node, name, 8);
		if(0 == strcmp(name, "Download")) type = DOWNLOAD_CONTENT;
		else if(0 == strcmp(name, "DNAS_Download_nokey")) type = DOWNLOAD_GAME;
		else return 0;
	}

	if(DOWNLOAD_CONTENT == type)
	{
		new args[512];
		new value[300];

		// The arguments of the page
		value[0] = 0;
		domGetData(node, "title", value, 300);
		append_string(args, "title=", 512);
		append_string(args, value, 512);



		value[0] = 0;
		domGetData(node, "album", value, 300);
		append_string(args, ";album=", 512);
		append_string(args, value, 512);


		// The file
		value[0] = 0;
		domGetData(node, "cref", value, 300);
		if(0 == value[0])
		{
			printf("cref must be set.\n");
			return 0;
		}
		xmlMakeFullPath(value, 300);
		append_string(args, ";cref=", 512);
		append_string(args, value, 512);



		value[0] = 0;
		domGetData(node, "thumbnail_image", value, 300);
		xmlMakeFullPath(value, 300);
		append_string(args, ";thumbnail_image=", 512);
		append_string(args, value, 512);


		// The page to go to after it
		value[0] = 0;
		domGetData(node, "nextref", value, 300);


		// This one, by default
		if(0 == value[0]) xmlGetURI(value, 300);

		xmlMakeFullPath(value, 300);
		append_string(args, ";nextref=", 512);
		append_string(args, value, 512);


		xmlLoadStart("$$BUILDIN_DOWNLOAD2$$", "", args, XMLLOAD_MAIN);
		wait_xml_load();

		return 1;
	}
	if(type == DOWNLOAD_GAME)
	{
		if(0 == cdlQueAdd(node, -1)) // queued
		{
			xmlLoadStart("$$BUILDIN_DOWNLOAD$$", _, _, XMLLOAD_MAIN);
			wait_xml_load();

			return 1;
		}
	}

	return 0;
}
