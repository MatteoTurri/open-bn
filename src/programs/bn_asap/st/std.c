/*
 * The state of the screen for ST, and the calls that keep the drawing layer in step with the frames.
 */

#include <stdio.h>
#include "programs/bn_asap/fw/fw_gsdev.h"
#include "programs/bn_asap/fw/fw_gsenv.h"
#include "std.h"

static int initialized = 0; /* unused, but part of the layout */
int stllFrameCount = 0;
int stllHalfOffset = 0;

int stllFrameBuffer;
int stllFrameBuffer2;
int stllZBuffer;
int stllScreenWidth;
int stllScreenHeight;
int stllXOffset16;
int stllYOffset16;
int stllBaseXOffset16;
int stllBaseYOffset16;
int stllOddEven;

static void PreGsSync(void);
static void PostGsSync(void);
static void PreDmaKick(void);

void stdInit(void)
{
	fwGetFBPandZBP(&stllFrameBuffer, &stllFrameBuffer2, &stllZBuffer);
	fwGetScreenSize(&stllScreenWidth, &stllScreenHeight);
	stdFont__Init();
	stdMouseCursor__Init();
	stdDrawString__Init();
	stdProfile__Init();
	fwSetCallBack_PreGsSync(PreGsSync);
	fwSetCallBack_PostGsSync(PostGsSync);
	fwSetCallBack_PreDmaKick(PreDmaKick);
}

void stdTerminate(void)
{
	stdProfile__Terminate();
	stdMouseCursor__Terminate();
	stdDrawString__Terminate();
	stdFont__Terminate();
}

/* At the start of every frame. */
void stdFlip(void)
{
	fwGetXYOffset(&stllXOffset16, &stllYOffset16, &stllHalfOffset);
	stllBaseXOffset16 = stllXOffset16;
	stllBaseYOffset16 = stllYOffset16;
	stllOddEven = !fwGsGetOddEven();
	stdDrawString__Flip();
	stdMouseCursor__Flip();
}

void stdCountFrame(void)
{
	stllFrameCount++;
}

static void PreGsSync(void)
{
	stdProfile__Start(128, 128, 128, NULL);
}

static void PostGsSync(void)
{
	stdProfile__Stop();
	stdProfile__Draw();
}

static void PreDmaKick(void)
{
	stdProfile__Begin();
}
