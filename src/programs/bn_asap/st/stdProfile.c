/*
 * Colored bars at the bottom of the screen with the time that the parts of a frame take, and above them
 * the load of the processor in user and in system mode.
 */

#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <sys/times.h>
#include "programs/bn_asap/fw/fw.h"
#include "std.h"
#include "stll.h"

#define MAX_BARS 96 /* of the parts of a frame */
#define NUM_LOADS 2 /* user and system time */
#define MAX_MARKS 100
#define FRAME_USEC 16666
#define LOAD_FRAMES 10 /* between two measures of the load */

/* A triangle strip: two rectangles, one under the other. */
typedef struct {
	/* 0x00 */ stllGifTag tag;
	/* 0x10 */ stllAD_PRIM prim;
	/* 0x20 */ stllVertex vertices[6];
} BarPacket; /* size = 0xE0 */

/* The triangle that marks the end of a frame. */
typedef struct {
	/* 0x00 */ stllGifTag tag;
	/* 0x10 */ stllAD_PRIM prim;
	/* 0x20 */ stllVertex vertices[3];
} MarkPacket; /* size = 0x80 */

typedef struct {
	/* 0x00 */ int r;
	/* 0x04 */ int g;
	/* 0x08 */ int b;
} Color; /* size = 0xC */

typedef struct {
	/* 0x00 */ Color color;
	/* 0x0C */ Color light;
	/* 0x18 */ Color dark;
	/* 0x24 */ u_int start; /* microseconds from the start of the frame */
	/* 0x28 */ u_int end;
	/* 0x2C */ void *packetMemory;
	/* 0x30 */ BarPacket *packets[STLL_NUM_FRAME_BUFFERS];
	/* 0x38 */ char name[32];
} Bar; /* size = 0x58 */

static int barWidth = 512; /* of a whole frame, or of all the frames that the work took */
static int numBars = 0;
static int running = 0;
static int height = 40; /* of the bars from the bottom of the screen */
static u_char flags = STD_PROFILE_USER_LOAD | STD_PROFILE_SYSTEM_LOAD | STD_PROFILE_BARS;

/* For each load the time used and the end of the bar. */
static Color loadColors[NUM_LOADS * 2] = {
	{ 128, 96, 64 },
	{ 128, 0, 0 },
	{ 96, 48, 32 },
	{ 128, 0, 0 },
};

static char *loadNames[NUM_LOADS] = { "utime", "stime" };

static void *offsetPacketMemory;
static stllOffsetPacket *offsetPackets[STLL_NUM_FRAME_BUFFERS];
static Bar bars[MAX_BARS + NUM_LOADS * 2];
static void *markPacketMemory;
static MarkPacket *markPackets[STLL_NUM_FRAME_BUFFERS];
static int currentBuffer;
static struct timeval startTime;
static struct timeval currentTime;
static struct timezone timeZone;
static struct tms startTimes; /* at the last measure of the load */
static clock_t startClock;
static u_int frameCount;
static int loadTimes[NUM_LOADS];   /* clock ticks */
static int loadTargets[NUM_LOADS]; /* microseconds of a frame */
static int loads[NUM_LOADS];       /* go to the targets little by little */
static int loadClock;              /* ticks that loadTimes are part of */
static struct tms currentTimes; /* unused, but part of the layout */

static void DrawBar(long long frames, Bar *bar, int y16);
static void DrawMarks(long long frames);
static void InitOffsetPacket(stllOffsetPacket *packet);

#define LIGHTER(c) ((c) + 140 < 256 ? (c) + 140 : 255)
#define DARKER(c) ((c) - 60 >= 0 ? (c) - 60 : 0)

#define SET_COLORS(bar, red, green, blue) \
	{ \
		(bar).color.r = (red); \
		(bar).color.g = (green); \
		(bar).color.b = (blue); \
		(bar).light.r = LIGHTER(red); \
		(bar).light.g = LIGHTER(green); \
		(bar).light.b = LIGHTER(blue); \
		(bar).dark.r = DARKER(red); \
		(bar).dark.g = DARKER(green); \
		(bar).dark.b = DARKER(blue); \
	}

#define MICROSECONDS() \
	((currentTime.tv_sec - startTime.tv_sec) * 1000000 + (currentTime.tv_usec - startTime.tv_usec))

void stdProfile__Init(void)
{
	int i;
	int mark;
	int load;

	currentBuffer = 0;
	numBars = 0;
	startClock = times(&startTimes);
	barWidth = stllScreenWidth - 128;

	offsetPacketMemory = _stdMalloc(STLL_NUM_FRAME_BUFFERS * sizeof(stllOffsetPacket));
	offsetPackets[0] = offsetPacketMemory;
	offsetPackets[1] = offsetPackets[0] + 1;
	InitOffsetPacket(offsetPackets[0]);
	*offsetPackets[1] = *offsetPackets[0];

	for (i = 0; i < MAX_BARS + NUM_LOADS * 2; i++) {
		BarPacket *packet;
		u_int j;

		bars[i].packetMemory = _stdMalloc(STLL_NUM_FRAME_BUFFERS * sizeof(BarPacket));
		bars[i].packets[0] = bars[i].packetMemory;
		bars[i].packets[1] = (BarPacket *)bars[i].packetMemory + 1;
		packet = bars[i].packets[0];
		stllGif__MakeGifPacketHeader_PACKED_AD(&packet->tag, sizeof(BarPacket) / 16 - 1);
		STLL_SET_PRIM(&packet->prim, PS2_GS_PRIM_PRIM_TRISTRIP, PS2_GS_PRIM_IIP_GOURAUD, PS2_GS_PRIM_ABE_OFF,
		    PS2_GS_PRIM_FIX_NOFIXDDA);
		for (j = 0; j < 6; j++) {
			stllGs__RegisterAddrAndParameters(&packet->vertices[j].color, PS2_GS_RGBAQ, stllGsP_R, 0,
			    stllGsP_G, 0, stllGsP_B, 0, stllGsP_A, 128, stllGsEnd);
			stllGs__RegisterAddrAndParameters(&packet->vertices[j].position, PS2_GS_XYZ2, stllGsP_X, 0,
			    stllGsP_Y, 0, stllGsP_Z, -1, stllGsEnd);
		}
		*bars[i].packets[1] = *bars[i].packets[0];
	}

	markPacketMemory = _stdMalloc(STLL_NUM_FRAME_BUFFERS * MAX_MARKS * sizeof(MarkPacket));
	markPackets[0] = markPacketMemory;
	markPackets[1] = markPackets[0] + MAX_MARKS;
	for (mark = 0; mark < MAX_MARKS; mark++) {
		MarkPacket *packet = &markPackets[0][mark];
		u_int j;

		stllGif__MakeGifPacketHeader_PACKED_AD(&packet->tag, sizeof(MarkPacket) / 16 - 1);
		STLL_SET_PRIM(&packet->prim, PS2_GS_PRIM_PRIM_TRIANGLE, PS2_GS_PRIM_IIP_GOURAUD, PS2_GS_PRIM_ABE_OFF,
		    PS2_GS_PRIM_FIX_NOFIXDDA);
		for (j = 0; j < 3; j++) {
			stllGs__RegisterAddrAndParameters(&packet->vertices[j].color, PS2_GS_RGBAQ, stllGsP_R, 255,
			    stllGsP_G, 0, stllGsP_B, 0, stllGsP_A, 128, stllGsEnd);
			stllGs__RegisterAddrAndParameters(&packet->vertices[j].position, PS2_GS_XYZ2, stllGsP_X, 0,
			    stllGsP_Y, 0, stllGsP_Z, -1, stllGsEnd);
		}
		markPackets[1][mark] = markPackets[0][mark];
	}
	running = 0;

	for (load = 0; load < NUM_LOADS * 2; load += 2) {
		int r = loadColors[load].r;
		int g = loadColors[load].g;
		int b = loadColors[load].b;

		strcpy(bars[MAX_BARS + load].name, loadNames[load >> 1]);
		loadTargets[load >> 1] = 0;
		loadTimes[load >> 1] = 0;
		loadClock = startClock;
		SET_COLORS(bars[MAX_BARS + load], r, g, b);
		bars[MAX_BARS + load].start = 0;
		r = loadColors[load + 1].r;
		g = loadColors[load + 1].g;
		b = loadColors[load + 1].b;
		SET_COLORS(bars[MAX_BARS + load + 1], r, g, b);
		bars[MAX_BARS + load + 1].start = 0;
	}
	frameCount = 0;
}

void stdProfile__Terminate(void)
{
	int i;

	for (i = 0; i < MAX_BARS + NUM_LOADS * 2; i++)
		_stdFree(bars[i].packetMemory);
	_stdFree(offsetPacketMemory);
	_stdFree(markPacketMemory);
}

void stdProfile__Start(int r, int g, int b, const char *name)
{
	if (running)
		stdProfile__Stop();
	if (numBars < MAX_BARS) {
		running = 1;
		if (name) {
			strncpy(bars[numBars].name, name, sizeof(bars[numBars].name) - 1);
			bars[numBars].name[sizeof(bars[numBars].name) - 1] = '\0';
		} else {
			bars[numBars].name[0] = '\0';
		}
		SET_COLORS(bars[numBars], r, g, b);
		gettimeofday(&currentTime, &timeZone);
		bars[numBars].start = MICROSECONDS();
	}
}

void stdProfile__Stop(void)
{
	if (running && numBars < MAX_BARS) {
		gettimeofday(&currentTime, &timeZone);
		bars[numBars++].end = MICROSECONDS();
		running = 0;
	}
}

void stdProfile__Draw(void)
{
	struct tms now;
	u_int elapsed;
	u_int frames;
	int i;

	if (running)
		stdProfile__Stop();

	gettimeofday(&currentTime, &timeZone);
	elapsed = MICROSECONDS();
	stllDma__AddRefGifData(offsetPackets[currentBuffer], sizeof(stllOffsetPacket) / 16);
	frames = elapsed / FRAME_USEC + 1;

	if (flags & STD_PROFILE_BARS) {
		int j;

		for (j = 0; j < numBars; j++)
			DrawBar(frames, &bars[j], 0);
	}

	if (frameCount % LOAD_FRAMES == 0) {
		loadClock = times(&now) - startClock;
		loadTimes[0] = now.tms_utime - startTimes.tms_utime;
		loadTimes[1] = now.tms_stime - startTimes.tms_stime;
		for (i = 0; i < NUM_LOADS; i++)
			loadTargets[i] = loadTimes[i] * FRAME_USEC / loadClock;
	}

	for (i = 0; i < NUM_LOADS; i++) {
		loads[i] += (loadTargets[i] - loads[i]) / 16;
		bars[MAX_BARS + i * 2].end = loads[i];
		bars[MAX_BARS + i * 2 + 1].start = loads[i];
		bars[MAX_BARS + i * 2 + 1].end = loads[i] + 250;
		if (loadTimes[i])
			sprintf(bars[MAX_BARS + i * 2 + 1].name, " %d", loadTimes[i]);
		else
			bars[MAX_BARS + i * 2 + 1].name[0] = '\0';
		if ((i == 0 && (flags & STD_PROFILE_USER_LOAD)) || (i == 1 && (flags & STD_PROFILE_SYSTEM_LOAD))) {
			DrawBar(1, &bars[MAX_BARS + i * 2 + 1], -((i + 1) * 20) * 16);
			DrawBar(1, &bars[MAX_BARS + i * 2], -((i + 1) * 20) * 16);
		}
	}

	if (flags & STD_PROFILE_BARS)
		DrawMarks(frames);

	numBars = 0;
	currentBuffer ^= 1;
	if (frameCount % LOAD_FRAMES == 0)
		startClock = times(&startTimes);
	frameCount++;
}

void stdProfile__Begin(void)
{
	gettimeofday(&currentTime, &timeZone);
	startTime = currentTime;
	offsetPackets[currentBuffer]->xyoffset.d.OFX = stllXOffset16;
	offsetPackets[currentBuffer]->xyoffset.d.OFY = stllYOffset16;
	running = 0;
	stdProfile__Start(48, 48, 48, "Begin");
}

void stdProfile__SetHeight(int newHeight)
{
	height = newHeight;
}

int stdProfile__GetHeight(void)
{
	return height;
}

void stdProfile__SetFlags(u_char newFlags)
{
	flags = newFlags;
}

u_char stdProfile__GetFlags(void)
{
	return flags;
}

#define SET_VERTEX(v, c, x16, y16) \
	{ \
		(v)->color.d.R = (c).r; \
		(v)->color.d.G = (c).g; \
		(v)->color.d.B = (c).b; \
		(v)->color.d.A = 128; \
		(v)->position.d.X = (x16); \
		(v)->position.d.Y = (y16); \
	}

/* Draws a bar and its name; barWidth stands for the time of that many frames. */
static void DrawBar(long long frames, Bar *bar, int y16)
{
	int left = (stllScreenWidth - barWidth) / 2 + FW_GS_ORIGIN;
	int left16 = (left - stllScreenWidth / 2) * 16;
	int y = stllScreenHeight - height;
	int x16 = bar->start * barWidth / (float)FRAME_USEC * 16 / frames;
	int width16 = (float)(bar->end - bar->start) * barWidth / FRAME_USEC / frames * 16;
	BarPacket *packet;
	stllVertex *v;
	int x, top, colorY16, lightY16, darkY16, textY16, offset16;

	x = left16 + x16;
	top = y + FW_GS_ORIGIN;
	top -= stllScreenHeight / 2;

	packet = bar->packets[currentBuffer];
	colorY16 = top << 4;
	colorY16 += y16;
	v = &packet->vertices[0];
	SET_VERTEX(v, bar->color, x, colorY16);
	v = &packet->vertices[1];
	SET_VERTEX(v, bar->color, x + width16, colorY16);
	lightY16 = (top + 4) << 4;
	lightY16 += y16;
	v = &packet->vertices[2];
	SET_VERTEX(v, bar->light, x, lightY16);
	v = &packet->vertices[3];
	SET_VERTEX(v, bar->light, x + width16, lightY16);
	darkY16 = (top + 10) << 4;
	darkY16 += y16;
	v = &packet->vertices[4];
	SET_VERTEX(v, bar->dark, x, darkY16);
	v = &packet->vertices[5];
	SET_VERTEX(v, bar->dark, x + width16, darkY16);
	stllDma__AddRefGifData(bar->packets[currentBuffer], sizeof(BarPacket) / 16);

	textY16 = (stllScreenHeight - (height >> 1)) << 4;
	offset16 = y16 - 320;
	stdDrawChar__DrawString((stllScreenWidth - barWidth) / 2 * 16 + x16, textY16 + offset16, bar->name);
}

/* Draws a mark at the end of each frame. */
static void DrawMarks(long long frames)
{
	int left = (stllScreenWidth - barWidth) / 2 + FW_GS_ORIGIN;
	int left16 = (left - stllScreenWidth / 2) * 16;
	int y = stllScreenHeight - height + FW_GS_ORIGIN;
	int top = y - stllScreenHeight / 2;
	int top16 = (top - 6) * 16;
	int bottom16 = (top - 2) * 16;
	int i;

	for (i = 0; i <= frames && i + 1 <= MAX_MARKS; i++) {
		int leftX = ((int)((long long)(i * barWidth) / frames) - 3) * 16;
		int rightX = ((int)((long long)(i * barWidth) / frames) + 4) * 16;
		int middleX = (int)((long long)(i * barWidth) / frames) * 16;
		MarkPacket *packet;
		stllVertex *v;

		packet = &markPackets[currentBuffer][i];
		v = &packet->vertices[0];
		v->position.d.X = left16 + leftX;
		v->position.d.Y = top16;
		v = &packet->vertices[1];
		v->position.d.X = left16 + rightX;
		v->position.d.Y = top16;
		v = &packet->vertices[2];
		v->position.d.X = left16 + middleX;
		v->position.d.Y = bottom16;
		stllDma__AddRefGifData(&markPackets[currentBuffer][i], sizeof(MarkPacket) / 16);
	}
}

static void InitOffsetPacket(stllOffsetPacket *packet)
{
	stllGif__MakeGifPacketHeader_PACKED_AD(&packet->tag, 1);
	stllGs__RegisterAddrAndParameters(&packet->xyoffset, stllGsXYOFFSET, stllGsEnd);
}
