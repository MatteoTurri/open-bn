// dialog/dialog_yesno.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ KIT=8
// A question with "yes" and "no", a COMPONENT with two objects. No page of the channel has it

#include <bn>
#include "dialog/objects.inc"
#include "dialog/textures.inc"
#include "dialog/component.inc"
#include "dialog/scripts.inc"
#include "dialog/misc.inc"

const ANSWER_NO = 0;
const ANSWER_YES = 1;

public p_Cursor; // ANSWER_*

main()
{
	new obj;
	new id[32];
	clear_objects();
	clear_textures();
	if(GetArg("id", id, 32) == 1) { create_component(id, _, Self()); }
	new answer[2];
	if(GetArg("default", answer, 2) == 1) { // the first answer is the bright one
		if(0 == strcmp(answer, "no")) {
			p_Cursor = ANSWER_NO;
			if(0 != (obj = find_object("yes"))) { SetColor(obj, 0.35, 0.35, 0.35, 1.0); }
			if(0 != (obj = find_object("no"))) { SetColor(obj, 1.0, 1.0, 1.0, 1.0); }
		}
		if(0 == strcmp(answer, "yes")) {
			p_Cursor = ANSWER_YES;
			if(0 != (obj = find_object("no"))) { SetColor(obj, 0.35, 0.35, 0.35, 1.0); }
			if(0 != (obj = find_object("yes"))) { SetColor(obj, 1.0, 1.0, 1.0, 1.0); }
		}
	}
	for(;;) {
		new pressed;
		PadState(_, pressed, _, _, -1);
		if(pressed & PAD_RIGHT && p_Cursor == ANSWER_YES) { // to "no"
			p_Cursor = ANSWER_NO;
			play_note("konami_se", "select");
			if(0 != (obj = find_object("yes"))) {
				AnimColor(obj, 0.35, 0.35, 0.35, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			}
			if(0 != (obj = find_object("no"))) { AnimColor(obj, 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR); }
		}
		if(pressed & PAD_LEFT && ANSWER_NO == p_Cursor) { // to "yes"
			p_Cursor = ANSWER_YES;
			play_note("konami_se", "select");
			if(0 != (obj = find_object("no"))) {
				AnimColor(obj, 0.35, 0.35, 0.35, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			}
			if(0 != (obj = find_object("yes"))) { AnimColor(obj, 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR); }
		}
		sleep;
	}
	return;
}
