// Rings of light that grow and vanish

#if defined _ring_effect_included
	#endinput
#endif
#define _ring_effect_included

const EFFECT_MAX = 20;

public Float:flRScaleX; // the last size, always 0, as the next three
public Float:flRScaleY;
public Float:flTime; // in ms
public Float:flDelay;
public iEffectType; // not used
new g_effects[EFFECT_MAX];

// A place for a new effect, -1 when they are all taken
/* @line 59 */
stock find_effect_place()
{
	for(new i; i < EFFECT_MAX; i++)
	{
		if(0 != g_effects[i])
		{
			if(!IsValidObject(g_effects[i])) { // it has ended
				g_effects[i] = 0; }
		} else {
			return i;
		}
	}
	printf("can not create ringeffect!!\n");
	return -1;
}

// A ring that moves with obj; it grows and vanishes
/* @line 108 */
stock add_ring_on(obj, texture, Float:width, Float:height, Float:time, Float:delay)
{
	new place = find_effect_place();
	if(place < 0) {
		return;
	}
	g_effects[place] = CreatePlane(obj);
	SetColor(g_effects[place], 1.0, 1.0, 1.0, 1.0);
	SetTexture(g_effects[place], texture, 0);
	SetLocalScale(g_effects[place], width, height, 1.0);
	SetOptionI(g_effects[place], TAG("ALPH"), BLEND_ADD);
	AnimColor(g_effects[place], 1.0, 1.0, 1.0, 0.0, time, delay, ANIM_FUNC_LINEAR);
	AnimScale(g_effects[place], 2.0, 2.0, 2.0, time, delay, ANIM_FUNC_SLOWER);
	TimerDie(g_effects[place], 100);
}

// The same, with its last size
/* @line 131 */
stock add_ring_effect(obj, texture, Float:width, Float:height, Float:scale_x, Float:scale_y, Float:time, Float:delay)
{
	new place = find_effect_place();
	if(place < 0) {
		return;
	}
	g_effects[place] = CreatePlane(obj);
	SetOptionI(g_effects[place], TAG("ALPH"), BLEND_ADD);
	SetLocalScale(g_effects[place], width, height, 1.0);
	SetColor(g_effects[place], 1.0, 1.0, 1.0, 1.0);
	SetTexture(g_effects[place], texture, 0);
	AnimColor(g_effects[place], 1.0, 1.0, 1.0, 0.0, time, delay, ANIM_FUNC_LINEAR);
	AnimScale(g_effects[place], scale_x, scale_y, 1.0, time, delay, ANIM_FUNC_SLOWER);
	TimerDie(g_effects[place], 120);
}

// The same, it stays where obj is now
/* @line 155 */
stock add_ring_at(obj, texture, Float:width, Float:height, Float:scale_x, Float:scale_y, Float:time, Float:delay)
{
	new place = find_effect_place();
	if(place < 0) {
		return;
	}
	g_effects[place] = CreatePlane(Scene(0));

	new Float:pos[3];
	GetPos(obj, pos[0], pos[1], pos[2], Scene(0));
	SetPos(g_effects[place], pos[0], pos[1], pos[2], 0);

	SetOptionI(g_effects[place], TAG("ALPH"), BLEND_ADD);
	SetLocalScale(g_effects[place], width, height, 1.0);
	SetColor(g_effects[place], 1.0, 1.0, 1.0, 1.0);
	SetTexture(g_effects[place], texture, 0);
	AnimColor(g_effects[place], 1.0, 1.0, 1.0, 0.0, time, delay, ANIM_FUNC_LINEAR);
	AnimScale(g_effects[place], scale_x, scale_y, 1.0, time, delay, ANIM_FUNC_SLOWER);
	TimerDie(g_effects[place], 120);
}

// The same, with the rotation of obj too
/* @line 185 */
stock add_ring_along(obj, texture, Float:width, Float:height, Float:scale_x, Float:scale_y, Float:time, Float:delay)
{
	new place = find_effect_place();
	if(place < 0) {
		return;
	}
	g_effects[place] = CreatePlane(Scene(0));
	SetRot(g_effects[place], 0.0, 0.0, 0.0, obj, 0);
	SetPos(g_effects[place], 0.0, 0.0, 0.0, obj);

	SetOptionI(g_effects[place], TAG("ALPH"), BLEND_ADD);
	SetLocalScale(g_effects[place], width, height, 1.0);
	SetColor(g_effects[place], 1.0, 1.0, 1.0, 1.0);
	SetTexture(g_effects[place], texture, 0);
	AnimColor(g_effects[place], 1.0, 1.0, 1.0, 0.0, time, delay, ANIM_FUNC_LINEAR);
	AnimScale(g_effects[place], scale_x, scale_y, 1.0, time, delay, ANIM_FUNC_SLOWER);
	TimerDie(g_effects[place], 120);
}

// The script of a ring that grows and appears; not used
/* @line 213 */
public RingEffectMain()
{
	new msg;
	while(!RecvMessage(msg)) {
		sleep;
	}

	new Float:color[4];
	new Float:width;
	new Float:height;
	new timer = CreateNull(Scene(0));
	AnimTimerManager(timer, flTime, flDelay, ANIM_FUNC_EXPONENT);
	new Float:t = AnimDoTimer(timer, ANIM_TIMER);
	while(t <= 0.99) // the exponential curve does not get to 1
	{
		width = flRScaleX * t;
		height = flRScaleY * t;
		GetColor(Self(), color[0], color[1], color[2], color[3]);
		SetColor(Self(), color[0], color[1], color[2], 0.7 * t);
		SetLocalScale(Self(), width, height, 1.0);
		t = AnimDoTimer(timer, ANIM_TIMER);
		sleep;
	}

	Destroy(Self());
}
