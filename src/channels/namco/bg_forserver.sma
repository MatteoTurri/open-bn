// bg_forserver.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=7
// The window behind the page of the servers: asks for their state every five minutes

#include <bn>

new g_name[] = "NAMCO_BGS"; // of the window
new g_page_tag[] = "BGXML";

/* @line 24 */
main()
{
	{
		new val[3];
		if(get_tag_attr("DATA", "read_status", "val", val, 3)) {
			if(1 != atoi(val)) // the server did not answer: soon again
			{
				load_after(10000);
			}
		}
	}


	new texts[5][64]; // the state of each game
	new count = count_group_tags("TEXT", "server");



	for(new i; i < count; i++) {
		if(get_group_tag_attr("TEXT", "server", i, "text", texts[i], 64))
		{



			while(0 == wndGetScene(WND_MAIN)) {
				sleep;
			}
			SendMessageStr(wndGetScene(WND_MAIN), i, texts[i]); // the menu shows it
		}
	}


	load_after(300000);
}

// Loads this page again after a time
/* @line 60 */
load_after(ms)
{
	for(new start = tickcount(); tickcount() - start < ms; ) {
		new msg, a, b, c;
		while(0 != RecvMessage(msg, a, b, c)) // throw away the messages
		{
		}
		sleep;
	}


	new url[256]; // the page is made by the server
	if(get_tag_attr(g_page_tag, "0", "src", url, 256))
	{



		xmlLoadStart(url, g_name, "", XMLLOAD_BG);
		wait_xml_load();
	}
}
