/*
 * GS device, registered double buffer and callback queues of the fw framework (fw_gsdev.c).
 */

#ifndef FW_GSDEV_H
#define FW_GSDEV_H

/* fwGsInitAll(mode): the video mode. */
#define FW_GS_NTSC_FRAME 0
#define FW_GS_VESA_1024x768 1
#define FW_GS_NTSC_FIELD 2
#define FW_GS_DTV_720P 3
/* fwGsInitDevice(mode): resets the GIF; without it nothing is reset. */
#define FW_GS_RESET_GIF 0x8000

#ifdef __cplusplus
extern "C" {
#endif

int fwGsStartDisplay(int disp, int draw, int flag);
int fwGsInitAll(int mode);
int fwGsFlipRegDBuf_cb(void);
int fwSetCallBack_PreGsSync(void (*cb)(void));
int fwSetCallBack_PostGsSync(void (*cb)(void));
int fwSetCallBack_PreDmaKick(void (*cb)(void));
int fwVcInitEnable(int enable);
int fwVcInitAcquireFunc(int (*func)(int shown, int status));
int fwVcInitReleaseFunc(int (*func)(int shown, int status));
int fwGsReleaseAll(void);
int fwGsReleaseAll2(void);
int fwGsInitDevice(int mode, int inter, int scrmode, int ffmode);
int fwGsReleaseDevice(void);
int fwGsRegistDBuf(int disp, int draw, int flag);
int fwGsRegistCrtBlendBuf(int disp, int spare);
int fwGsCheckCrtBlendBuf(int *disp, int *spare);
int fwPkSyncV(void);
int fwGsCheckRegDBuf(int *disp, int *draw);
void fwInitCallBack_All(void);
void fwExecCallBack_PreGsSync(void);
void fwExecCallBack_PostGsSync(void);
void fwExecCallBack_PreDmaKick(void);

#ifdef __cplusplus
}
#endif

#endif
