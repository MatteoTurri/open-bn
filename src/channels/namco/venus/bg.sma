// venus/bg.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The window behind the page of the downloads: keeps the place of the user on the server

#include <bn>
/* @files 2 */
#include "venus_server.inc"

const MSG_MAIN_FADEOUT = -300; // from bn: the page goes away

new g_server_tag[] = "NMCSERVER"; // whether there was a place, when the page was made
new g_server_id[] = "0";
new g_status_attr[] = "moviestatus";
new g_page_tag[] = "BGXML"; // this page
new g_url[256];

/* @line 39 */
main()
{
	new movie_status = -1;
	{
		new text[16];

		if(get_tag_attr(g_server_tag, g_server_id, g_status_attr, text, 16)) {
			movie_status = atoi(text);
		}
	}





	for(;;) {
		new msg, a, b, c;
		while(0 != RecvMessage(msg, a, b, c))
		{


			// The page wants to know if the server lets it in
			if(msg == SERVER_ASK) {
				if(0 != wndGetScene(WND_MAIN))
				{


					SendMessage(wndGetScene(WND_MAIN), SERVER_ASK, movie_status, 0, 0, 0);
				}
			}
			if(msg == SERVER_SET) // another status: the server makes the page again
			{












				if(get_tag_attr(g_page_tag, "0", "src", g_url, 256))
				{


					new arg[6];
					sprintf(arg, "server_status=%d", a);

					xmlLoadStart(g_url, g_bg_name, arg, XMLLOAD_BG);
					wait_xml_load();
				}
			}

			// The page goes away
			if(msg == MSG_MAIN_FADEOUT) {
				end_download(0, 0); // NOTE: bug: its messages come back to this script, the server gets none
			}
		}

		sleep;
	}
}
