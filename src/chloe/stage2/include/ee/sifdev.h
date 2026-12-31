/* IOP modules, EE programs and the reset of the IOP (libkernl). */

#ifndef SCE_SIFDEV_H
#define SCE_SIFDEV_H

/* errors, returned negated */
#define SCE_EBINDMISS       0x10000
#define SCE_ECALLMISS       0x10001
#define SCE_ETYPEMISS       0x10002
#define SCE_ELOADMISS       0x10003
#define SCE_EVERSIONMISS    0x10004

/* where sceSifLoadElf loaded a program */
typedef struct {
	unsigned int epc;
	unsigned int gp;
	unsigned int sp;
	unsigned int dummy;
} sceExecData;

/* the types of a value in the memory of the IOP */
#define SCE_SIF_TYPECHAR    0
#define SCE_SIF_TYPESHORT   1
#define SCE_SIF_TYPEINT     2

int sceSifLoadModule(const char *filename, int args, const char *argp);
int sceSifLoadModuleEncrypted(const char *filename, int args, const char *argp);
int sceSifLoadElf(const char *name, sceExecData *data);
int sceSifLoadElfPart(const char *name, const char *secname, sceExecData *data);
int sceSifLoadElfEncrypted(const char *name, sceExecData *data);
int sceSifLoadFileReset(void);

int sceSifResetIop(const char *arg, int mode);
int sceSifRebootIop(const char *img);
int sceSifIsAliveIop(void);
int sceSifSyncIop(void);

#endif /* SCE_SIFDEV_H */
