// The effects of the items when the ring appears

#if defined _effect_included
	#endinput
#endif
#define _effect_included

// Three lights turn around obj, to a fourth one that bursts. PLAIN_RADIUS is for main and nowhot, where
// the compiler took radius for a parameter without const (docker/small/README.md)
/* @line 45 */
#if defined PLAIN_RADIUS
stock add_lights_effect(obj, Float:radius)
#else
stock add_lights_effect(obj, const Float:radius)
#endif
{
	new node = CreateNull(obj);

	new args[256];
	sprintf(args, "EffectType=Type2;Radius=%f", radius);
	AttachScript(node, "EffectMain", _, args);
	SendMessage(node, TAG("ACTV"), 0, 0, 0, 0);
}

// Three rings, one after the other
/* @line 63 */
stock add_rings_at(Float:x, Float:y, Float:z)
{
	new node = CreateNull(Scene(0));
	SetPos(node, x, y, z, Scene(0));
	AttachScript(node, "EffectType3");
	TimerDie(node, 200);
}

// The script of the three rings
/* @line 80 */
public EffectType3()
{
	add_ring_at(Self(), bg_small_ring_texture(), 100.0, 100.0, 3.0, 3.0, 1000.0, 0.0);

	wait_ms(200);
	add_ring_at(Self(), bg_small_ring_texture(), 100.0, 100.0, 3.0, 3.0, 1000.0, 0.0);

	wait_ms(100);
	add_ring_at(Self(), bg_small_ring_texture(), 100.0, 100.0, 3.0, 3.0, 1000.0, 0.0);
}

// The same, with the rotation of obj
/* @line 97 */
stock add_rings_along(obj)
{
	new node = CreateNull(Scene(0));
	SetRot(node, 0.0, 0.0, 0.0, obj, 0);
	SetPos(node, 0.0, 0.0, 0.0, obj);
	AttachScript(node, "EffectType4");
	TimerDie(node, 200);
}

/* @line 112 */
public EffectType4()
{
	add_ring_along(Self(), bg_small_ring_texture(), 140.0, 140.0, 3.0, 3.0, 1750.0, 0.0);
	wait_ms(200);
	add_ring_along(Self(), bg_small_ring_texture(), 140.0, 140.0, 3.0, 3.0, 1750.0, 0.0);
	wait_ms(100);
	add_ring_along(Self(), bg_small_ring_texture(), 140.0, 140.0, 3.0, 3.0, 1750.0, 0.0);
}

// The script of the effects of the lights
/* @line 128 */
public EffectMain()
{
	new type[256];
	new msg;
	GetArg("EffectType", type, 256);
	// "ACTV"
	while(!RecvMessage(msg)) {
		sleep;
	}
	if(0 == strcmp(type, "Type1")) {
		EffectType1();
	} else if(0 == strcmp(type, "Type2")) {
		EffectType2();
	}
	Destroy(Self());
}

// One light with a trail; no page of these uses it
/* @line 151 */
public EffectType1()
{
	new value[256];
	GetArg("Radius", value, 256);
	new Float:radius = atof(value);
	new light = CreatePlane(Self());

	new texture = bg_particle_texture(); // not read
	SetPos(light, 0.0, radius, 0.0, 0);

	new Float:x;
	new Float:y;
	new Float:z;
	// Half a turn
	AnimRotate(Self(), 0.0, 0.0, g_pi, 800.0, 0.0, ANIM_FUNC_LINEAR, 0);

	while(AnimGetState(Self(), ANIM_ROTATE) == ANIM_RUN)
	{
		GetPos(light, x, y, z, Scene(0));
		add_particle_at(x, y, z, bg_particle_texture(), 300.0);
		sleep;
	}
	// Back, faster
	AnimRotate(Self(), 0.0, 0.0, 0.0 - 0.5 * g_pi, 400.0, 0.0, ANIM_FUNC_LINEAR, 0);
	while(AnimGetState(Self(), ANIM_ROTATE) == ANIM_RUN)
	{
		GetPos(light, x, y, z, Scene(0));
		add_particle_at(x, y, z, bg_particle_texture(), 300.0);
		sleep;
	}
	// It goes out while it turns
	AnimColor(light, 1.0, 1.0, 1.0, 0.0, 800.0, 0.0, ANIM_FUNC_LINEAR);
	AnimRotate(Self(), 0.0, 0.0, 0.5 * g_pi, 800.0, 0.0, ANIM_FUNC_LINEAR, 0);
	while(AnimGetState(Self(), ANIM_ROTATE) == ANIM_RUN)
	{
		GetPos(light, x, y, z, Scene(0));
		add_particle_at(x, y, z, bg_particle_texture(), 300.0);
		sleep;
	}
}

// Three lights turn to the place of the last one, which grows and bursts
/* @line 199 */
public EffectType2()
{
	new value[256];
	GetArg("Radius", value, 256);
	new Float:radius = atof(value);


	new texture = bg_particle_texture();

	new arms[4];
	new places[4];
	new lights[4];

	for(new i; i < 4; i++)
	{
		arms[i] = CreatePlane(Self());
		places[i] = CreatePlane(arms[i]);
		lights[i] = CreatePlane(Scene(0));
		Hide(arms[i]);
		Hide(places[i]);
		SetPos(places[i], 0.0, radius, 0.0, 0);
		SetPos(lights[i], 0.0, 0.0, 0.0, places[i]);
		SetColor(lights[i], 1.0, 1.0, 1.0, 0.0);
		SetScale(lights[i], 150.0, 150.0, 150.0);
		SetTexture(lights[i], texture, 0);
		SetOptionI(lights[i], TAG("ALPH"), BLEND_ADD);
		// The last one is still
		if(3 != i) {
			SetRot(arms[i], 0.0, 0.0, -2.0, 0, 0);
		}
	}

	AnimColor(lights[0], 1.0, 1.0, 1.0, 1.0, 800.0, 0.0, ANIM_FUNC_LINEAR);
	AnimRotate(arms[0], 0.0, 0.0, 0.0, 500.0, 0.0, ANIM_FUNC_EXPONENT, 0);


	AnimColor(lights[1], 1.0, 1.0, 1.0, 1.0, 800.0, 100.0, ANIM_FUNC_LINEAR);
	AnimRotate(arms[1], 0.0, 0.0, 0.0, 500.0, 100.0, ANIM_FUNC_EXPONENT, 0);


	AnimColor(lights[2], 1.0, 1.0, 1.0, 1.0, 800.0, 400.0, ANIM_FUNC_LINEAR);
	AnimRotate(arms[2], 0.0, 0.0, 0.0, 500.0, 400.0, ANIM_FUNC_EXPONENT, 0);

	// The flash; 100.0 is no curve, so it is linear
	AnimScale(lights[3], 300.0, 300.0, 300.0, 300.0, 850.0, 100.0);
	AnimColor(lights[3], 1.0, 1.0, 1.0, 1.0, 300.0, 700.0, ANIM_FUNC_LINEAR);

	// The lights follow their arms
	while(ANIM_DONE != AnimGetState(lights[3], ANIM_SCALE))
	{
		for(new j; j < 4; j++) {
			SetPos(lights[j], 0.0, 0.0, 0.0, places[j]); }
		sleep;
	}

	// The burst
	for(new k; k < 20; k++) {
		add_flying_particle(lights[3], texture, 3000.0, 300.0, 1000.0);
	}
	// The lights go out
	for(new n; n < 3; n++) {
		AnimColor(lights[n], 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR); }
	AnimScale(lights[3], 0.0, 0.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(lights[3], 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(lights[3], ANIM_SCALE)) {
		sleep;
	}


	for(new m; m < 4; m++)
	{
		Destroy(arms[m]);

		Destroy(lights[m]);
	}
}
