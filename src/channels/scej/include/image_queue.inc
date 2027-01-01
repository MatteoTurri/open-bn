// The images of the items load one at a time, while the page already works

#if defined _image_queue_included
	#endinput
#endif
#define _image_queue_included

#include "exheap.inc"

const QUEUE_MAX = 32;

new g_queue_started; // only checked
new g_queue_count;
new g_queue[QUEUE_MAX][2]; // the item, and the path on the external heap
new g_loaded_item = -1; // the last image that has ended
new g_loaded_texture;
new g_loaded_width;
new g_loaded_height;

/* @line 40 */
stock start_image()
{
	new path[64];
	exheap_read_string(path, g_queue[0][1], 64);
	imgDecStart(path, 0, 0, -1, 100, 0);
	printf("start loading: '%s'\n", path);
}

/* @line 57 */
stock start_image_queue()
{
	assert !g_queue_started;
	start_image();
	g_queue_started = 1;
}

/* @line 66 */
stock queue_image(item, path[])
{
	if(g_queue_count >= QUEUE_MAX) {
		printf("image queue overflow\n");
		return;
	}

	new cells = (strlen(path) + 1 + 3) / 4;
	new path_ptr = exheap_alloc(cells);

	assert 0 != path_ptr;
	exheap_write(path, path_ptr, cells);

	g_queue[g_queue_count][0] = item;
	g_queue[g_queue_count][1] = path_ptr;

	g_queue_count++;
}

// Its path, on the external heap
/* @line 87 */
stock find_queued_image(item)
{
	assert !g_queue_started;

	for(new i; i < g_queue_count; i++) {
		if(g_queue[i][0] == item) {
			return g_queue[i][1];
		}
	}
	return 0;
}

/* @line 101 */
stock unqueue_image(item)
{
	assert !g_queue_started;

	for(new i; i < g_queue_count; i++) {
		if(g_queue[i][0] == item) {
			exheap_free(g_queue[i][1]);
			g_queue_count--;
			for(new j = i; j < g_queue_count; j++) {
				g_queue[j] = g_queue[j + 1];
			}
			return;
		}
	}
}

/* @line 119 */
stock get_loaded_image(&item, &texture, &width, &height)
{
	item = g_loaded_item;
	texture = g_loaded_texture;
	width = g_loaded_width;
	height = g_loaded_height;
}

// 1: an image has ended
/* @line 129 */
stock poll_image_queue()
{
	switch(imgDecSync()) {
		case IMG_BUSY:
			return 0;
		case IMG_FAILED: {
			printf("imgdec error\n"); // no texture
			g_loaded_item = g_queue[0][0];
			g_loaded_texture = 0;
		}
		case IMG_DONE:
		{



			g_loaded_item = g_queue[0][0];
			g_loaded_texture = imgTexID();
			g_loaded_width = imgTexWidth();
			g_loaded_height = imgTexHeight();
		}
	}
	return 1;
}

// 0: there are no more
/* @line 155 */
stock next_image()
{
	assert g_queue_started;

	if(0 == g_queue_count) { return 0; }
	exheap_free(g_queue[0][1]);
	g_queue_count--;
	if(0 == g_queue_count) { return 0; }

	for(new i; i < g_queue_count; i++) {
		g_queue[i] = g_queue[i + 1];
	}

	start_image();
	return 1;
}
