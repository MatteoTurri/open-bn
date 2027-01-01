// common/focus.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=9
// The frame of the focus, which moves onto the object in focused and pulses there

#include <bn>
#pragma dynamic 128

// What the frame does
const ANIMATION_STAY = 0;
const ANIMATION_FLOAT = 1; // no object
const ANIMATION_MOVE = 2;
const ANIMATION_MOVE_LABEL = 3;

public focused; // the object, 0 for none
public class; // "LABL": the text of a label
public Float:zoffs; // nearer than the object
public Float:sharpness = 0.5; // margin of the corners
public Float:offs_width = 60.0; // added to its size
public Float:offs_height = 60.0;
public smooth = 1; // 0: goes there at once
public Float:move_time = 150.0; // in ms
public blink = 1; // it pulses
new Float:g_shrunk_size = 50.0; // halfway
new Float:g_base_alpha = 0.4;
new Float:g_floating_alpha; // not seen: always 0, as the next
new Float:g_moving_alpha;
new Float:g_still_height = 0.7; // without blink

/* @line 43 */
main()
{
	{
		new Float:frame_margins[4] = {0.2, 0.2, 0.2, 0.2};
		SetOptionP(Self(), TAG("MGN"), frame_margins, 4);

		new Float:tex_margins[4] = {0.5, 0.5, 0.5, 0.5};
		SetOptionP(Self(), TAG("MGNT"), tex_margins, 4);
	}

	SetColor(Self(), 1.0, 1.0, 1.0, 0.0);

	new animator = CreateNull(Self());
	Hide(animator); HideChildren(animator);

	new margin_obj = CreateNull(Self()); // keeps the corners
	Hide(margin_obj); HideChildren(margin_obj);


	// Wait for the first object
	while(!focused) { sleep; }
	place_on(1, Self(), focused, 100.0);
	sleep;


	AttachScript(animator, "animation_main");
	SetPubVar(animator, "class", class);
	SetPubVar(animator, "animation_switch", 1);
	SetPubVar(animator, "animation_mode", ANIMATION_STAY);

	AttachScript(margin_obj, "margin");

	new last_focused = -1;

	for(;;)
	{
		new msg;
		while(RecvMessage(msg))
		{
			if(msg == TAG("KILL")) // shrinks, fades out and ends
			{

				Destroy(animator);
				Destroy(margin_obj);

				AnimScale(Self(), 10.0, 10.0, 10.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(Self(), 1.0, 1.0, 1.0, 0.0, 1200.0, 0.0, ANIM_FUNC_ANGULER);
				wait_ms(1200);

				Destroy(Self());
			}
		}

		if(focused != last_focused)
		{

			if(focused)
			{
				new Float:pos[3];
				get_focus_pos(focused, pos[0], pos[1], pos[2]);

				AnimMoveHermite(Self(), pos[0], pos[1], pos[2], move_time, 0.0, ANIM_FUNC_ANGULER, 0.2);




				SetPubVar(animator, "class", class);
				SetPubVar(animator, "animation_mode", class == TAG("LABL") ? ANIMATION_MOVE_LABEL : ANIMATION_MOVE);
			}
			else
			{

				SetPubVar(animator, "animation_mode", ANIMATION_FLOAT);
			}



			SetPubVar(animator, "animation_switch", 1);
		}


		last_focused = focused;



		if(focused) // follow it
		{
			new Float:pos[3];
			get_focus_pos(focused, pos[0], pos[1], pos[2]);
			AnimModMove(Self(), pos[0], pos[1], pos[2]);
		}

		sleep;
	}
}

/* @line 138 */
Float:absolute(Float:x)
{
	return x > 0.0 ? x : -x;
}

// Center of the object, or of the text of a label
/* @line 142 */
get_focus_pos(target, &Float:x, &Float:y, &Float:z)
{
	if(!target) { return -1; }

	if(class != TAG(""))
	{
		new Float:rect[4];
		get_text_rect(target, rect[0], rect[1], rect[2], rect[3]);


		if(class == TAG("LABL")) // other classes leave the point as it was
		{
			GetOffPos(target, x, y, z, rect[0] + rect[2] / 2.0, -absolute(rect[1]) + rect[3] / 2.0, zoffs, Scene(0));
		}
	}
	else
	{










		GetOffPos(target, x, y, z, 0.0, 0.0, zoffs, Scene(0));
	}

	return 0;
}

// The text of a label in pixels, scaled
/* @line 176 */
get_text_rect(target, &Float:x, &Float:y, &Float:width, &Float:height)
{
	if(!target) { return; }
	new rect[5];






	GetOptionP(target, TAG("RECT"), rect, 5);
	if(!rect[0]) { // the text is not laid out yet
		rect[1] = 0; // redundant as written, as the next three
		rect[2] = 0;
		rect[3] = 0;
		rect[4] = 0;
	}
	else
	{




		new width_limit;
		GetOptionI(target, TAG("W64 "), width_limit);
		if(width_limit > 0 && rect[3] > width_limit) {
			new halign;
			GetOptionI(target, TAG("HALN"), halign);
			if(ALIGN_LEFT != halign) { // the text is wider than its label
				new excess = rect[3] - width_limit;
				if(halign == ALIGN_CENTER) { excess = excess / 2; }
				rect[1] += excess;
			}
			rect[3] = width_limit;
		}

		x = float(rect[1]) / 64.0; // in 1/64 of a pixel
		y = float(rect[2]) / 64.0;
		width = float(rect[3]) / 64.0;
		height = float(rect[4]) / 64.0;
	}


	new Float:scale[3];
	get_total_scale(target, scale[0], scale[1], scale[2]);
	x = x * scale[0];
	y = y * scale[1];
	width = width * scale[0];
	height = height * scale[1];
}

// The corners keep their shape
/* @line 230 */
public margin()
{
	for(;;)
	{
		new Float:sharp = GetPubVar(Parent(0), "sharpness");

		new Float:scale[3];
		GetScale(Parent(0), scale[0], scale[1], scale[2]);

		new Float:margins[4];

		if(scale[0] > scale[1]) // wider than high
		{
			margins[0] = margins[1] = sharp * scale[1] / scale[0];
			margins[2] = margins[3] = sharp;
		}
		else
		{
			margins[2] = margins[3] = sharp * scale[0] / scale[1];
			margins[0] = margins[1] = sharp;
		}
		SetOptionP(Parent(0), TAG("MGN"), margins, 4);

		sleep;
	}
}

public animation_mode; // ANIMATION_*
public animation_switch; // the mode has changed

/* @line 259 */
public animation_main()
{
	for(;;)
	{

		if(!GetPubVar(Parent(0), "focused")) // nothing has the focus
		{

			animation_float();
		}

		else if(GetPubVar(Parent(0), "smooth"))
		{
			switch(animation_mode) {

				case ANIMATION_STAY:
					animation_stay();
				case ANIMATION_FLOAT:
					animation_float();
				case ANIMATION_MOVE:
					animation_move();
				case ANIMATION_MOVE_LABEL:
					animation_move_label();
			}
		}
		else
		{
			place_on(0, Parent(0), GetPubVar(Parent(0), "focused"), 0.0); // there at once

			animation_mode = ANIMATION_STAY;
			animation_stay();
		}

		animation_switch = 0; // until the next change

		sleep;
	}
}

// Pulses on the object
/* @line 301 */
animation_stay()
{
	new Float:more_width = GetPubVar(Parent(0), "offs_width");
	new Float:more_height = GetPubVar(Parent(0), "offs_height");

	new bright = 1;
	new target = wait_for(200); // when it has arrived
	new blinking = GetPubVar(Parent(0), "blink");
	if(!target) { return -1; }

	for(;;)
	{

		if(animation_switch) { return 0; } // something else to do


		if(ANIM_DONE == AnimGetState(Parent(0), ANIM_COLOR) && blinking) // darker, then brighter
		{
			if(bright) {
				bright = 0;
				AnimColor(Parent(0), 1.0, 1.0, 1.0, 0.8 * g_base_alpha, 1200.0, 0.0, ANIM_FUNC_ANGULER);
			}
			else {
				bright = 1;
				AnimColor(Parent(0), 1.0, 1.0, 1.0, 1.2 * g_base_alpha, 1200.0, 0.0, ANIM_FUNC_ANGULER);
			}
		}


		if(target && class == TAG("LABL")) // the text can change
		{
			new Float:rect[4];
			get_text_rect(target, rect[0], rect[1], rect[2], rect[3]);


			if(blinking) {
				AnimModScale(Parent(0), rect[2] + more_width, rect[3] + more_height, 1.0);
			}
			else
			{

				AnimModScale(Parent(0), rect[2] + more_width, (rect[3] + more_height) * g_still_height, 1.0);
			}
		}



		sleep;
	}


	return 0;
}

// It drifts, small and not seen
/* @line 358 */
animation_float()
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

	for(;;)
	{

		if(animation_switch) { return; }
		// Always back towards it
		if(home[0] > pos[0]) { velocity[0] += 0.01; } else { velocity[0] -= 0.01; }
		if(home[1] > pos[1]) { velocity[1] += 0.01; } else { velocity[1] -= 0.01; }
		if(home[2] > pos[2]) { velocity[2] += 0.01; } else { velocity[2] -= 0.01; }

		pos[0] += velocity[0];
		pos[1] += velocity[1];
		pos[2] += velocity[2];

		AnimMoveLine(Parent(0), pos[0], pos[1], pos[2], 100.0, 0.0, ANIM_FUNC_LINEAR);

		sleep;
	}

	return;
}

// Shrinks on the way, grows on the object
/* @line 401 */
animation_move()
{
	new target = GetPubVar(Parent(0), "focused");
	new Float:more_width = GetPubVar(Parent(0), "offs_width");
	new Float:more_height = GetPubVar(Parent(0), "offs_height");
	new Float:move_ms = GetPubVar(Parent(0), "move_time");
	new blinking = GetPubVar(Parent(0), "blink");
	{


		new Float:angles[3]; // as the object is turned
		GetRot(target, angles[0], angles[1], angles[2], Parent(Parent(0)), 0);
		AnimRotate(Parent(0), angles[0], angles[1], angles[2], move_ms, 0.0, ANIM_FUNC_LINEAR, 0);
	}

	new Float:size[3]; // as large as the object
	get_total_scale(target, size[0], size[1], size[2]);
	size[0] += more_width;
	size[1] += more_height;
	{


		new Float:half_time = 0.5 * move_ms;
		AnimScale(Parent(0), g_shrunk_size, g_shrunk_size, 1.0, half_time, 0.0, ANIM_FUNC_ANGULER); // small on the way

		AnimColor(Parent(0), 1.0, 1.0, 1.0, g_moving_alpha, half_time, 0.0, ANIM_FUNC_SLOWER);

		// Halfway
		target = wait_for(floatround(half_time, 0));
		if(animation_switch) { return 0; }
		if(!target) { return -1; }

	}
	{
		new Float:half_time = 0.5 * move_ms;
		if(blinking) {
			AnimScale(Parent(0), size[0], size[1], 1.0, half_time, 0.0, ANIM_FUNC_ANGULER);

			AnimColor(Parent(0), 1.0, 1.0, 1.0, 1.2 * g_base_alpha, half_time, 0.0, ANIM_FUNC_ANGULER);
		}
		else {
			AnimScale(Parent(0), size[0], size[1] * g_still_height, 1.0, half_time, 0.0, ANIM_FUNC_ANGULER);


			AnimColor(Parent(0), 1.0, 1.0, 1.0, 0.35 * g_base_alpha, half_time, 0.0, ANIM_FUNC_ANGULER);
		}


		target = wait_for(floatround(half_time, 0));
		if(animation_switch) { return 0; }
		if(!target) { return -1; }

	}
	animation_mode = ANIMATION_STAY; // then it pulses there
	animation_stay();

	return 0;
}

// The same, onto the text of a label
/* @line 463 */
animation_move_label()
{
	new target = GetPubVar(Parent(0), "focused");
	new Float:more_width = GetPubVar(Parent(0), "offs_width");
	new Float:more_height = GetPubVar(Parent(0), "offs_height");
	new Float:move_ms = GetPubVar(Parent(0), "move_time");
	new blinking = GetPubVar(Parent(0), "blink");
	{


		new Float:angles[3]; // as the object is turned
		GetRot(target, angles[0], angles[1], angles[2], Parent(Parent(0)), 0);
		AnimRotate(Parent(0), angles[0], angles[1], angles[2], move_ms, 0.0, ANIM_FUNC_LINEAR, 0);
	}

	new Float:rect[4]; // as large as the text
	get_text_rect(target, rect[0], rect[1], rect[2], rect[3]);
	rect[2] += more_width;
	rect[3] += more_height;
	{


		new Float:half_time = 0.5 * move_ms;
		AnimScale(Parent(0), g_shrunk_size, g_shrunk_size, 1.0, half_time, 0.0, ANIM_FUNC_ANGULER); // small on the way

		AnimColor(Parent(0), 1.0, 1.0, 1.0, g_moving_alpha, half_time, 0.0, ANIM_FUNC_SLOWER);

		// Halfway
		target = wait_for(floatround(half_time, 0));
		if(animation_switch) { return 0; }
		if(!target) { return -1; }

	}
	{

		new Float:half_time = 0.5 * move_ms;
		if(blinking) {
			AnimScale(Parent(0), rect[2], rect[3], 1.0, half_time, 0.0, ANIM_FUNC_ANGULER);


			AnimColor(Parent(0), 1.0, 1.0, 1.0, 1.2 * g_base_alpha, half_time, 0.0, ANIM_FUNC_ANGULER);
		}
		else {
			AnimScale(Parent(0), rect[2], rect[3] * g_still_height, 1.0, half_time, 0.0, ANIM_FUNC_ANGULER);


			AnimColor(Parent(0), 1.0, 1.0, 1.0, 0.35 * g_base_alpha, half_time, 0.0, ANIM_FUNC_ANGULER);
		}



		target = wait_for(floatround(half_time, 0));
		if(animation_switch) { return 0; }
		if(!target) { return -1; }

	}
	animation_mode = ANIMATION_STAY; // then it pulses there
	animation_stay();

	return 0;
}

// For so many ms, or until the mode changes; gives the object
/* @line 526 */
wait_for(ms)
{
	new frames = ms * FrameRate() / 1000;

	for(new i; i < frames && !animation_switch && GetPubVar(Parent(0), "focused"); i++) { sleep; }


	new target = GetPubVar(Parent(0), "focused");
	return target;
}

// Scale times local scale
/* @line 537 */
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

// At once, from nothing or at the size of the target
/* @line 550 */
place_on(hidden, frame, target, Float:time)
{
	{
		new Float:pos[3]; // on its center
		get_focus_pos(target, pos[0], pos[1], pos[2]);
		SetPos(frame, pos[0], pos[1], pos[2], 0);
	}
	{


		new Float:angles[3]; // as it is turned
		GetRot(target, angles[0], angles[1], angles[2], Parent(0), 0);
		SetRot(frame, angles[0], angles[1], angles[2], 0, 0);
	}


	if(hidden)
	{
		SetScale(frame, 0.0, 0.0, 0.0); // it grows later
	}
	else
	{
		new Float:more_width = GetPubVar(frame, "offs_width");
		new Float:more_height = GetPubVar(frame, "offs_height");

		if(class == TAG("LABL"))
		{
			new Float:rect[4]; // around the text
			get_text_rect(target, rect[0], rect[1], rect[2], rect[3]);
			SetScale(frame, rect[2] + more_width, rect[3] + more_height, 1.0);
		}
		else
		{
			new Float:size[3]; // around the object
			get_total_scale(target, size[0], size[1], size[2]);
			SetScale(frame, size[0] + more_width, size[1] + more_height, 1.0);
		}
	}


	AnimColor(frame, 1.0, 1.0, 1.0, g_base_alpha, time, 0.0, ANIM_FUNC_LINEAR);
}
