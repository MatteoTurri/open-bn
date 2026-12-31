/*
 * myPad: PS2 game pad through the Linux pad driver (/dev/ps2padNM): open
 * refcounts, the init/query state machine, button and analog stick reading
 * with auto-repeat and smoothing, and the actuators. bn has a newer version
 * that also takes a mask of buttons to report as held.
 */

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/ps2/pad.h>

#include "mypad.h"

/* Steps of m_state; a pad that lacks a feature skips to PAD_STATE_READY. */
enum {
	PAD_STATE_RESET = 0,            /* waits for a pad */
	PAD_STATE_MODE_ID = 1,          /* waits for the mode id and asks the extended one */
	PAD_STATE_MODE_EXID = 2,        /* branches on the type of the pad */
	PAD_STATE_MODE_TABLE = 40,      /* digital pad: does it have other modes? */
	PAD_STATE_SET_ANALOG = 41,
	PAD_STATE_SET_ANALOG_WAIT = 42,
	PAD_STATE_PRESS_INFO = 70,      /* analog pad: does it have pressure sensitive buttons? */
	PAD_STATE_PRESS_ENTER = 76,
	PAD_STATE_PRESS_WAIT = 77,
	PAD_STATE_ALIGN_SET = 80,
	PAD_STATE_ALIGN_WAIT = 81,
	PAD_STATE_ACT_SET = 82,
	PAD_STATE_ACT_WAIT = 83,
	PAD_STATE_READY = 99            /* reads the buttons */
};

/* Calls of GetData before a request that stays busy is given up. */
#define PAD_RETRIES 31

/* Values of m_repeatState. */
enum {
	PAD_REPEAT_IDLE,
	PAD_REPEAT_WAIT, /* waits for the first repetition */
	PAD_REPEAT_ON
};

/* Calls of GetData before the first repetition and between the others. */
#define PAD_REPEAT_DELAY 10
#define PAD_REPEAT_INTERVAL 2

/* The sticks have no effect up to this distance from the center. */
#define PAD_DEAD_ZONE 20

/* The sticks move a point in a rectangle of this size; the speed grows with the square of the tilt. */
#define PAD_POSITION_WIDTH 640.0f
#define PAD_POSITION_HEIGHT 896.0f
#define PAD_POSITION_SPEED 0.002f

int myPad::aOpenCount[2][8];

/* The driver struct ps2pad_act (len + 32 bytes of data); the driver uses
 * PAD_ACTUATORS of the 32 bytes. */
struct myPadActReq {
	int count;
	union {
		myPadAct6 act;
		unsigned char data[32];
	};
};

/* Pad driver request results, one per step of the init sequence. */
static int s_setModeStat;
static int s_pressModeInfo;
static int s_pressModeStat;
static int s_actAlignStat;
static myPadActReq s_initActReq;
static int s_setActStat;
static myPadActReq s_actReq;

void myPad::Init()
{
	int i, j, next;

	i = 0;
	do {
		next = i + 1;
		j = 7;
		do {
			aOpenCount[i][j] = 0;
			j--;
		} while (j >= 0);
		i = next;
	} while (i < 2);
}

/* Opens the two devices ("/dev/ps2pad%d%d" RW/NONBLOCK, "/dev/ps2padstat"
 * NONBLOCK), increments the open refcount, resets the button values and
 * initializes the remaining fields. */
myPad::myPad(int port, int slot)
{
	char path[128];

	sprintf(path, "/dev/ps2pad%d%d", port, slot);
	m_fd = open(path, O_RDWR | O_NONBLOCK);
	if (m_fd >= 0) {
		sprintf(path, "/dev/ps2padstat");
		m_fdStat = open(path, O_RDONLY | O_NONBLOCK);
		if (m_fdStat < 0) {
			close(m_fd);
			m_fd = -1;
			return;
		}
		m_state = PAD_STATE_RESET;
		m_lastMode = 0;
		m_analog = 0;
		m_pressMode = 0;
		aOpenCount[port][slot]++;
		m_port = port;
		m_slot = slot;
		_InitButtonValues();
		_InitButtonValues2();
		m_rightY = 0;
		m_rightX = 0;
		m_leftY = 0;
		m_leftX = 0;
		m_buttonHistory[5] = 0;
		m_buttonHistory[4] = 0;
		m_buttonHistory[3] = 0;
		m_buttonHistory[2] = 0;
		m_buttonHistory[1] = 0;
		m_buttonHistory[0] = 0;
		m_toggle = 0;
		m_togglePrev = 0;
		m_actAlignData[0] = 0;
		m_actAlignData[1] = 1;
		m_actAlignData[2] = 255;
		m_actAlignData[3] = 255;
		m_actAlignData[4] = 255;
		m_actAlignData[5] = 255;
		m_act.b[0] = 0;
		float z = 0.0f;
		m_floatArr[6] = z;
		m_act.b[1] = 0;
		m_floatArr[4] = z;
		m_floatArr[2] = z;
		m_floatArr[0] = z;
		m_floatArr[7] = z;
		m_floatArr[5] = z;
		m_floatArr[3] = z;
		m_floatArr[1] = z;
	}
}

/* Closes the two fds (if open) and decrements the open refcount. */
myPad::~myPad()
{
	if (m_fdStat >= 0) /* NOTE: bug: m_fdStat, m_port and m_slot are unset if the pad was not opened. */
		close(m_fdStat);
	if (m_fd >= 0)
		close(m_fd);
	aOpenCount[m_port][m_slot]--;
}

/*
 * Runs one step of the initialization of the pad (m_state), or reads the buttons
 * once it is done; to be called every frame. A digital pad with a mode table is
 * switched to analog first; _MakeSmooth always runs at the end.
 */
void myPad::GetData()
{
	if (m_fd < 0)
		return;

	switch (m_state) {
	case PAD_STATE_RESET:
		_InitButtonValues();
		m_analog = 0;
		m_pressMode = 0;
		ioctl(m_fd, PS2PAD_IOCGETSTAT, &m_readMode);
		if (m_readMode == PS2PAD_STAT_NOTCON)
			break;
		if (m_readMode == PS2PAD_STAT_ERROR)
			break;
		if (m_readMode == PS2PAD_STAT_BUSY)
			break;
		m_retry = 0;
		m_modeInfo.term = PS2PAD_MODECURID;
		ioctl(m_fd, PS2PAD_IOCMODEINFO, &m_modeInfo);
		m_state = m_state + 1;
		break;
	case PAD_STATE_MODE_ID:
		m_padId = 0;
		if ((m_modeInfo.result & 0xf) == 0) {
			m_state = PAD_STATE_RESET;
			break;
		}
		m_padId = m_modeInfo.result & 0xff;
		m_modeInfo.term = PS2PAD_MODECUREXID;
		ioctl(m_fd, PS2PAD_IOCMODEINFO, &m_modeInfo);
		m_state = m_state + 1;
		break;
	case PAD_STATE_MODE_EXID:
		if (m_modeInfo.result > 0)
			m_padId = m_modeInfo.result;
		switch (m_padId) {
		case PS2PAD_TYPE_DIGITAL:
			m_state = PAD_STATE_MODE_TABLE;
			break;
		case PS2PAD_TYPE_DUALSHOCK:
			m_state = PAD_STATE_PRESS_INFO;
			break;
		default:
			m_state = PAD_STATE_READY;
			break;
		}
		break;
	case PAD_STATE_MODE_TABLE: {
		struct ps2pad_modeinfo req;

		req.term = PS2PAD_MODETABLE;
		req.offs = -1;
		ioctl(m_fd, PS2PAD_IOCMODEINFO, &req);
		if (req.result == 0) {
			m_state = PAD_STATE_READY;
			break;
		}
		m_state = m_state + 1;
		break;
	}
	case PAD_STATE_SET_ANALOG:
		m_mode.offs = 1;
		m_mode.lock = 3;
		ioctl(m_fd, PS2PAD_IOCSETMODE, &m_mode);
		m_state = m_state + 1;
		break;
	case PAD_STATE_SET_ANALOG_WAIT:
		ioctl(m_fd, PS2PAD_IOCGETREQSTAT, &s_setModeStat);
		if (s_setModeStat == PS2PAD_RSTAT_FAILED)
			m_state = PAD_STATE_RESET;
		if (s_setModeStat != PS2PAD_RSTAT_COMPLETE)
			break;
		m_analog = 1;
		m_state = PAD_STATE_PRESS_INFO;
		break;
	case PAD_STATE_PRESS_INFO:
		m_analog = 1;
		ioctl(m_fd, PS2PAD_IOCPRESSMODEINFO, &s_pressModeInfo);
		if (s_pressModeInfo != 1) {
			m_state = PAD_STATE_READY;
			break;
		}
		m_state = PAD_STATE_PRESS_ENTER;
		break;
	case PAD_STATE_PRESS_ENTER:
		ioctl(m_fd, PS2PAD_IOCENTERPRESSMODE);
		m_state = m_state + 1;
		break;
	case PAD_STATE_PRESS_WAIT:
		ioctl(m_fd, PS2PAD_IOCGETREQSTAT, &s_pressModeStat);
		if (s_pressModeStat == PS2PAD_RSTAT_FAILED) {
			m_state = PAD_STATE_RESET;
			break;
		}
		if (s_pressModeStat == PS2PAD_RSTAT_COMPLETE) {
			m_pressMode = 1;
			m_state = PAD_STATE_ALIGN_SET;
			break;
		}
		m_retry = m_retry + 1;
		if (m_retry < PAD_RETRIES)
			break;
		m_state = PAD_STATE_RESET;
		break;
	case PAD_STATE_ALIGN_SET:
		m_actAlign.len = PAD_ACTUATORS;
		memset(m_actAlign.data, 0, sizeof m_actAlign.data);
		memcpy(m_actAlign.data, m_actAlignData, sizeof m_actAlignData);
		ioctl(m_fd, PS2PAD_IOCSETACTALIGN, &m_actAlign);
		m_state = m_state + 1;
		break;
	case PAD_STATE_ALIGN_WAIT:
		ioctl(m_fd, PS2PAD_IOCGETREQSTAT, &s_actAlignStat);
		if (s_actAlignStat == PS2PAD_RSTAT_FAILED) {
			m_state = PAD_STATE_RESET;
			break;
		}
		if (s_actAlignStat != PS2PAD_RSTAT_COMPLETE) {
			m_retry = m_retry + 1;
			if (m_retry < PAD_RETRIES)
				break;
			m_state = PAD_STATE_READY;
			break;
		}
		m_state = m_state + 1;
		break;
	case PAD_STATE_ACT_SET:
		s_initActReq.count = PAD_ACTUATORS;
		s_initActReq.act = m_act;
		ioctl(m_fd, PS2PAD_IOCSETACT, &s_initActReq);
		m_state = m_state + 1;
		break;
	case PAD_STATE_ACT_WAIT:
		ioctl(m_fd, PS2PAD_IOCGETREQSTAT, &s_setActStat);
		if (s_setActStat == PS2PAD_RSTAT_FAILED) {
			m_state = m_state - 1;
			break;
		}
		if (s_setActStat == PS2PAD_RSTAT_COMPLETE) {
			m_state = PAD_STATE_READY;
			break;
		}
		m_retry = m_retry + 1;
		if (m_retry < PAD_RETRIES)
			break;
		m_state = PAD_STATE_READY;
		break;
	default:
		ioctl(m_fd, PS2PAD_IOCGETSTAT, &m_readMode);
		if (m_readMode == PS2PAD_STAT_ERROR)
			m_state = PAD_STATE_RESET;
		if (m_readMode == PS2PAD_STAT_NOTCON)
			m_state = PAD_STATE_RESET;
		if (m_readMode != PS2PAD_STAT_READY)
			break;
		pad_button_read();
		if (m_lastMode != 0 && m_lastMode != m_prevMode) {
			m_lastMode = 0;
			m_state = PAD_STATE_RESET;
		}
		m_lastMode = m_prevMode;
		break;
	}
	_MakeSmooth();
}

/* Sets the force of actuator actNo, clamped to 255, and sends the whole m_act array. */
void myPad::SetAct(int actNo, int strength)
{
	if (actNo < PAD_ACTUATORS) {
		if (strength > 255)
			strength = 255;
		m_act.b[actNo] = strength;
		s_actReq.count = PAD_ACTUATORS;
		s_actReq.act = m_act;
		ioctl(m_fd, PS2PAD_IOCSETACT, &s_actReq);
	}
}

/* Angle of the stick: 0 up, positive to the right. */
float myPad::CalcStickAngle(unsigned char x, unsigned char y)
{
	float fx = (float)((int)x - PAD_AXIS_CENTER);
	float fy = (float)(PAD_AXIS_CENTER - (int)y);
	return (float)atan2(fx, fy);
}

/* Distance of the stick from the center: 0 to 1 along the axes. */
float myPad::CalcStickSlantAngle(unsigned char x, unsigned char y)
{
	int dx = x - PAD_AXIS_CENTER;
	int dy = y - PAD_AXIS_CENTER;

	dx *= dx;
	dy *= dy;
	return (float)(sqrt((double)(float)(dx + dy)) * (1.0 / PAD_AXIS_CENTER));
}

/*
 * Reads a packet of the driver into the fields from m_bufStat on, computes the
 * pressed and released buttons, runs the auto-repeat and moves the two points
 * driven by the sticks.
 * Packet: status, mode, two bytes of buttons, RX, RY, LX, LY, then the pressures
 * of right, left, up, down, triangle, circle, cross, square, L1, R1, L2, R2.
 */
void myPad::pad_button_read()
{
	myPadBtn cur;
	myPadBtn prevBtn;
	myPadBtn chg;
	short dx, dy;
	unsigned char c;

	if (read(m_fd, &m_bufStat, PS2PAD_DATASIZE) == 0)
		return;
	if (m_bufStat != 0)
		return;
	m_prevBtn = m_buttons[0].w;
	m_buttons[0].w = ~m_bufBtn;
	m_prevMode = m_bufMode;

	cur = m_buttons[0];
	prevBtn.w = m_prevBtn;
	chg.w = cur.w ^ prevBtn.w;
	m_buttons[2].w = cur.w & chg.w;
	m_buttons[3].w = prevBtn.w & chg.w;
	switch (m_repeatState) {
	case PAD_REPEAT_IDLE:
		if (cur.w != 0) {
			m_repeatBtn = cur.w;
			m_repeatCount = PAD_REPEAT_DELAY;
			m_repeatState = PAD_REPEAT_WAIT;
			m_buttons[1].w = cur.w;
		} else {
			m_buttons[1].w = 0;
		}
		break;
	case PAD_REPEAT_WAIT:
		if ((m_repeatBtn & cur.w) != 0) {
			m_repeatCount--;
			if (m_repeatCount <= 0) {
				m_repeatCount = PAD_REPEAT_INTERVAL;
				m_repeatState = PAD_REPEAT_ON;
			}
			m_buttons[1].w = 0;
		} else {
			m_repeatState = PAD_REPEAT_IDLE;
			m_buttons[1].w = cur.w;
		}
		break;
	case PAD_REPEAT_ON:
		if ((m_repeatBtn & cur.w) != 0) {
			m_repeatCount--;
			if (m_repeatCount == 0) {
				m_repeatCount = PAD_REPEAT_INTERVAL;
				m_buttons[1].w = cur.w;
			} else {
				m_buttons[1].w = 0;
			}
		} else {
			m_repeatState = PAD_REPEAT_IDLE;
			m_buttons[1].w = cur.w;
		}
		break;
	}

	if (m_analog == 0) {
		unsigned char *p = &m_bufStat;

		p[4] = PAD_AXIS_CENTER;
		p[5] = PAD_AXIS_CENTER;
		p[6] = PAD_AXIS_CENTER;
		m_neutral[3] = PAD_AXIS_CENTER;
	}
	m_buttonHistory[0] = m_buttonHistory[1];
	m_buttonHistory[1] = m_buttons[0].w & PAD_L3;
	m_buttonHistory[2] = m_buttonHistory[3];
	m_buttonHistory[3] = m_buttons[0].w & PAD_L1;
	m_buttonHistory[4] = m_buttonHistory[5];
	m_buttonHistory[5] = m_buttons[0].w & PAD_L2;
	m_togglePrev = m_toggle;
	if (m_buttons[2].w & PAD_L3)
		m_toggle = m_toggle ^ 1;

	dx = 0;
	dy = 0;
	c = m_neutral[2];
	if (c < PAD_AXIS_CENTER - PAD_DEAD_ZONE)
		dx = c - (PAD_AXIS_CENTER - PAD_DEAD_ZONE);
	else if (c >= PAD_AXIS_CENTER + PAD_DEAD_ZONE + 1)
		dx = c - (PAD_AXIS_CENTER + PAD_DEAD_ZONE);
	c = m_neutral[3];
	if (c < PAD_AXIS_CENTER - PAD_DEAD_ZONE)
		dy = c - (PAD_AXIS_CENTER - PAD_DEAD_ZONE);
	else if (c >= PAD_AXIS_CENTER + PAD_DEAD_ZONE + 1)
		dy = c - (PAD_AXIS_CENTER + PAD_DEAD_ZONE);

	{
		float fx = (float)dx;
		float sx = 1.0f;

		m_floatArr[0] = m_floatArr[1];
		if (fx < 0.0f)
			sx = -1.0f;
		m_floatArr[1] = m_floatArr[1] + sx * fx * fx * PAD_POSITION_SPEED;
		if (m_floatArr[1] < 0.0f)
			m_floatArr[1] = 0.0f;
		else if (m_floatArr[1] > PAD_POSITION_WIDTH)
			m_floatArr[1] = PAD_POSITION_WIDTH;
		m_leftXPrev = m_leftX;
		m_leftX = (int)(m_floatArr[1] + 0.5f);
	}

	{
		float fy = (float)dy;
		float sy = 1.0f;

		m_floatArr[2] = m_floatArr[3];
		if (fy < 0.0f)
			sy = -1.0f;
		m_floatArr[3] = m_floatArr[3] + sy * fy * fy * PAD_POSITION_SPEED;
		if (m_floatArr[3] < 0.0f)
			m_floatArr[3] = 0.0f;
		else if (m_floatArr[3] > PAD_POSITION_HEIGHT)
			m_floatArr[3] = PAD_POSITION_HEIGHT;
		m_leftYPrev = m_leftY;
		m_leftY = (int)(m_floatArr[3] + 0.5f);
	}

	dx = 0;
	dy = 0;
	c = m_neutral[0];
	if (c < PAD_AXIS_CENTER - PAD_DEAD_ZONE)
		dx = c - (PAD_AXIS_CENTER - PAD_DEAD_ZONE);
	else if (c >= PAD_AXIS_CENTER + PAD_DEAD_ZONE + 1)
		dx = c - (PAD_AXIS_CENTER + PAD_DEAD_ZONE);
	c = m_neutral[1];
	if (c < PAD_AXIS_CENTER - PAD_DEAD_ZONE)
		dy = c - (PAD_AXIS_CENTER - PAD_DEAD_ZONE);
	else if (c >= PAD_AXIS_CENTER + PAD_DEAD_ZONE + 1)
		dy = c - (PAD_AXIS_CENTER + PAD_DEAD_ZONE);

	{
		float fx = (float)dx;
		float sx = 1.0f;

		m_floatArr[4] = m_floatArr[5];
		if (fx < 0.0f)
			sx = -1.0f;
		m_floatArr[5] = m_floatArr[5] + sx * fx * fx * PAD_POSITION_SPEED;
		if (m_floatArr[5] < 0.0f)
			m_floatArr[5] = 0.0f;
		else if (m_floatArr[5] > PAD_POSITION_WIDTH)
			m_floatArr[5] = PAD_POSITION_WIDTH;
		m_rightXPrev = m_rightX;
		m_rightX = (int)(m_floatArr[5] + 0.5f);
	}

	{
		float fy = (float)dy;
		float sy = 1.0f;

		m_floatArr[6] = m_floatArr[7];
		if (fy < 0.0f)
			sy = -1.0f;
		m_floatArr[7] = m_floatArr[7] + sy * fy * fy * PAD_POSITION_SPEED;
		if (m_floatArr[7] < 0.0f)
			m_floatArr[7] = 0.0f;
		else if (m_floatArr[7] > PAD_POSITION_HEIGHT)
			m_floatArr[7] = PAD_POSITION_HEIGHT;
		m_rightYPrev = m_rightY;
		m_rightY = (int)(m_floatArr[7] + 0.5f);
	}
}

/* Exponential moving average over 16 channels: the first 4 (the axes)
 * with weight 1/4, the other 12 (pressure sensitive buttons) with weight 1/16. The
 * axes go out as LY, LX, RY, RX; the pressures as right, left, up, down, circle,
 * square, triangle, cross, L1, L2, R1, R2. */
void myPad::_MakeSmooth()
{
	m_axisSmooth[0] += (m_neutral[3] - m_axisSmooth[0]) >> 2;
	m_axis[0] = m_axisSmooth[0];
	m_axisSmooth[1] += (m_neutral[2] - m_axisSmooth[1]) >> 2;
	m_axis[1] = m_axisSmooth[1];
	m_axisSmooth[2] += (m_neutral[1] - m_axisSmooth[2]) >> 2;
	m_axis[2] = m_axisSmooth[2];
	m_axisSmooth[3] += (m_neutral[0] - m_axisSmooth[3]) >> 2;
	m_axis[3] = m_axisSmooth[3];
	m_pressSmooth[0] += (m_neutral[4] - m_pressSmooth[0]) >> 4;
	m_press[0] = m_pressSmooth[0];
	m_pressSmooth[1] += (m_neutral[5] - m_pressSmooth[1]) >> 4;
	m_press[1] = m_pressSmooth[1];
	m_pressSmooth[2] += (m_neutral[6] - m_pressSmooth[2]) >> 4;
	m_press[2] = m_pressSmooth[2];
	m_pressSmooth[3] += (m_neutral[7] - m_pressSmooth[3]) >> 4;
	m_press[3] = m_pressSmooth[3];
	m_pressSmooth[4] += (m_neutral[9] - m_pressSmooth[4]) >> 4;
	m_press[4] = m_pressSmooth[4];
	m_pressSmooth[5] += (m_neutral[11] - m_pressSmooth[5]) >> 4;
	m_press[5] = m_pressSmooth[5];
	m_pressSmooth[6] += (m_neutral[8] - m_pressSmooth[6]) >> 4;
	m_press[6] = m_pressSmooth[6];
	m_pressSmooth[7] += (m_neutral[10] - m_pressSmooth[7]) >> 4;
	m_press[7] = m_pressSmooth[7];
	m_pressSmooth[8] += (m_neutral[12] - m_pressSmooth[8]) >> 4;
	m_press[8] = m_pressSmooth[8];
	m_pressSmooth[9] += (m_neutral[14] - m_pressSmooth[9]) >> 4;
	m_press[9] = m_pressSmooth[9];
	m_pressSmooth[10] += (m_neutral[13] - m_pressSmooth[10]) >> 4;
	m_press[10] = m_pressSmooth[10];
	m_pressSmooth[11] += (m_neutral[15] - m_pressSmooth[11]) >> 4;
	m_press[11] = m_pressSmooth[11];
}

/* Resets the buttons, the auto-repeat state and the analog values of the packet. */
void myPad::_InitButtonValues()
{
	unsigned char *p = &m_bufStat;
	m_buttons[3].w = 0;
	m_buttons[2].w = 0;
	m_buttons[1].w = 0;
	m_buttons[0].w = 0;
	m_repeatState = PAD_REPEAT_IDLE;
	m_repeatBtn = 0;
	m_repeatCount = 0;
	m_prevBtn = 0;
	p[4] = PAD_AXIS_CENTER;
	p[5] = PAD_AXIS_CENTER;
	p[6] = PAD_AXIS_CENTER;
	m_neutral[3] = PAD_AXIS_CENTER;
	p[19] = 0;
	p[17] = 0;
	p[18] = 0;
	p[16] = 0;
	p[14] = 0;
	p[12] = 0;
	p[15] = 0;
	p[13] = 0;
	p[11] = 0;
	p[10] = 0;
	p[9] = 0;
	m_neutral[4] = 0;
}

/* Resets the smoothed axes and pressures, and the state of the filter. */
void myPad::_InitButtonValues2()
{
	m_axisSmooth[3] = PAD_AXIS_CENTER;
	m_axisSmooth[2] = PAD_AXIS_CENTER;
	m_axisSmooth[1] = PAD_AXIS_CENTER;
	m_axisSmooth[0] = PAD_AXIS_CENTER;
	m_pressSmooth[11] = 0;
	m_pressSmooth[10] = 0;
	m_pressSmooth[9] = 0;
	m_pressSmooth[8] = 0;
	m_pressSmooth[7] = 0;
	m_pressSmooth[6] = 0;
	m_pressSmooth[5] = 0;
	m_pressSmooth[4] = 0;
	m_pressSmooth[3] = 0;
	m_pressSmooth[2] = 0;
	m_pressSmooth[1] = 0;
	m_pressSmooth[0] = 0;
	m_axis[3] = PAD_AXIS_CENTER;
	m_axis[2] = PAD_AXIS_CENTER;
	m_axis[1] = PAD_AXIS_CENTER;
	m_axis[0] = PAD_AXIS_CENTER;
	m_press[11] = 0;
	m_press[10] = 0;
	m_press[9] = 0;
	m_press[8] = 0;
	m_press[7] = 0;
	m_press[6] = 0;
	m_press[5] = 0;
	m_press[4] = 0;
	m_press[3] = 0;
	m_press[2] = 0;
	m_press[1] = 0;
	m_press[0] = 0;
}
