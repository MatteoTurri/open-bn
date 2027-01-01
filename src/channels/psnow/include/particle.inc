// The trails of light of the ring

#if defined _particle_included
	#endinput
#endif
#define _particle_included

const PARTICLE_MAX = 200;

new g_particles[PARTICLE_MAX];

/* @line 28 */
stock release_particles()
{
	for(new i; i < PARTICLE_MAX; i++)
	{
		if(0 != g_particles[i])
		{
			if(IsValidObject(g_particles[i])) {
				Destroy(g_particles[i]); }
			g_particles[i] = 0;
		}
	}
}

// -1 when they are all taken
/* @line 47 */
stock find_particle_place()
{
	for(new i; i < PARTICLE_MAX; i++)
	{
		if(0 != g_particles[i])
		{
			if(!IsValidObject(g_particles[i])) { // it has ended
				g_particles[i] = 0; }
		} else {
			return i;
		}
	}
	printf("can not create particle!!\n");
	return -1;
}

// Where obj is, as transparent as it is
/* @line 75 */
stock add_particle(obj, texture, Float:size, frames, Float:time)
{
	new place = find_particle_place();
	if(place < 0) { return; }
	new Float:color[4];
	GetColor(obj, color[0], color[1], color[2], color[3]);
	g_particles[place] = CreatePlane(Scene(0));
	SetTexture(g_particles[place], texture, 0);
	SetOptionI(g_particles[place], TAG("ALPH"), BLEND_ADD);
	SetColor(g_particles[place], 1.0, 1.0, 1.0, color[3]);
	SetPos(g_particles[place], 0.0, 0.0, 0.0, obj);
	size = 0.5 * size;
	SetLocalScale(g_particles[place], size, size, size);
	AnimColor(g_particles[place], 1.0, 1.0, 1.0, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
	TimerDie(g_particles[place], frames);
}

/* @line 165 */
stock add_particle_at(Float:x, Float:y, Float:z, texture, Float:size)
{
	new place = find_particle_place();
	if(place < 0) {
		return;
	}

	g_particles[place] = CreatePlane(Scene(0));
	SetPos(g_particles[place], x, y, z, 0);

	SetTexture(g_particles[place], texture, 0);
	SetOptionI(g_particles[place], TAG("ALPH"), BLEND_ADD);
	SetColor(g_particles[place], 1.0, 1.0, 1.0, 1.0);
	SetScale(g_particles[place], size, size, size);
	AnimColor(g_particles[place], 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
}

// From obj, in a random direction
/* @line 194 */
stock add_flying_particle(obj, texture, Float:distance, Float:size, Float:time)
{
	new place = find_particle_place();
	if(place < 0) {
		return;
	}
	new node = CreateNull(Scene(0));
	SetPos(node, 0.0, 0.0, 0.0, obj);
	Hide(node);





	SetRot(node, 2.0 * g_pi / 360.0 * float(random(360)), 2.0 * g_pi / 360.0 * float(random(360)),
			2.0 * g_pi / 360.0 * float(random(360)), 0, 0);

	// Where it goes
	SetPos(node, 0.0, 0.0, distance, node);

	new Float:pos[3];
	GetPos(node, pos[0], pos[1], pos[2], Scene(0));
	Destroy(node);

	g_particles[place] = CreatePlane(Scene(0));
	SetTexture(g_particles[place], texture, 0);
	SetOptionI(g_particles[place], TAG("ALPH"), BLEND_ADD);
	SetColor(g_particles[place], 1.0, 1.0, 1.0, 1.0);
	SetScale(g_particles[place], size, size, size);
	AnimColor(g_particles[place], 1.0, 1.0, 1.0, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
	SetPos(g_particles[place], 0.0, 0.0, 0.0, obj);
	AnimMoveLine(g_particles[place], pos[0], pos[1], pos[2], time, 0.0, ANIM_FUNC_LINEAR);
	TimerDie(g_particles[place], 1000);
}

// With the rotation of obj, for its trail
/* @line 240 */
stock add_particle_plane(obj, texture, Float:width, Float:height)
{
	new place = find_particle_place();
	if(place < 0) {
		return;
	}
	new Float:color[4];
	GetColor(obj, color[0], color[1], color[2], color[3]);

	g_particles[place] = CreatePlane(Scene(0));
	SetRot(g_particles[place], 0.0, 0.0, 0.0, obj, 0);
	SetTexture(g_particles[place], texture, 0);
	SetOptionI(g_particles[place], TAG("ALPH"), BLEND_ADD);
	SetColor(g_particles[place], 1.0, 1.0, 1.0, color[3]);
	SetPos(g_particles[place], 0.0, 0.0, 0.0, obj);
	SetLocalScale(g_particles[place], width, height, 1.0);
	AnimColor(g_particles[place], 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
	TimerDie(g_particles[place], 20);
}

// As add_particle, with the color of obj
/* @line 270 */
stock add_color_particle(obj, texture, Float:size, frames, Float:time)
{
	new place = find_particle_place();
	if(place < 0) { return; }
	new Float:color[4];
	GetColor(obj, color[0], color[1], color[2], color[3]);
	g_particles[place] = CreatePlane(Scene(0));
	SetTexture(g_particles[place], texture, 0);
	SetOptionI(g_particles[place], TAG("ALPH"), BLEND_ADD);
	SetColor(g_particles[place], color[0], color[1], color[2], color[3]);
	SetPos(g_particles[place], 0.0, 0.0, 0.0, obj);
	size = 0.5 * size;
	SetLocalScale(g_particles[place], size, size, size);
	AnimColor(g_particles[place], 1.0, 1.0, 1.0, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
	TimerDie(g_particles[place], frames);
}
