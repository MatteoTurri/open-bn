/*
 * GS device of the fw framework: open/reset/close (private copies of parts of
 * libps2dev), the registered double buffer and its per-frame flip, the
 * console switching and the three callback queues.
 */

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/ioctl.h>
#include <linux/ps2/gs.h>
#include <linux/ps2/dev.h>
#include <linux/ps2/ee.h>
#include "ps2gs.h"
#include "ps2vpu.h"
#include "fw_libgraph.h"
#include "fw.h"
#include "fw_ev.h"
#include "fw_gsdev.h"
#include "fw_pk.h"
#include "programs/bn_asap/gfx/tm.h"

#define FW_CB_MAX 1024 /* callbacks per hook */

/* Mode of fwVc_gsReset after the two of ps2_gs_reset(). */
#define FW_VC_RESET_GIF 2

/* Callbacks registered on one of the three framework hooks. */
typedef struct {
	int count;
	void (*slots[FW_CB_MAX])(void);
} fwCbQueue;

int g_fd_gs;
ps2_vpu *g_vpu1;
static pthread_mutex_t g_fwGsRegMutex;
fwCbQueue preGsSync;
fwCbQueue postGsSync;
fwCbQueue preDmaKick;

/* Registered double buffer and crtBlend pair; -1 = no buffer. */
static int g_fwGsDBufDisp = -1;
static int g_fwGsDBufDraw = -1;
static int g_fwGsDBufFlag = -1;
static int g_fwGsCrtDisp = -1;
static int g_fwGsCrtSpare = -1;

/* Console switching: the two functions get g_fwVcShown, 1 while the program has the console, and
 * g_fwVcStatus, always 0; the program exits when one of them returns 0 or less. */
static int g_fwVcEnable = 0;
static int g_fwVcShown = -1;
static int g_fwVcStatus = -1;
static int (*g_fwVcAcquireFunc)(int shown, int status) = 0;
static int (*g_fwVcReleaseFunc)(int shown, int status) = 0;

static int g_fwGsNotReadyFrames = 0;
static int g_fwGsPackerReady = 0;

int fwGsReleaseDevice(void)
{
	if (g_vpu1) {
		ps2_vpu_close(g_vpu1);
		g_vpu1 = 0;
	}
	if (g_fd_gs >= 0) {
		ps2_gs_close();
		g_fd_gs = -1;
	}
	return 0;
}

/* Closes the devices when the console switches away from the program. */
static int fwVc_releaseSignal(void)
{
	fwGsReleaseDevice();
	if (g_fwVcReleaseFunc) {
		g_fwVcShown = 0;
		g_fwVcStatus = 0;
		if (g_fwVcReleaseFunc(g_fwVcShown, g_fwVcStatus) <= 0)
			exit(1);
	}
	return 0;
}

/* Registers the double buffer triple under the mutex; always returns 1. */
int fwGsRegistDBuf(int disp, int draw, int flag)
{
	pthread_mutex_lock(&g_fwGsRegMutex);
	g_fwGsDBufDisp = disp;
	g_fwGsDBufDraw = draw;
	g_fwGsDBufFlag = flag;
	pthread_mutex_unlock(&g_fwGsRegMutex);
	return 1;
}

/* Reads the registered double buffer into disp/draw; returns its flag, or -1 if either is unset. */
int fwGsCheckRegDBuf(int *disp, int *draw)
{
	int result;

	pthread_mutex_lock(&g_fwGsRegMutex);
	*disp = g_fwGsDBufDisp;
	*draw = g_fwGsDBufDraw;
	result = g_fwGsDBufFlag;
	if (g_fwGsDBufDisp < 0 || g_fwGsDBufDraw < 0)
		result = -1;
	pthread_mutex_unlock(&g_fwGsRegMutex);
	return result;
}

/* Registers the crtBlend pair under the mutex; always returns 1. */
int fwGsRegistCrtBlendBuf(int disp, int spare)
{
	pthread_mutex_lock(&g_fwGsRegMutex);
	g_fwGsCrtDisp = disp;
	g_fwGsCrtSpare = spare;
	pthread_mutex_unlock(&g_fwGsRegMutex);
	return 1;
}

/* As fwGsCheckRegDBuf on the crtBlend pair, returning 0 on success. */
int fwGsCheckCrtBlendBuf(int *disp, int *spare)
{
	int result;

	pthread_mutex_lock(&g_fwGsRegMutex);
	*disp = g_fwGsCrtDisp;
	*spare = g_fwGsCrtSpare;
	result = 0;
	if (g_fwGsCrtDisp < 0 || g_fwGsCrtSpare < 0)
		result = -1;
	pthread_mutex_unlock(&g_fwGsRegMutex);
	return result;
}

/* Puts one buffer of the crtBlend pair, `spare` on odd frames, and returns the other one. */
int fwGsFlipCrtBlendBuf(int disp, int spare, int count)
{
	int front, back;

	if (count & 1) {
		front = spare;
		back = disp;
	} else {
		front = disp;
		back = spare;
	}
	fwGsPutCrtBlendEnv(front);
	return back;
}

/* Resets the four environment stacks and pushes draw/clear of the current draw
 * kick base buffer. The argument is not used. */
int fwGsClearDrawBuf(int handle)
{
	fwGsResetTexStack();
	fwGsResetTransStack();
	fwGsResetClearStack();
	fwGsResetDrawStack();
	fwGsPushDrawEnv(fwGsGetKickBaseDrawBuf());
	fwGsPushClearBuf(fwGsGetKickBaseDrawBuf());
	return 0;
}

/* ps2_gs_sync_v() of gs_dbuff.c without the GETEVENT/WAITEVENT ioctls: returns
 * the FIELD bit of CSR. */
static int fwVc_gsSyncV(void)
{
	ps2_gs_gparam *gp = ps2_gs_get_gparam();
	struct ps2_gssreg reg;

	if (gp->interlace_mode == PS2_GS_INTERLACE) {
		reg.reg = PS2_GSSREG_CSR;
		if (ioctl(gp->fd_gs, PS2IOC_GGSSREG, &reg) < 0) {
			perror("ps2_gs_sync_v, ioctl");
		}
		return ((ps2_gssreg_csr *)&reg.val)->FIELD;
	}

	return 1; /* odd */
}

/* Counts a frame and updates odev from the field bit of CSR; returns the frame count. */
int fwGsCountFrameOdev(void)
{
	int r;

	frame++;
	r = fwVc_gsSyncV();
	odev = ((unsigned)r < 1);
	gs_env.oddEven = odev;
	return frame;
}

/* Puts the display environment of `disp`, makes `draw` the disp kick base,
 * registers (draw, disp, flag) as the double buffer and returns draw. */
int fwGsFlipRegDispBuf(int disp, int draw, int flag)
{
	int result;

	fwGsPutDispEnv(disp);
	fwGsSetKickBaseDispBuf(draw);

	pthread_mutex_lock(&g_fwGsRegMutex);
	g_fwGsDBufDisp = draw;
	g_fwGsDBufDraw = disp;
	g_fwGsDBufFlag = flag;
	pthread_mutex_unlock(&g_fwGsRegMutex);

	result = g_fwGsDBufDisp;
	return result;
}

/* Flips the registered double buffer, and the crtBlend pair if one is registered; returns the new draw
 * buffer, -1 if the double buffer is incomplete, -2 if its flag is 1 and notReady is set. */
int fwGsFlipRegDBuf(int count, int notReady)
{
	int disp, draw, crtDisp, crtSpare;
	int status, result;

	status = fwGsCheckRegDBuf(&disp, &draw);
	if (status < 0 || disp < 0 || draw < 0)
		return -1;
	if (status == 1 && notReady != 0)
		return -2;

	result = fwGsFlipRegDispBuf(disp, draw, status);

	status = fwGsCheckCrtBlendBuf(&crtDisp, &crtSpare);
	if (status < 0)
		return result;
	fwGsFlipCrtBlendBuf(crtDisp, crtSpare, count);
	return result;
}

/* Per-frame callback: lets a pending console switch happen, counts the frame, flips the double buffer
 * (passing how many frames the DMA packer was not ready) and kicks the DMA chain. */
int fwGsFlipRegDBuf_cb(void)
{
	int count, result;

	ps2_gs_vc_unlock();
	ps2_gs_vc_lock();

	count = fwGsCountFrameOdev();
	g_fwGsPackerReady = fwPkCheckReady();
	if (g_fwGsPackerReady != 0)
		g_fwGsNotReadyFrames = 0;
	else
		g_fwGsNotReadyFrames = g_fwGsNotReadyFrames + 1;

	result = fwGsFlipRegDBuf(count, g_fwGsNotReadyFrames);
	return fwPkKickChainBuf((void *)g_fwGsPackerReady, result);
}

/* Closes the DMA chain, waits for the vertical blank and clears the draw buffer; returns the field
 * of the next frame, or -1 if the wait fails. */
int fwPkSyncV(void)
{
	fwPkFlipChainBuf();
	tmSync();
	if (fwEvSyncWait(PS2EV_N_VBSTART, 0) < 0)
		return -1;
	fwGsClearDrawBuf(fwGsGetKickBaseDrawBuf());
	return odev;
}

/* Turns the console switching on; to be called before fwGsInitAll. */
int fwVcInitEnable(int enable)
{
	g_fwVcEnable = enable;
	return 0;
}

/* Functions called when the console switches back to the program and away from it. */
int fwVcInitAcquireFunc(int (*func)(int shown, int status))
{
	g_fwVcAcquireFunc = func;
	return 0;
}

int fwVcInitReleaseFunc(int (*func)(int shown, int status))
{
	g_fwVcReleaseFunc = func;
	return 0;
}

/* Turns the console switching off and gives the console back in text mode. */
int fwVcFinish(void)
{
	ps2_gs_vc_disablevcswitch();
	ps2_gs_vc_unlock();
	ps2_gs_vc_textmode();
	return 0;
}

/* ps2_gs_open() without opening /dev/ps2event. */
static int fwVc_gsOpen(int fd_event)
{
	ps2_gs_gparam *gp = ps2_gs_get_gparam();

	gp->fd_gs = open(PS2_DEV_GS, O_RDWR);
	if (gp->fd_gs < 0) {
		perror("ps2_gs_open, gs");
		return -1;
	}
	ioctl(gp->fd_gs, PS2IOC_GSCREENINFO, &gp->oldinfo);
	gp->fd_event_open = 0;
	return gp->fd_gs;
}

/* __ps2_gs_calc_offset() of gs_gparam.c. */
static void fwVc_calcOffset(void)
{
	ps2_gs_gparam *gp = ps2_gs_get_gparam();

	gp->offset_x = gp->center_x - gp->width / 2;
	gp->offset_y = gp->center_y - gp->height / 2;
}

/* __ps2_gs_set_screen_size() of gs_gparam.c. */
static void fwVc_setScreenSize(int w, int h)
{
	ps2_gs_gparam *gp = ps2_gs_get_gparam();

	gp->width = w;
	gp->height = h;
	gp->pixel_ratio = (gp->out_mode == PS2_GS_VESA) ? 1.0f : (0.47f / 0.5f);
	if (gp->interlace_format && (gp->interlace_mode == PS2_GS_NOINTERLACE || gp->ff_mode == PS2_GS_FRAME)) {
		gp->pixel_ratio /= 2;
	}
	fwVc_calcOffset();
}

/* The PS2IOC_SCRTMODE part of ps2_gs_reset(); not used. */
static int fwVc_setCrtMode(void)
{
	ps2_gs_gparam *gp = ps2_gs_get_gparam();
	struct ps2_crtmode crtmode;

	crtmode.mode = gp->out_mode;

	switch (gp->out_mode) {
	case PS2_GS_DTV:
	case PS2_GS_NTSC:
	case PS2_GS_PAL:
		crtmode.res = gp->interlace_mode | gp->ff_mode;
		break;

	case PS2_GS_VESA:
		crtmode.res = gp->resolution | gp->refresh_rate;
		break;

	default:
		return -1;
	}

	if (ioctl(gp->fd_gs, PS2IOC_SCRTMODE, &crtmode) < 0) {
		perror("ps2_gs_reset, PS2IOC_SSCREENINFO");
		return -1;
	}
	return 1;
}

/* ps2_gs_reset() of gs_reset.c with a third mode, FW_VC_RESET_GIF, which resets only the GIF and
 * leaves the CRT mode alone. */
static int fwVc_gsReset(int mode, int inter, int omode, int ffmode, int resolution, int refreshRate)
{
	ps2_gs_gparam *gp = ps2_gs_get_gparam();

	switch (mode) {
	case 0:
	case 1:
		ps2_gs_reset(mode, inter, omode, ffmode, resolution, refreshRate);
		break;

	case FW_VC_RESET_GIF: {
		int ret;
		struct ps2_pmode pmode;
		unsigned long long csr;
		struct ps2_gssreg r;
		int reg;
		int width, height;
		int interlaceFormat;

		ret = ioctl(gp->fd_gs, PS2IOC_GSRESET, PS2_GSRESET_GIF);
		if (ret < 0) {
			perror("ps2_gs_reset, ioctl PS2_GSRESET_FULL");
			return -1;
		}

		ret = ioctl(gp->fd_gs, PS2IOC_GPMODE, &pmode);
		pmode.sw = 0;
		ret = ioctl(gp->fd_gs, PS2IOC_SPMODE, &pmode);

		interlaceFormat = (omode == PS2_GS_NTSC || omode == PS2_GS_PAL
		    || (omode == PS2_GS_DTV && resolution == PS2_GS_1080I));

		reg = PS2_GSSREG_CSR;
		r.reg = reg;
		/* NOTE: bug: the ioctl gets &reg, not &r, so r.val is never filled. */
		ioctl(gp->fd_gs, PS2IOC_GGSSREG, &reg);
		csr = r.val;
		gp->version = (csr >> 16) & 0xff;

		gp->interlace_mode = inter;
		gp->out_mode = omode;
		gp->ff_mode = ffmode;
		gp->resolution = resolution;
		gp->refresh_rate = refreshRate;
		gp->interlace_format = interlaceFormat;
		width = 640;
		height = 480;

		switch (omode) {
		case PS2_GS_NTSC:
		case PS2_GS_PAL:
			width = 640;
			height = (omode == PS2_GS_NTSC) ? 448 : 512;
			break;

		case PS2_GS_DTV:
			switch (resolution) {
			case PS2_GS_480P:
				width = 720;
				height = 480;
				break;
			case PS2_GS_1080I:
				width = 1920;
				height = 1080;
				break;
			case PS2_GS_720P:
				width = 1024;
				height = 720;
				break;
			}
			break;

		case PS2_GS_VESA:
			switch (resolution) {
			case PS2_GS_640x480:
				width = 640;
				height = 480;
				break;
			case PS2_GS_800x600:
				width = 800;
				height = 600;
				break;
			case PS2_GS_1024x768:
				width = 1024;
				height = 768;
				break;
			case PS2_GS_1280x1024:
				width = 1280;
				height = 1024;
				break;
			}
		}

		if (interlaceFormat && (inter == PS2_GS_NOINTERLACE || ffmode == PS2_GS_FRAME)) {
			height /= 2;
		}

		ps2_gs_set_center(2048, 2048);
		fwVc_setScreenSize(width, height);
		break;
	}

	default:
		return -1;
	}

	return 0;
}

/* Opens GS and VPU1 and sets FD_CLOEXEC on both; on error closes both. */
static int fwVc_openDevices(void)
{
	g_fd_gs = fwVc_gsOpen(0);
	g_vpu1 = ps2_vpu_open(1);
	if (g_fd_gs < 0 || g_vpu1 == 0) {
		fwVc_releaseSignal();
		return -1;
	}
	fcntl(g_fd_gs, F_SETFD, FD_CLOEXEC);
	fcntl(ps2_vpu_fd(g_vpu1), F_SETFD, FD_CLOEXEC);
	return g_fd_gs;
}

/* Reopens the devices when the console switches back to the program. */
static int fwVc_acquireSignal(void)
{
	fwVc_openDevices();
	fwGs_resetVideoMode(FW_GS_RESET_GIF, gs_env.interlace, gs_env.videoMode, gs_env.ffMode);
	if (g_fwVcAcquireFunc) {
		g_fwVcShown = 1;
		g_fwVcStatus = 0;
		if (g_fwVcAcquireFunc(g_fwVcShown, g_fwVcStatus) <= 0)
			exit(1);
	}
	return 0;
}

/* Makes the two buffers kick base, pushes draw+clear for both, runs a first DMA
 * chain, puts the display environment and registers the pair as double buffer. */
int fwGsStartDisplay(int disp, int draw, int flag)
{
	int hDisp = fwGsSetKickBaseDispBuf(disp);
	int hDraw = fwGsSetKickBaseDrawBuf(draw);

	fwGsPushDrawEnv(fwGsGetKickBaseDispBuf());
	fwGsPushClearBuf(fwGsGetKickBaseDispBuf());
	fwGsPushDrawEnv(fwGsGetKickBaseDrawBuf());
	fwGsPushClearBuf(fwGsGetKickBaseDrawBuf());
	fwPkFlipChainBuf();
	fwGsClearDrawBuf(fwGsGetKickBaseDrawBuf());
	fwPkKickChainBuf((void *)1, hDraw);
	fwPkWaitDma();
	fwGsPutDispEnv(hDisp);
	fwGsRegistDBuf(disp, draw, flag);
	fwPkSyncV();
	if (g_fwVcEnable)
		ps2_gs_vc_enablevcswitch(fwVc_acquireSignal, fwVc_releaseSignal);
	return 0;
}

/* ps2_gs_close() of gs_open.c without restoring the screen info. */
static int fwGs_closeGsDevice(void)
{
	ps2_gs_gparam *gp = ps2_gs_get_gparam();

	if (gp->fd_gs < 0) {
		return -1;
	}

	if (gp->fd_event_open) {
		if (close(gp->fd_event) < 0) {
			return -1;
		}
		gp->fd_event = -1;
	}

	if (close(gp->fd_gs) < 0) {
		return -1;
	}

	gp->fd_gs = -1;

	return 0;
}

/* As fwGsReleaseDevice, but without restoring the screen info. */
int fwGsReleaseDevice2(void)
{
	if (g_vpu1) {
		ps2_vpu_close(g_vpu1);
		g_vpu1 = 0;
	}
	if (g_fd_gs >= 0) {
		fwGs_closeGsDevice();
		g_fd_gs = -1;
	}
	return 0;
}

void fwResetCallBack_PreGsSync(void)
{
	preGsSync.count = 0;
}

void fwResetCallBack_PostGsSync(void)
{
	postGsSync.count = 0;
}

void fwResetCallBack_PreDmaKick(void)
{
	preDmaKick.count = 0;
}

/* Translates the SCE_GS_* video mode for fwVc_gsReset: VESA at 640x480, 800x600 or 1024x768
 * (1280x1024 falls back to 640x480), DTV 720P above the VESA modes, NTSC below; always 60 Hz. */
int fwGs_resetVideoMode(int mode, int inter, int scrmode, int ffmode)
{
	int omode = PS2_GS_NTSC;
	int res = PS2_GS_640x480;
	int ff = (ffmode == FW_FF_FRAME) ? PS2_GS_FRAME : PS2_GS_FIELD;
	int interlace = (inter == 1);

	if (scrmode >= SCE_GS_VESA1A && scrmode <= SCE_GS_VESA4B) {
		omode = PS2_GS_VESA;
		switch (scrmode) {
		case SCE_GS_VESA2A:
		case SCE_GS_VESA2B:
		case SCE_GS_VESA2C:
		case SCE_GS_VESA2D:
		case SCE_GS_VESA2E:
			res = PS2_GS_800x600;
			break;

		case SCE_GS_VESA3B:
		case SCE_GS_VESA3C:
		case SCE_GS_VESA3D:
		case SCE_GS_VESA3E:
			res = PS2_GS_1024x768;
			break;

		case SCE_GS_VESA1A:
		default:
			res = PS2_GS_640x480;
			break;
		}
	} else if (scrmode > SCE_GS_VESA4B) {
		omode = PS2_GS_DTV;
		res = PS2_GS_720P;
	}

	if (mode & FW_GS_RESET_GIF)
		fwVc_gsReset(FW_VC_RESET_GIF, interlace, omode, ff, res, PS2_GS_60Hz);
	return 0;
}

int fwGsInitDevice(int mode, int inter, int scrmode, int ffmode)
{
	int result;

	gs_env.ffMode = ffmode;
	gs_env.interlace = inter;
	gs_env.videoMode = scrmode;
	gs_env.multiBuffer = 0;
	gs_env.originX = FW_GS_ORIGIN;
	gs_env.originY = FW_GS_ORIGIN;
	gs_env.oddEven = 0;
	gs_env.reserved = 0;

	result = fwVc_openDevices();
	if (g_fwVcEnable)
		ps2_gs_vc_graphicsmode();
	fwGs_resetVideoMode(mode, inter, scrmode, ffmode);
	return result;
}

/* Resets the frame counter, sets gs_env up for a FW_GS_* preset, opens the devices and sets up the
 * buffer table. */
int fwGsInitAll(int mode)
{
	int result;

	frame = 0;

	switch (mode) {
	case FW_GS_VESA_1024x768:
		gs_env.ffMode = FW_FF_FIELD;
		gs_env.interlace = 0;
		gs_env.videoMode = SCE_GS_VESA3B;
		break;
	case FW_GS_NTSC_FIELD:
		gs_env.ffMode = FW_FF_FIELD;
		gs_env.interlace = 1;
		gs_env.videoMode = SCE_GS_NTSC;
		break;
	case FW_GS_DTV_720P:
		gs_env.ffMode = FW_FF_FRAME;
		gs_env.interlace = 0;
		gs_env.videoMode = SCE_GS_DTV720P;
		break;
	case FW_GS_NTSC_FRAME:
	default:
		gs_env.ffMode = FW_FF_FRAME;
		gs_env.interlace = 1;
		gs_env.videoMode = SCE_GS_NTSC;
		break;
	}

	result = fwGsInitDevice(0, gs_env.interlace, gs_env.videoMode, gs_env.ffMode);
	fwGsInitBufEnv();
	return result;
}

int fwGsReleaseAll(void)
{
	fwGsReleaseDevice();
	if (g_fwVcEnable)
		fwVcFinish();
	fwGsReleaseBufEnv();
	return 0;
}

/* As fwGsReleaseAll, but without restoring the screen info. */
int fwGsReleaseAll2(void)
{
	fwGsReleaseDevice2();
	if (g_fwVcEnable)
		fwVcFinish();
	fwGsReleaseBufEnv();
	return 0;
}

void fwInitCallBack_All(void)
{
	preGsSync.count = 0;
	postGsSync.count = 0;
	preDmaKick.count = 0;
}

/* Appends cb to the queue; returns the free slots left, or -1 if the queue is full. */
int fwSetCallBack_PreGsSync(void (*cb)(void))
{
	if (preGsSync.count >= FW_CB_MAX)
		return -1;
	preGsSync.slots[preGsSync.count] = cb;
	preGsSync.count++;
	return FW_CB_MAX - preGsSync.count;
}

int fwSetCallBack_PostGsSync(void (*cb)(void))
{
	if (postGsSync.count >= FW_CB_MAX)
		return -1;
	postGsSync.slots[postGsSync.count] = cb;
	postGsSync.count++;
	return FW_CB_MAX - postGsSync.count;
}

int fwSetCallBack_PreDmaKick(void (*cb)(void))
{
	if (preDmaKick.count >= FW_CB_MAX)
		return -1;
	preDmaKick.slots[preDmaKick.count] = cb;
	preDmaKick.count++;
	return FW_CB_MAX - preDmaKick.count;
}

/* Runs all the callbacks registered on the queue, in order. */
void fwExecCallBack_PreGsSync(void)
{
	int i;

	for (i = 0; i < preGsSync.count; i++)
		preGsSync.slots[i]();
}

void fwExecCallBack_PostGsSync(void)
{
	int i;

	for (i = 0; i < postGsSync.count; i++)
		postGsSync.slots[i]();
}

void fwExecCallBack_PreDmaKick(void)
{
	int i;

	for (i = 0; i < preDmaKick.count; i++)
		preDmaKick.slots[i]();
}
