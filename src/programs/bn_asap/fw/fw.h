/*
 * Declarations shared by the files of the fw graphics framework: the current
 * GS state, the two devices opened by fwGsInitDevice and the functions of fw.c.
 */

#ifndef FW_H
#define FW_H

#ifdef __cplusplus
extern "C" {
#endif

/* gs_env.ffMode: what one buffer holds in interlaced modes. */
#define FW_FF_FIELD 0  /* one field */
#define FW_FF_FRAME 1  /* a whole frame, both fields */

/* ztest of fwGsSetBufEnv: no Z test; any other value is the ZTST method (PS2_GS_ZALWAYS, ...). */
#define FW_ZTEST_OFF 0

/* Center of the GS drawing space, where buffers are drawn (gs_env.originX/originY). */
#define FW_GS_ORIGIN 2048

/* The ID field of a DMA tag, in its first word above QWC. */
#define DMA_TAG_ID(id) ((id) << 28)

/* DIMX: the 4x4 dither matrix of the framework buffers, as 3-bit two's complement values. */
/* clang-format off */
#define FW_GS_DIMX PS2_GS_SETREG_DIMX( \
	4, 2, 5, 3, \
	0, 6, 1, 7, \
	5, 3, 4, 2, \
	1, 7, 0, 6)
/* clang-format on */

/* Current GS state. */
typedef struct {
	/* 0x00 */ int ffMode;     /* FW_FF_* */
	/* 0x04 */ int interlace;
	/* 0x08 */ int videoMode;  /* SCE_GS_NTSC, SCE_GS_PAL, ... (fw_libgraph.h) */
	/* 0x0C */ int visPsm;     /* of the visible buffer */
	/* 0x10 */ int visZpsm;
	/* 0x14 */ int visZtest;
	/* 0x18 */ int visWidth;
	/* 0x1C */ int visHeight;
	/* 0x20 */ int originX;    /* drawing origin, FW_GS_ORIGIN */
	/* 0x24 */ int originY;
	/* 0x28 */ int oddEven;    /* field of the frame being drawn, 1 = odd */
	/* 0x2C */ int multiBuffer; /* 1 after a multi-buffer field query, 0 after a single-buffer one */
	/* 0x30 */ int fbp;     /* two frame buffers and a Z buffer (base pointers), never set */
	/* 0x34 */ int fbp2;
	/* 0x38 */ int zbp;
	/* 0x3C */ int pad_3C[2]; /* unused, but part of the layout */
	/* 0x44 */ int reserved;  /* unused, but part of the layout */
} fwGsEnvState;  /* size = 0x48 */

extern int frame;  /* frame counter */
extern int odev;   /* field the next frame is shown in, 1 = odd */
extern fwGsEnvState gs_env;

/* The two devices opened by fwGsInitDevice, defined in fw_gsdev.c: the GS file
 * descriptor and VPU1 (libps2dev). fw_pk.c uses the VPU1 for DMA, gm_packet.cpp
 * copies it into its packet. */
extern int g_fd_gs;
extern struct ps2_vpu_struct *g_vpu1;

/* Defined in fw.c: the table of registered GS buffers and the environment stacks. */
void fwGsPutDispEnv(int handle);
void fwGsPutCrtBlendEnv(int handle);
int fwGsSetKickBaseDrawBuf(int handle);
int fwGsSetKickBaseDispBuf(int handle);
void fwGsSetCustomDispEnv(int handle, int fbp, short psm, int w, int h, int dx, int dy, int magh, int magv);
void fwGsSetVisibleBufEnv(int handle);
int fwGsSetCrtBlendDisplay(int handle, int dx, int dy, int w, int h, int dw, int dh);
void fwGsSetCrtBlendBufEnv(int handle);
int fwGsPushTransEnv(int handle);
int fwGsPushDrawEnv(int handle);
int fwGsPushClearBuf(int handle);
int fwGsPushTexEnv(int handle);
void fwGsAttachZBuf(int handle, int zhandle);
void fwGsSetDthe(int handle, long long *tmpl);
int fwGsGetBufSize(int handle);
int fwGsGetBufAddr(int bufId);
int fwGsGetBufWidth(int bufId);
int fwGsGetBufHeight(int bufId);
int fwGsPopTexEnv(void);
int fwGsPopClearBuf(void);
int fwGsPopDrawEnv(void);
void fwGsSetTransData(int handle, int value);
int fwGsPopTransEnv(void);
int fwGsSetBufEnv(int addr, short psm, short w, short h, short ztest, short zpsm, short clear);
void fwGsSetCustomDrawEnv(int handle, int fbp, short psm, short w, short h, short ztest, short zpsm);
void fwGsSetCustomClearEnv(int handle, short unused, short w, short h, short ztest, short clear);
void fwGsSetCustomTexEnv(int handle, int tbp, short psm, short w, short h, short ztest);
void fwGsDelBufEnv(int handle);
void fwGsDumpBufEnv(int handle);
void fwGsResetTexStack(void);
void fwGsResetTransStack(void);
void fwGsResetClearStack(void);
void fwGsResetDrawStack(void);
int fwGsGetValueFRAME(void *out);
int fwGsGetValueZBUF(void *out);
void fwGsPutDispEnvCB(int handle);
void fwGsSetCrtBlendAlpha(int handle, int alpha, int flag);
void fwGsSetCrtBlendBgColor(int handle, int color, int flag);
void fwGsSetHalfOffset(int handle, int unused1, int unused2, int unused3);
int fwGsInitBufEnv(void);
int fwGsReleaseBufEnv(void);
int fwGsGetKickBaseDrawBuf(void);
int fwGsGetKickBaseDispBuf(void);

#ifdef __cplusplus
}
#endif

#endif
