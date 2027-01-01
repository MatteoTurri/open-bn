// A box with an image: the script dialogbox

#if defined _dialog_included
	#endinput
#endif
#define _dialog_included

new g_dialog_box;

// Until it is closed
/* @line 38 */
stock show_dialog_box(image[], label[], label_y[])
{
	if(!IsValidObject(g_dialog_box)) {
		g_dialog_box = CreateNull(Disp2D(0)); // the first time
		AttachScript(g_dialog_box, _, "dialogbox");
	}

	// One message, one answer
	SendMessage(g_dialog_box, TAG("INIT"), Self(), 0, 0, 0);
	wait_message(TAG("RECV"));
	// The place of the text
	SendMessageStr(g_dialog_box, TAG("POSY"), label_y);
	wait_message(TAG("RECV"));
	// The text
	SendMessageStr(g_dialog_box, TAG("STRI"), label);
	wait_message(TAG("RECV"));
	// The image: it opens
	SendMessageStr(g_dialog_box, TAG("OPEN"), image);
	wait_message(TAG("RECV")); // it was closed
}
