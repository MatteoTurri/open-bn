// common/textarea.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=9
// The scripts of the lines of a text area

#include <bn>
/* @files 1 */
#include "focus.inc"
#include "terminate.inc"

public Float:target_y = -1.0; // not read

// Draws a text on its object
/* @line 26 */
public StrTexDecWait()
{
	new arg[64];
	new text[64];
	new font_size;
	new align;
	new Float:y, Float:x, Float:z;
	new Float:tex_w;


	new Float:max_w;
	{



		new msg;
		RecvMessageStr(msg, text, 64); // the text comes with a message


		if(msg != TAG("TEXT")) {
			terminate();
		}
	}
	// The rest with the arguments
	GetArg("fontsize", arg, 64);
	font_size = atoi(arg);
	GetArg("align", arg, 64);
	align = atoi(arg);


	GetArg("width", arg, 64);
	max_w = atof(arg);



	imgDecStringStart(text, font_size, 64, 64, 640);
	if(IMG_DONE != wait_image_decode()) {
		terminate();
	}

	SetTexture(Self(), imgTexID(), 0, -1);


	tex_w = float(imgTexWidth());


	// A text that is too long gets narrower
	if(tex_w > max_w) { tex_w = max_w; }



	SetLocalScale(Self(), tex_w, float(imgTexHeight()), 1.0);

	// The line begins at 0
	GetPos(Self(), x, y, z, 0);


	if(ALIGN_LEFT == align) {
		x = tex_w / 2.0;
	} else if(align == ALIGN_CENTER) {
		x = 0.0;
	}

	SetPos(Self(), x, y, z, 0);

	// No script on the object: its text is there
	Abort(Self());
}

// Moves the focus, once the script of the new object has ended
/* @line 100 */
public SetFocusDecWait()
{
	new arg[64];
	new focus_obj;
	new target;
	new Float:move_time = 150.0;
	new smooth = 1;


	GetArg("focus", arg, 64);
	focus_obj = atoi(arg);

	GetArg("focused", arg, 64);
	target = atoi(arg);

	if(GetArg("move_time", arg, 64)) {
		move_time = atof(arg);
	}
	if(GetArg("smooth", arg, 64)) {
		if(!strcmp(arg, "true")) {
			smooth = 1;
		} else {
			smooth = 0;
		}
	}
	while(SCRIPT_NONE != ScriptState(target)) { // its text is not there yet
		sleep;
	}

	set_focus(focus_obj, target, 0, 0.5, 60.0, 60.0, move_time, smooth, 1);

	// The object can have another script
	Abort(Self());
}
