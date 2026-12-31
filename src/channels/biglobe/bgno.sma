// bgno.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The window behind the portal (bgno.xml), which stays between its pages

#include <bn>
#pragma dynamic 2000
#include "common.inc"

const VALUE_MAX = 9;

new g_values[VALUE_MAX]; // of the pages: "VSET" and "VGET"

/* @line 40 */
main()
{
	SetPos(Camera(0), 0.0, 0.0, 300.0, 0);
	LookAt(Camera(0), Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);


	new plane;

	plane = CreateNull(Disp2D(0));
	SetPos(plane, 320.0, 224.0, 0.0, 0); // in the middle
	AttachScript(plane, _, "parts1");
	SetPubVar(plane, "manager", Self());



	// Loaded
	read_until(TAG("BGRD"));
	SendMessage(wndGetScene(WND_MAIN), TAG("BGOK"), 0, 0, 0, 0);
	SendMessage(plane, TAG("STRT"), 500.0, 0, 0, 0);

	for(;;) {
		new msg, a, b, c;
		while(RecvMessage(msg, a, b, c)) {
			if(msg == TAG("RELS")) { // the page wants another window
				SendMessage(plane, TAG("FADE"), 0, 800.0, 0, 0);
				wait_frames(60);
				SendMessage(wndGetScene(WND_MAIN), TAG("DEAD"), 0, 0, 0, 0);
				Destroy(Self());
			}
			else if(msg == TAG("WHO")) // type of the window
			{
				SendMessage(wndGetScene(WND_MAIN), TAG("IAM"), 3, 0, 0, 0);
			}
			else if(msg == TAG("CHLD")) // how many parts; never sent
			{
				SendMessage(wndGetScene(WND_MAIN), TAG("CNUM"), 1, 0, 0, 0);
			}
			else if(msg == TAG("VSET")) // number, value; never sent
			{
				if(a >= 0 && a < VALUE_MAX)
				{
					g_values[a] = b;
				}
			}
			else if(msg == TAG("VGET")) // number; never sent
			{
				if(a >= 0 && a < VALUE_MAX)
				{
					SendMessage(wndGetScene(WND_MAIN), TAG("VVAL"), g_values[a], 0, 0, 0);
				}
				else
				{

					SendMessage(wndGetScene(WND_MAIN), TAG("VVAL"), -1, 0, 0, 0);
				}
			}
		}



		sleep;
	}
}
