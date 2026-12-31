/*
 * gm_window: the GS render target of the gm_* layer.
 */

#include "programs/bn_asap/fw/fw.h"
#include "programs/bn_asap/fw/fw_gsenv.h"
#include "gfx/gm_window.h"
#include "programs/bn_asap/gfx/gm_types.h"

/* Bit of the GS FRAME and ZBUF registers: the pixels are of 16 bits. */
#define GS_PSM_16BIT 0x02000000

/* Bits of gm_window::m_state. */
#define GM_WINDOW_INIT 1

/* Size of the texture that get_gs_tex0() makes of the frame buffer, a power of two (its exponent goes in TEX0). */
#define FRAME_TEXTURE_LOG2 10
#define FRAME_TEXTURE_SIZE (1 << FRAME_TEXTURE_LOG2)

gm_window::gm_window()
{
	m_gsFrame = 0;
	m_gsZbuf = 0;
	m_offsetX2 = FW_GS_ORIGIN - GM_DEFAULT_WIDTH / 2;
	m_offsetX1 = FW_GS_ORIGIN - GM_DEFAULT_WIDTH / 2;
	m_offsetY2 = FW_GS_ORIGIN - GM_DEFAULT_HEIGHT / 2;
	m_offsetY1 = FW_GS_ORIGIN - GM_DEFAULT_HEIGHT / 2;
	m_width2 = GM_DEFAULT_WIDTH;
	m_width1 = GM_DEFAULT_WIDTH;
	m_height2 = GM_DEFAULT_HEIGHT;
	m_height1 = GM_DEFAULT_HEIGHT;
	m_flags = 0;
	m_state = 0;
	m_frameAlign = 32;
	m_zbufAlign = 16;
}

gm_window::~gm_window()
{
	term();
}

int gm_window::init(int flags)
{
	m_flags = flags;
	m_state |= GM_WINDOW_INIT;
	update();
	return 1;
}

void gm_window::term()
{
	m_state &= ~GM_WINDOW_INIT;
}

void gm_window::update()
{
	int width, height;
	fwGetScreenSize(&width, &height);

	int offX = FW_GS_ORIGIN - width / 2;
	m_offsetX2 = offX;
	m_offsetX1 = offX;
	int offY = FW_GS_ORIGIN - height / 2;
	m_offsetY2 = offY;
	m_offsetY1 = offY;
	m_width2 = width;
	m_width1 = width;
	m_height2 = height;
	m_height1 = height;

	if (fwGsGetValueFRAME(&m_gsFrame))
		m_frameAlign = (m_gsFrame & GS_PSM_16BIT) ? 16 : 32;
	if (fwGsGetValueZBUF(&m_gsZbuf))
		m_zbufAlign = (m_gsZbuf & GS_PSM_16BIT) ? 16 : 32;
}

void gm_window::get_gs_frame(int *out)
{
	out[0] = (int)m_gsFrame;
	out[1] = 0;
}

void gm_window::get_gs_zbuf(int *out)
{
	out[0] = (int)m_gsZbuf;
	out[1] = 0;
}

void gm_window::get_gs_tex0(int *out)
{
	/* TEX0 that samples the frame buffer as a texture of FRAME_TEXTURE_SIZE (TBP0 = FBP * 32,
	   TBW = FBW, same PSM). */
	int v = (int)m_gsFrame;
	unsigned fbp = (v & 0x1ff) << 5;
	unsigned fbw = (v >> 16) & 0x3f;
	unsigned psm = (v >> 24) & 0x3f;
	fbw <<= 14;
	fbw |= (unsigned)FRAME_TEXTURE_LOG2 << 30 | FRAME_TEXTURE_LOG2 << 26; /* TH, TW */
	fbp |= fbw;
	psm <<= 20;
	fbp |= psm;
	out[0] = (int)fbp;
	out[1] = FRAME_TEXTURE_LOG2 >> 2; /* the rest of TH */
}

/* Screen size as a fraction of that texture. */
void gm_window::get_nonpow2(float *out)
{
	out[0] = (float)m_width1 * (1.0f / FRAME_TEXTURE_SIZE);
	out[1] = (float)m_height1 * (1.0f / FRAME_TEXTURE_SIZE);
}
