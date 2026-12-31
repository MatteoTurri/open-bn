// gui/focus.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The frame of the focus, which moves onto the object in focused and pulses there

#include <bn>
#pragma dynamic 128

public focused; // the object, 0 for none
public class; // "LABL": the text of a label
public Float:zoffs; // nearer than the object
public Float:sharpness = 0.5; // margin of the corners
public Float:offs_width = 60.0; // added to its size
public Float:offs_height = 60.0;
new Float:g_shrink_time = 75.0; // first half of a move, in ms
new Float:g_grow_time = 75.0; // second half
new Float:g_shrunk_size = 50.0; // halfway
new Float:g_base_alpha = 0.4;
new Float:g_floating_alpha; // not seen: always 0, as the next
new Float:g_moving_alpha;

/* @line 23 */
main()
{
	{
		new Float:frame_margins[4] = {0.2, 0.2, 0.2, 0.2};
		SetOptionP(Self(), TAG("MGN"), frame_margins);

		new Float:tex_margins[4] = {0.5, 0.5, 0.5, 0.5};
		SetOptionP(Self(), TAG("MGNT"), tex_margins);
	}

	SetColor(Self(), 1.0, 1.0, 1.0, 0.0);

	new animator = CreateNull(Self());
	Hide(animator); HideChildren(animator);

	new margin_obj = CreateNull(Self()); // keeps the corners
	Hide(margin_obj); HideChildren(margin_obj);













	// Wait for the first object
	while(!focused) { sleep; }
	place_on_focused();
	sleep;


	AttachScript(animator, "idle");
	AttachScript(margin_obj, "margin");
	SetPubVar(animator, "class", class);

	new last_focused = -1;

	for(;;) {
		new msg;
		while(RecvMessage(msg))
		{
			if(msg == TAG("KILL")) { // shrinks, fades out and ends
				AnimScale(Self(), 10.0, 10.0, 10.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(Self(), 1.0, 1.0, 1.0, 0.0, 1200.0, 0.0, ANIM_FUNC_ANGULER);



				wait_ms(1200);
				Destroy(Self());
			}
		}

		if(focused != last_focused)
		{
			if(focused) {
				new Float:pos[3];
				get_focus_pos(focused, pos[0], pos[1], pos[2]);



				AnimMoveHermite(Self(), pos[0], pos[1], pos[2], g_shrink_time + g_grow_time, 0.0,
						ANIM_FUNC_ANGULER, 0.2);



				if(class == TAG("LABL")) {
					AttachScript(animator, "move_to_label");
					SetPubVar(animator, "class", class);
				} else {
					AttachScript(animator, "move_to");
					SetPubVar(animator, "class", class);
				}
			} else {
				AttachScript(animator, "floating");
			}
		}
		last_focused = focused;


		if(focused) { // follow it
			new Float:mod_pos[3];
			get_focus_pos(focused, mod_pos[0], mod_pos[1], mod_pos[2]);
			AnimModMove(Self(), mod_pos[0], mod_pos[1], mod_pos[2]);
		}
		sleep;
	}
}

// Center of the object, or of the text of a label
/* @line 116 */
get_focus_pos(target, &Float:x, &Float:y, &Float:z)
{
	if(!target) { return -1; }

	if(class == TAG("LABL")) {
		new Float:rect[4];
		get_text_rect(target, rect[0], rect[1], rect[2], rect[3]);



		GetOffPos(target, x, y, z, rect[0] + rect[2] / 2.0, rect[1] - rect[3] / 2.0, zoffs, Scene(0));
	}
	else
	{





		GetOffPos(target, x, y, z, 0.0, 0.0, zoffs, Scene(0));
	}




	return 0;
}

// The text of a label in pixels, scaled; huge while it is not laid out
/* @line 144 */
get_text_rect(target, &Float:x, &Float:y, &Float:width, &Float:height)
{
	if(!target) { return; }
	new rect[5];



	GetOptionP(target, TAG("RECT"), rect, 5);
	if(!rect[0]) { // NOTE: bug: the bits of a Float are taken as a number
		rect[1] = g_shrunk_size;
		rect[2] = g_shrunk_size;
		rect[3] = g_shrunk_size;
		rect[4] = g_shrunk_size;
	}





	x = float(rect[1]) / 64.0; // in 1/64 of a pixel
	y = float(rect[2]) / 64.0;
	width = float(rect[3]) / 64.0;
	height = float(rect[4]) / 64.0;


	new Float:scale[3];
	get_total_scale(target, scale[0], scale[1], scale[2]);
	x = x * scale[0];
	y = y * scale[1];
	width = width * scale[0];
	height = height * scale[1];
}

// The corners keep their shape
/* @line 178 */
public margin()
{
	for(;;) {
		new Float:sharp = GetPubVar(Parent(0), "sharpness");

		new Float:scale[3];
		GetScale(Parent(0), scale[0], scale[1], scale[2]);

		new Float:margins[4];

		if(scale[0] > scale[1]) { // wider than high
			margins[0] = margins[1] = sharp * scale[1] / scale[0];
			margins[2] = margins[3] = sharp;
		} else {
			margins[2] = margins[3] = sharp * scale[0] / scale[1];
			margins[0] = margins[1] = sharp;
		}
		SetOptionP(Parent(0), TAG("MGN"), margins);

		sleep;
	}
}

// Pulses on the object
/* @line 206 */
public idle()
{
	new bright = 1;
	wait_ms(200); // when it has arrived

	for(;;)
	{
		if(ANIM_DONE == AnimGetState(Parent(0), ANIM_COLOR)) { // darker, then brighter
			if(bright) {
				bright = 0;
				AnimColor(Parent(0), 1.0, 1.0, 1.0, 0.8 * g_base_alpha, 1200.0, 0.0, ANIM_FUNC_ANGULER);
			}
			else
			{


				bright = 1;
				AnimColor(Parent(0), 1.0, 1.0, 1.0, 1.2 * g_base_alpha, 1200.0, 0.0, ANIM_FUNC_ANGULER);
			}
		}





		if(focused && class == TAG("LABL")) { // never reached: focused is 0 in this copy
			new Float:rect[4];
			get_text_rect(focused, rect[0], rect[1], rect[2], rect[3]);



			AnimModScale(Parent(0), rect[2] + offs_width, rect[3] + offs_height, 1.0);
		}




		sleep;
	}
}

new g_label_class[] = "LABL";

// It drifts, small and not seen
/* @line 248 */
public floating()
{
	AnimScale(Parent(0), 20.0, 20.0, 20.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(Parent(0), 1.0, 1.0, 1.0, g_floating_alpha, 100.0, 0.0, ANIM_FUNC_LINEAR);

	new Float:pos[3];
	new Float:home[3];
	new Float:velocity[3];

	GetPos(Parent(0), pos[0], pos[1], pos[2], 0); // around this point

	home[0] = pos[0];
	home[1] = pos[1];
	home[2] = pos[2];

	velocity[0] = float(random(15)) / 10.0; // the first push
	velocity[1] = float(random(15)) / 10.0;
	velocity[2] = float(random(15)) / 10.0;

	for(;;) {
		if(home[0] > pos[0]) { // always back towards it
			velocity[0] += 0.01;
		} else {
			velocity[0] -= 0.01;
		}
		if(home[1] > pos[1]) {
			velocity[1] += 0.01;
		} else {
			velocity[1] -= 0.01;
		}
		if(home[2] > pos[2]) {
			velocity[2] += 0.01;
		} else {
			velocity[2] -= 0.01;
		}
		pos[0] += velocity[0];
		pos[1] += velocity[1];
		pos[2] += velocity[2];

		AnimMoveLine(Parent(0), pos[0], pos[1], pos[2], 100.0, 0.0, ANIM_FUNC_LINEAR);

		sleep;
	}
}

// The first time, without a move
/* @line 293 */
place_on_focused()
{
	new Float:pos[3];
	new Float:angles[3];

	if(class == TAG(g_label_class))
	{
		get_focus_pos(focused, pos[0], pos[1], pos[2]);
		SetPos(Self(), pos[0], pos[1], pos[2], 0);


		GetRot(focused, angles[0], angles[1], angles[2], Parent(0), 0); // as it is turned
		SetRot(Self(), angles[0], angles[1], angles[2], 0, 0);


		new Float:rect[4]; // around the text
		get_text_rect(focused, rect[0], rect[1], rect[2], rect[3]);



		SetScale(Self(), rect[2] + offs_width, rect[3] + offs_height, 1.0);






		AnimColor(Self(), 1.0, 1.0, 1.0, g_base_alpha, 100.0, 0.0, ANIM_FUNC_LINEAR);
	}
	else
	{


		get_focus_pos(focused, pos[0], pos[1], pos[2]);
		SetPos(Self(), pos[0], pos[1], pos[2], 0);


		GetRot(focused, angles[0], angles[1], angles[2], Parent(0), 0); // as it is turned
		SetRot(Self(), angles[0], angles[1], angles[2], 0, 0);


		new Float:size[3]; // around the object
		get_total_scale(focused, size[0], size[1], size[2]);
		SetScale(Self(), size[0] + offs_width, size[1] + offs_height, 1.0);






		AnimColor(Self(), 1.0, 1.0, 1.0, g_base_alpha, 100.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

// Shrinks on the way, grows on the object
/* @line 348 */
public move_to()
{
	new target = GetPubVar(Parent(0), "focused");
	new Float:more_width = GetPubVar(Parent(0), "offs_width");
	new Float:more_height = GetPubVar(Parent(0), "offs_height");


	new Float:angles[3]; // as the object is turned
	GetRot(target, angles[0], angles[1], angles[2], Parent(Parent(0)), 0);
	AnimRotate(Parent(0), angles[0], angles[1], angles[2], g_shrink_time + g_grow_time, 0.0, ANIM_FUNC_LINEAR, 0);

	// Small on the way
	AnimScale(Parent(0), g_shrunk_size, g_shrunk_size, 1.0, g_shrink_time, 0.0, ANIM_FUNC_ANGULER);





	AnimColor(Parent(0), 1.0, 1.0, 1.0, g_moving_alpha, g_shrink_time, 0.0, ANIM_FUNC_ANGULER);





	// Halfway
	wait_ms(floatround(g_shrink_time, 0));

	new Float:size[3]; // as large as the object
	get_total_scale(target, size[0], size[1], size[2]);
	AnimScale(Parent(0), size[0] + more_width, size[1] + more_height, 1.0, g_grow_time, 0.0, ANIM_FUNC_ANGULER);







	AnimColor(Parent(0), 1.0, 1.0, 1.0, 1.2 * g_base_alpha, g_grow_time, 0.0, ANIM_FUNC_ANGULER);






	wait_ms(floatround(g_grow_time, 0));

	AttachScript(Self(), "idle"); // then it pulses there
}

// The same, onto the text of a label
/* @line 398 */
public move_to_label()
{
	new target = GetPubVar(Parent(0), "focused");
	new Float:more_width = GetPubVar(Parent(0), "offs_width");
	new Float:more_height = GetPubVar(Parent(0), "offs_height");


	new Float:angles[3]; // as the object is turned
	GetRot(target, angles[0], angles[1], angles[2], Parent(Parent(0)), 0);
	AnimRotate(Parent(0), angles[0], angles[1], angles[2], g_shrink_time + g_grow_time, 0.0, ANIM_FUNC_LINEAR, 0);

	// Small on the way
	AnimScale(Parent(0), g_shrunk_size, g_shrunk_size, 1.0, g_shrink_time, 0.0, ANIM_FUNC_ANGULER);





	AnimColor(Parent(0), 1.0, 1.0, 1.0, g_moving_alpha, g_shrink_time, 0.0, ANIM_FUNC_ANGULER);





	// Halfway
	wait_ms(floatround(g_shrink_time, 0));


	new Float:rect[4]; // as large as the text
	get_text_rect(target, rect[0], rect[1], rect[2], rect[3]);




	AnimScale(Parent(0), rect[2] + more_width, rect[3] + more_height, 1.0, g_grow_time, 0.0, ANIM_FUNC_ANGULER);







	AnimColor(Parent(0), 1.0, 1.0, 1.0, 1.2 * g_base_alpha, g_grow_time, 0.0, ANIM_FUNC_ANGULER);





	wait_ms(floatround(g_grow_time, 0));

	AttachScript(Self(), "idle"); // then it pulses there
}

// Scale times local scale
/* @line 451 */
get_total_scale(target, &Float:x, &Float:y, &Float:z)
{
	new Float:scale[3];
	new Float:local_scale[3];
	GetScale(target, scale[0], scale[1], scale[2]);
	GetLocalScale(target, local_scale[0], local_scale[1], local_scale[2]);

	x = scale[0] * local_scale[0];
	y = scale[1] * local_scale[1];
	z = scale[2] * local_scale[2];
}
