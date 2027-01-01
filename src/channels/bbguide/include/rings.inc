// The four rings of planes, one for each item of the first page

#if defined _rings_included
	#endinput
#endif
#define _rings_included

const RING_MAX = 4;
const PLANE_MAX = 16; // in a ring
const Float:RING_TIME = 500.0; // of a move, in ms

// The rings
const RING_WHATSNEW = 0; // "WNew"
const RING_GUIDE = 1; // "Guid"
const RING_SUPPORT = 2; // "Sprt"
const RING_README = 3; // "Rdme"

// What the rings do
const RINGMOVE_MAIN = 0; // one plane each
const RINGMOVE_OPEN = 1; // the ring of the page is spread
const RINGMOVE_RETURN = 2; // on the way back to RINGMOVE_MAIN

new Float:g_ring_default_color[4] = {1.0, 1.0, 1.0, 1.0};
new Float:g_default_menu_pos[4] = {130.0, 160.0, 0.0, 3.0}; // of g_menu_pos
new g_never; // always 0, for assert
new Float:g_screen_z = 500.0; // of the screen, from the camera
new Float:g_rot_follow = 0.4; // of the camera of the page
new Float:g_pos_follow = 0.4; // the same, for its place
new g_window;
new Float:g_window_r[RING_MAX][PLANE_MAX]; // color of the window, for each ring and depth
new Float:g_window_g[RING_MAX][PLANE_MAX];
new Float:g_window_b[RING_MAX][PLANE_MAX];
new Float:g_window_a[RING_MAX][PLANE_MAX];
new g_ring_num[RING_MAX]; // planes to show
new g_ring_num_backup[RING_MAX]; // planes in their place
new g_ring_nodes[RING_MAX][PLANE_MAX];
new g_ring_planes[RING_MAX][PLANE_MAX];
new Float:g_ring_alpha_pow[RING_MAX][PLANE_MAX]; // by plane plus levels gone down
new Float:g_ring_pos[RING_MAX][4]; // x, y, z and scale
new Float:g_ring_color[RING_MAX][4];
new Float:g_menu_pos[RING_MAX][4]; // not read
new Float:g_ring_rot[RING_MAX][3];
new Float:g_ring_premove[RING_MAX][4]; // the first move, when the ring opens
new Float:g_ring_extension[RING_MAX][4]; // along this line
new Float:g_move_speed_to[RING_MAX]; // between a plane and the next, in ms
new Float:g_move_speed_ret[RING_MAX]; // not read
new g_menu_num[RING_MAX]; // planes of the ring
new g_ring_move_pending;
new g_premove_pending[RING_MAX];
new g_ring_move_pattern; // RINGMOVE_*
new Float:g_ring_spin[RING_MAX]; // radians in a frame
new Float:g_cloud_color[4];
new g_cloud;
new g_cloud_jitter[4]; // always 0
new Float:g_window_w;
new Float:g_window_h;
new g_cur_ring; // RING_*
new g_ring_move_tick[RING_MAX];
