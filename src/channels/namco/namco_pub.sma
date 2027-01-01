// namco_pub.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The sounds of the first page

#define WITH_WND_VAR
#include <bn>
#include "bgm.inc"

// Loads the sounds of the page, when it asks
/* @line 14 */
public scSoundInit()
{
	for(;;) {
		new msg, a;

		if(RecvMessage(msg, a)) {
			if(msg == TAG("SND")) {
				if(a == TAG("JIN")) // jingle: at the opening
				{
					play_se(SE_JINGLE, SE_VOLUME); // the jingle is one of the effects

					load_sounds();
					break;
				} else if(a == TAG("INT")) // init: without the opening
				{
					load_sounds();
					break;
				}
			}
		}
		sleep;
	}
	Abort(Self());
}
