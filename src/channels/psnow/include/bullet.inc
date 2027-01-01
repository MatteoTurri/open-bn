// A light that jumps from an item of the ring to another

#if defined _bullet_included
	#endinput
#endif
#define _bullet_included

public objBulletTarget; // the item to hit, 0 for none
public objBulletParent; // the item it comes from
public objBulletRing; // gets "HIT" and "HIT2"
new g_bullet_start; // tickcount of the last target
new g_bullet_angry;
new Float:g_bullet_last_pos[3];
new Float:g_bullet_pos[3];
new Float:g_bullet_dir[3]; // not read

// A light that goes from an item to another; it tells the ring when it hits one
/* @line 34 */
stock create_bullet(ring)
{
	new plane = CreatePlane(Scene(0));
	Hide(plane);
	AttachScript(plane, "RingBullet");
	SetPubVar(plane, "objBulletRing", ring);
	SendMessage(plane, TAG("ACTV"), 0, 0, 0, 0);
	return plane;
}

/* @line 50 */
stock fade_out_bullet(bullet)
{
	SendMessage(bullet, TAG("FOUT"), 0, 0, 0, 0);
}

/* @line 61 */
stock launch_bullet(bullet, from, target)
{
	SendMessage(bullet, TAG("ATCK"), from, target, 0, 0);
}

/* @line 72 */
stock change_bullet_target(bullet, target)
{
	SendMessage(bullet, TAG("CHNG"), target, 0, 0, 0);
}

// The script of the light
/* @line 83 */
public RingBullet()
{
	new msg, a, b;
	new text[256]; // not used

	wait_message(TAG("ACTV"), a);


	for(;;)
	{

		while(RecvMessage(msg, a, b))
		{
			if(msg == TAG("ATCK")) { // from an item
				bullet_attack(a, b);
			} else if(msg == TAG("CHNG")) { // from where it is
				bullet_change(a);
			} else if(msg == TAG("FOUT"))
			{
				g_bullet_start = tickcount();
				new Float:color[4];
				GetColor(Self(), color[0], color[1], color[2], color[3]);
				AnimColor(Self(), color[0], color[1], color[2], 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
				while(ANIM_DONE != AnimGetState(Self(), ANIM_COLOR))
				{
					update_bullet();
					sleep;
				}
				Destroy(Self());
				return;
			}
		}
		update_bullet();
		sleep;
	}
}

// After 10 seconds without a hit it is angry, after 20 it gives up
/* @line 126 */
stock update_bullet()
{
	if(IsValidObject(objBulletTarget))
	{
		new Float:pos[3];
		GetPos(objBulletTarget, pos[0], pos[1], pos[2], 0);
		// It curves towards the target
		if(!g_bullet_angry) {
			AnimMoveHermite(Self(), pos[0], pos[1], pos[2], 2000.0, 0.0, ANIM_FUNC_LINEAR, 1.0);
		} else
			AnimMoveHermite(Self(), pos[0], pos[1], pos[2], 1500.0, 0.0, ANIM_FUNC_LINEAR, 1.0);
		move_bullet();

		// Red
		if(tickcount() - g_bullet_start > 10000)
		{
			AnimColor(Self(), 1.0, 0.4, 0.4, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
			g_bullet_angry = 1;
		}

		// It vanishes
		if(tickcount() - g_bullet_start > 20000 && g_bullet_angry)
		{
			AnimColor(Self(), 1.0, 0.0, 0.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);


			add_ring_at(Self(), bg_small_ring_texture(), 100.0, 100.0, 2.0, 2.0, 1000.0, 0.0);
			wait_ms(100);
			add_ring_at(Self(), bg_small_ring_texture(), 100.0, 100.0, 2.0, 2.0, 1000.0, 0.0);
			wait_ms(200);
			add_ring_at(Self(), bg_small_ring_texture(), 100.0, 100.0, 2.0, 2.0, 1000.0, 0.0);
			objBulletTarget = 0;
		}
	}
}

// Straight, for a little
/* @line 171 */
stock bullet_attack(from, target)
{
	g_bullet_start = tickcount();


	g_bullet_angry = 0;

	objBulletParent = from;
	objBulletTarget = target;

	Show(Self());
	new texture = bg_particle_texture();
	SetTexture(Self(), texture, 0);
	SetScale(Self(), 30.0, 30.0, 1.0);
	SetColor(Self(), 1.0, 1.0, 1.0, 1.0);
	SetOptionI(Self(), TAG("ALPH"), BLEND_ADD);

	new Float:pos[3];
	GetPos(from, pos[0], pos[1], pos[2], Scene(0));
	SetPos(Self(), pos[0], pos[1], pos[2], Scene(0));

	GetPos(objBulletTarget, pos[0], pos[1], pos[2], 0);
	AnimMoveLine(Self(), pos[0], pos[1], pos[2], 2000.0, 0.0, ANIM_FUNC_LINEAR);

	new timer = CreateNull(Scene(0));
	AnimMoveLine(timer, 0.0, 0.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR); // only a timer
	while(ANIM_DONE != AnimGetState(timer, ANIM_MOVE))
	{
		move_bullet();
		sleep;
	}
	Destroy(timer);
}

/* @line 212 */
stock bullet_change(target)
{
	g_bullet_start = tickcount();


	g_bullet_angry = 0;

	objBulletTarget = target;

	Show(Self());
	new texture = bg_particle_texture();
	SetTexture(Self(), texture, 0);
	SetScale(Self(), 30.0, 30.0, 1.0);
	SetColor(Self(), 1.0, 1.0, 1.0, 1.0);
	SetOptionI(Self(), TAG("ALPH"), BLEND_ADD);

	new Float:pos[3];
	GetPos(objBulletTarget, pos[0], pos[1], pos[2], 0);
	AnimMoveLine(Self(), pos[0], pos[1], pos[2], 2000.0, 0.0, ANIM_FUNC_LINEAR);

	new trail; // not used
	new timer = CreateNull(Scene(0));
	AnimMoveLine(timer, 0.0, 0.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR); // only a timer
	while(ANIM_DONE != AnimGetState(timer, ANIM_MOVE))
	{

		sleep;
	}
	Destroy(timer);
}

// Nothing reads the direction
/* @line 249 */
stock update_bullet_dir()
{
	g_bullet_last_pos[0] = g_bullet_pos[0];
	g_bullet_last_pos[1] = g_bullet_pos[1];
	g_bullet_last_pos[2] = g_bullet_pos[2];
	GetPos(Self(), g_bullet_pos[0], g_bullet_pos[1], g_bullet_pos[2], 0);


	g_bullet_dir[0] = g_bullet_pos[0] - g_bullet_last_pos[0];
	g_bullet_dir[1] = g_bullet_pos[1] - g_bullet_last_pos[1];
	g_bullet_dir[2] = g_bullet_pos[2] - g_bullet_last_pos[2];
	Normalize(g_bullet_dir[0], g_bullet_dir[1], g_bullet_dir[2]);
}

// A step towards the target, with a trail of lights
/* @line 270 */
stock move_bullet()
{
	new Float:next;

	new timer = CreateNull(Scene(0));
	AnimTimerManager(timer, 2500.0, 0.0, ANIM_FUNC_LINEAR);
	new Float:t = AnimDoTimer(timer, ANIM_TIMER);
	while(0.0 != _:t)
	{
		update_bullet_dir();
		if(next < _:t) // NOTE: bug: bits of a Float as a number: always true
		{
			add_color_particle(Self(), bg_particle_texture(), 25.0, 30, 500.0);
			if(g_bullet_angry) {
				add_bullet_spark(); }
			next = 0.1 + next;
		}
		t = AnimDoTimer(timer, ANIM_TIMER);

		if(is_bullet_near())
		{
			if(!g_bullet_angry) // the ring launches it again
			{
				add_bullet_ring();
				SendMessage(objBulletRing, TAG("HIT"), objBulletTarget, 0, 0, 0);
				Hide(Self());

				Destroy(timer);
				return;
			}
			add_bullet_ring();
			new msg;
			new fading;

			// Angry: it beats on the item
			for(new i; i < 5; i++)
			{
				AnimScale(Self(), 50.0, 50.0, 50.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				while(ANIM_DONE != AnimGetState(Self(), ANIM_SCALE)) {
					sleep;
				}
				AnimScale(Self(), 30.0, 30.0, 30.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				while(ANIM_DONE != AnimGetState(Self(), ANIM_SCALE)) {
					sleep;
				}

				if(i == 1 && !fading) {
					AnimColor(Self(), 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
				}
				RecvMessage(msg);
				if(msg == TAG("FOUT")) // the page ends
				{
					new Float:color[4];
					GetColor(Self(), color[0], color[1], color[2], color[3]);
					AnimColor(Self(), color[0], color[1], color[2], 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
					fading = 1; // not read
					g_bullet_start = tickcount();
					objBulletTarget = 0;
					wait_ms(500);
					Destroy(Self());
					return;
				}
			}
			SendMessage(objBulletRing, TAG("HIT2"), objBulletTarget, 0, 0, 0);


			Destroy(timer);


			g_bullet_angry = 0;
			g_bullet_start = tickcount();
			return;
		}

		sleep;
	}
	Destroy(timer);
}

// Did it hit the target?
/* @line 355 */
stock is_bullet_near()
{
	if(Distance(objBulletTarget, Self()) <= 5.0) {
		return 1; }
	return 0;
}

/* @line 368 */
stock add_bullet_ring()
{
	new node = CreateNull(Scene(0));
	SetRot(node, 0.0, 0.0, 0.0, objBulletRing, 0);
	SetPos(node, 0.0, 0.0, 0.0, Self());
	add_ring_effect(node, bg_small_ring_texture(), 100.0, 100.0, 4.0, 4.0, 1000.0, 0.0);
	TimerDie(node, 60);
}

// It flies away in a random direction
/* @line 383 */
stock add_bullet_spark()
{
	new plane = CreatePlane(Scene(0));
	SetTexture(plane, bg_particle_texture(), 0);

	SetLocalScale(plane, 20.0, 20.0, 20.0);
	SetOptionI(plane, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionI(plane, TAG("ALPH"), BLEND_ADD);

	new node = CreateNull(Scene(0));
	SetPos(node, 0.0, 0.0, 0.0, Self());


	SetRot(node, 2.0 * g_pi / 360.0 * random(360), 2.0 * g_pi / 360.0 * random(360), 2.0 * g_pi / 360.0 * random(360), 0, 0);
	SetPos(node, 0.0, 0.0, 20.0, node);
	new Float:pos[3];
	GetPos(node, pos[0], pos[1], pos[2], Scene(0));
	Destroy(node);

	SetPos(plane, 0.0, 0.0, 0.0, Self());
	AnimMoveLine(plane, pos[0], pos[1], pos[2], 300.0, 0.0, ANIM_FUNC_LINEAR);

	new Float:color[4];
	GetColor(Self(), color[0], color[1], color[2], color[3]);
	SetColor(plane, color[0], color[1], color[2], color[3]);
	AnimColor(plane, color[0], color[1], color[2], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	TimerDie(plane, 10);
}
