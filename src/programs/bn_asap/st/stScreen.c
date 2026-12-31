/*
 * The screen for a program that has only ST: opens and closes the fw framework and lays out the GS memory, like main
 * and gsbuf.c do for bn_asap, which does not call these functions.
 */

#include <linux/ps2/ee.h>
#include <linux/ps2/gs.h>
#include "fw/dmem.h"
#include "programs/bn_asap/fw/fw.h"
#include "programs/bn_asap/fw/fw_ev.h"
#include "programs/bn_asap/fw/fw_gsdev.h"
#include "programs/bn_asap/fw/fw_pk.h"
#include "fw/gsbuf.h"
#include "stScreen.h"

#define PACKET_BUFFER_SIZE 0x80000

static void *packetBuffer;
/* The fwGsSetBufEnv handles: draw and display buffers, Z buffers and work buffers. */
static int frameBuffer0;
static int frameBuffer1;
static int zBuffer0;
static int zBuffer1;
static int workBuffer0;
static int workBuffer1;

/* `mode` is one of GSBUF_*. Each buffer starts where the previous ones end. */
static void initBuffers(int mode)
{
	switch (mode) {
	case GSBUF_1024x768:
		frameBuffer0 = fwGsSetBufEnv(0, PS2_GS_PSMCT16, 1024, 768, FW_ZTEST_OFF, PS2_GS_PSMZ16, 1);
		frameBuffer1 = fwGsSetBufEnv(fwGsGetBufSize(frameBuffer0), PS2_GS_PSMCT16, 1024, 768, FW_ZTEST_OFF,
		    PS2_GS_PSMZ16, 1);
		workBuffer0 = fwGsSetBufEnv(fwGsGetBufSize(frameBuffer0) + fwGsGetBufSize(frameBuffer1), PS2_GS_PSMCT32,
		    512, 256, FW_ZTEST_OFF, PS2_GS_PSMZ32, 1);
		workBuffer1 = fwGsSetBufEnv(0, PS2_GS_PSMCT32, 1024, 768, FW_ZTEST_OFF, PS2_GS_PSMZ16, 1);
		zBuffer0 = -1;
		zBuffer1 = -1;
		fwGsSetVisibleBufEnv(frameBuffer0);
		fwGsSetVisibleBufEnv(frameBuffer1);
		break;
	case GSBUF_640x448:
		frameBuffer0 = fwGsSetBufEnv(0, PS2_GS_PSMCT32, 640, 448, FW_ZTEST_OFF, PS2_GS_PSMZ16, 1);
		frameBuffer1 = fwGsSetBufEnv(fwGsGetBufSize(frameBuffer0), PS2_GS_PSMCT32, 640, 448, FW_ZTEST_OFF,
		    PS2_GS_PSMZ16, 1);
		zBuffer0 = fwGsSetBufEnv(fwGsGetBufSize(frameBuffer0) + fwGsGetBufSize(frameBuffer1), PS2_GS_PSMCT16,
		    640, 448, PS2_GS_ZGREATER, PS2_GS_PSMZ16S, 1);
		fwGsAttachZBuf(frameBuffer0, zBuffer0);
		fwGsAttachZBuf(frameBuffer1, zBuffer0);
		fwGsSetVisibleBufEnv(frameBuffer0);
		fwGsSetVisibleBufEnv(frameBuffer1);
		break;
	case GSBUF_896x512:
		frameBuffer0 = fwGsSetBufEnv(0, PS2_GS_PSMCT32, 896, 512, FW_ZTEST_OFF, PS2_GS_PSMZ16, 1);
		frameBuffer1 = fwGsSetBufEnv(fwGsGetBufSize(frameBuffer0), PS2_GS_PSMCT32, 896, 512, FW_ZTEST_OFF,
		    PS2_GS_PSMZ16, 1);
		workBuffer0 = fwGsSetBufEnv(fwGsGetBufSize(frameBuffer0) + fwGsGetBufSize(frameBuffer1), PS2_GS_PSMCT32,
		    512, 256, FW_ZTEST_OFF, PS2_GS_PSMZ32, 1);
		workBuffer1 = fwGsSetBufEnv(0, PS2_GS_PSMCT32, 1024, 768, FW_ZTEST_OFF, PS2_GS_PSMZ16, 1);
		zBuffer0 = -1;
		zBuffer1 = -1;
		fwGsSetVisibleBufEnv(frameBuffer0);
		fwGsSetVisibleBufEnv(frameBuffer1);
		fwGsSetCustomDispEnv(frameBuffer0, 0, PS2_GS_PSMCT32, 896, 512, 64, 128, 2, 1);
		fwGsSetCustomDispEnv(frameBuffer1, fwGsGetBufSize(frameBuffer0), PS2_GS_PSMCT32, 896, 512, 64, 128, 2,
		    1);
		break;
	case GSBUF_640x224:
	default:
		frameBuffer0 = fwGsSetBufEnv(0, PS2_GS_PSMCT32, 640, 224, FW_ZTEST_OFF, PS2_GS_PSMZ32, 1);
		frameBuffer1 = fwGsSetBufEnv(fwGsGetBufSize(frameBuffer0), PS2_GS_PSMCT32, 640, 224, FW_ZTEST_OFF,
		    PS2_GS_PSMZ32, 1);
		zBuffer0 = fwGsSetBufEnv(fwGsGetBufSize(frameBuffer0) + fwGsGetBufSize(frameBuffer1), PS2_GS_PSMCT16,
		    640, 224, PS2_GS_ZGREATER, PS2_GS_PSMZ16S, 1);
		zBuffer1 = -1;
		workBuffer0 = fwGsSetBufEnv(fwGsGetBufSize(frameBuffer0) + fwGsGetBufSize(frameBuffer1)
		        + fwGsGetBufSize(zBuffer0),
		    PS2_GS_PSMCT16, 128, 128, FW_ZTEST_OFF, PS2_GS_PSMZ16, 1);
		workBuffer1 = fwGsSetBufEnv(fwGsGetBufSize(frameBuffer0) + fwGsGetBufSize(frameBuffer1)
		        + fwGsGetBufSize(zBuffer0) + fwGsGetBufSize(workBuffer0),
		    PS2_GS_PSMCT32, 256, 192, FW_ZTEST_OFF, PS2_GS_PSMZ32, 1);
		fwGsAttachZBuf(frameBuffer0, zBuffer0);
		fwGsAttachZBuf(frameBuffer1, zBuffer0);
		fwGsSetVisibleBufEnv(frameBuffer0);
		fwGsSetVisibleBufEnv(frameBuffer1);
		break;
	}

	fwGsSetCrtBlendBufEnv(workBuffer0);
	fwGsSetVisibleBufEnv(workBuffer1);
	fwGsResetTexStack();
	fwGsResetTransStack();
	fwGsResetClearStack();
	fwGsResetDrawStack();
}

void stScreen__Init(void)
{
	DMemInit();
	packetBuffer = DMemAlloc(PACKET_BUFFER_SIZE);
	fwPkInitChainBuf(packetBuffer, PACKET_BUFFER_SIZE, 1);
	fwEvStartThread();
	fwEvRegistHandle(PS2EV_N_VBSTART, 0, 0);
	fwEvRegistHandle(PS2EV_N_FINISH, 0, 0);
	fwGsInitAll(FW_GS_NTSC_FIELD);
	initBuffers(GSBUF_640x448);
	fwEvRegistCbfunc(PS2EV_N_VBSTART, (int)fwGsFlipRegDBuf_cb);
	fwGsStartDisplay(frameBuffer0, frameBuffer1, 1);
}

void stScreen__SyncV(void)
{
	fwPkSyncV();
}

void stScreen__WaitDma(void)
{
	fwPkWaitDma();
}

void stScreen__Terminate(void)
{
	fwPkSyncV();
	fwGsRegistDBuf(-1, -1, 1);
	fwEvReleaseCbfunc(PS2EV_N_VBSTART, (int)fwGsFlipRegDBuf_cb);
	fwEvReleaseHandle(PS2EV_N_VBSTART);
	fwEvReleaseHandle(PS2EV_N_FINISH);
	fwEvFinishThread();
	fwGsReleaseAll();
	DMemFree(packetBuffer);
	DMemFinish();
}
