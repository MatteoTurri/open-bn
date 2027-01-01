// The objects made from the elements of a page, found by their ids

#if defined _dialog_objects_included
	#endinput
#endif
#define _dialog_objects_included

#include <bn>

const OBJECT_MAX = 64;

// The free places have the id "NULL"
new g_object_ids[OBJECT_MAX][64];
new g_object_parents[OBJECT_MAX][64]; // id of the COMPONENT they are in
new g_objects[OBJECT_MAX];
new g_object_count;

stock clear_objects()
{
	new i;
	for(i = 0; i < OBJECT_MAX; i++) {
		g_object_ids[i] = "NULL";
		g_object_parents[i] = "NULL";
	}
	g_object_count = 0;
}

// Destroys it when there is no place
stock add_object(obj, id[], parent[])
{
	new index = find_object_index(); // free
	if(0 == obj) { return 0; }
	if(index == -1) {
		Destroy(obj);
		return 0;
	}
	g_objects[index] = obj;
	copy_string(g_object_ids[index], id, 64);
	copy_string(g_object_parents[index], parent, 64);
	g_object_count++;
	printf("%d", g_object_count);
	return g_objects[index];
}

stock find_object(id[], parent[] = "NULL")
{
	new index = find_object_index(id, parent);
	if(index >= 0 && index < OBJECT_MAX) { return g_objects[index]; }
	return 0;
}

// Without an id, a free place; -1 without any
stock find_object_index(id[] = "NULL", parent[] = "NULL")
{
	new i;
	for(i = 0; i < OBJECT_MAX; i++) {
		if(0 == strcmp(g_object_ids[i], id)) {
			if(0 == strcmp(parent, "NULL")) { return i; } // in any component
			if(0 == strcmp(g_object_parents[i], parent)) { return i; }
		}
	}
	return -1;
}

// The ones in a component; not used
stock destroy_objects(parent[])
{
	new i;
	for(i = 0; i < OBJECT_MAX; i++) {
		if(0 == strcmp(parent, g_object_parents[i])) {
			destroy_objects(g_object_ids[i]); // what is in it first
			Destroy(g_objects[i]);
			g_object_ids[i] = "NULL";
			g_object_parents[i] = "NULL";
			g_object_count--;
			printf("%d", g_object_count);
		}
	}
	return 1;
}

// The same, after some frames; not used
stock kill_objects(parent[], frames)
{
	new i;
	for(i = 0; i < OBJECT_MAX; i++) {
		if(0 == strcmp(parent, g_object_parents[i])) {
			kill_objects(g_object_ids[i], frames); // what is in it first
			TimerDie(g_objects[i], frames);
			g_object_ids[i] = "NULL";
			g_object_parents[i] = "NULL";
			g_object_count--;
			printf("%d", g_object_count);
		}
	}
	return 1;
}
