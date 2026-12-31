/* Chloe: the path from Linux back to the native PS2 (bn_do_reboot in src/app/bnexec.cpp).
 * When ChloeBanana loads a program from /dev/hda, the steps Rings..Pudding fill a ChloeObj and
 * ChloeMaple decrypts and runs stage 1 (stage1.c), which commits stage 2 to /dev/akmem, and /sbin/reboot
 * starts it; otherwise the steps Cake..Pekoe run, a decoy that never gets to the reboot. */

#ifndef CHLOE_H
#define CHLOE_H

#include "lib/sysmips.h"

/* The Chloe* names are obfuscated (sweets and fruit). Around the encrypted stage the library
   is a small device/loader layer: a state object with a checksum, a few property pairs and a
   table of libc function pointers. Several Chloe* are plain thunks to another member of the
   family. These are the shared declarations: the state object and the Chloe* functions. */

typedef int (*ChloeFn)();

typedef struct ChloeObj {
	/* 0x00 */ unsigned int hash;  /* state checksum, updated by the setters */
	/* 0x04 */ int memSize;  /* memory size (ChloeRings) */
	/* 0x08 */ int pageSize;  /* getpagesize() */
	/* 0x0C */ int argCount; /* arguments of the program (ChloePeach) */
	/* 0x10 */ int args; /* their strings, a char ** */
	/* 0x14 */ int program; /* program read from the disk (ChloeCocoa); crypt() key in ChloeMelon */
	/* 0x18 */ int programSize; /* its size; crypt() salt in ChloeMelon */
	/* 0x1C */ int stage2; /* ChloeKnife, stage 2 still encrypted (ChloeRings) */
	/* 0x20 */ int stage2Size; /* its size (ChloeCrisp) */
	/* 0x24 */ int sbiosAddr; /* address of the kernel variable sbios; crypt() result in ChloeMelon */
	/* 0x28 */ int sysmipsArg; /* the MIPS_TASKFLAGS of the process, saved by ChloeLime */
	/* 0x2C */ ChloeFn openFn;
	/* 0x30 */ ChloeFn readFn;
	/* 0x34 */ ChloeFn writeFn;
	/* 0x38 */ ChloeFn closeFn;
	/* 0x3C */ ChloeFn ioctlFn;
	/* 0x40 */ ChloeFn lseekFn;
	/* 0x44 */ ChloeFn lstatFn;
	/* 0x48 */ ChloeFn mallocFn;
	/* 0x4C */ void (*freeFn)(void *);
	/* 0x50 */ ChloeFn memsetFn;
	/* 0x54 */ ChloeFn memcpyFn;
	/* 0x58 */ int pad_58[6];  /* not used by the Chloe* functions */
} ChloeObj; /* size = 0x70 */

#ifdef __cplusplus
extern "C" {
#endif

/* The first key of the cipher of the two encrypted programs. */
#define CHLOE_KEY 35

/* The start and the end of the two programs: stage 1 (ChloeDoushite, ChloeUsotsuki) and stage 2
   (ChloeKnife, ChloeFork). */
extern char ChloeDoushite[];
extern char ChloeUsotsuki[];
extern char ChloeKnife[];
extern char ChloeFork[];

/* chloe.c */
int ChloeMaple(ChloeObj *p);
int ChloeRings(ChloeObj *p, int memSize);
/* chloe_berry.c */
int ChloeBerry(ChloeObj *p);
/* chloe_cake.c */
int ChloeCake(void *buf, int size, int argCount, int args);
int ChloeSlices(ChloeObj *p, unsigned int addr);
int ChloePlum(ChloeObj *p, int value);
/* chloe_candy.c */
int ChloeCandy(ChloeObj *p);
/* chloe_crisp.c */
int ChloeCrisp(ChloeObj *p);
/* chloe_freezing.c */
int ChloeFreezing(ChloeObj *p);
/* chloe_grape.c */
int ChloeGrape(ChloeObj *p);
/* chloe_lemon.c */
int ChloeLemon(ChloeObj *p);
int ChloeSnacks(ChloeObj *p);
/* chloe_lime.c */
int ChloeLime(ChloeObj *p);
/* chloe_mandarin.c */
int ChloeMandarin(ChloeObj *p);
/* chloe_mango.c */
int ChloeMango(ChloeObj *p);
/* chloe_melon.c */
int ChloeMelon(ChloeObj *p);
/* chloe_milk.c */
int ChloeMilk(ChloeObj *p);
/* chloe_orange.c */
int ChloeOrange(ChloeObj *p, const char *name);
int ChloeApple(ChloeObj *p);
int ChloeChips(ChloeObj *p);
int ChloeYogurt(ChloeObj *p);
int ChloeWatermelon(ChloeObj *p);
/* chloe_peach.c */
int ChloePeach(ChloeObj *p, int argCount, int args);
int ChloeCocoa(ChloeObj *p, int program, int programSize);
/* chloe_pie.c */
int ChloePie(ChloeObj *p);
int ChloeTart(ChloeObj *p);
/* chloe_pineapple.c */
int ChloePineapple(ChloeObj *p);
/* chloe_pizza.c */
int ChloePizza(ChloeObj *p);
/* chloe_pudding.c */
int ChloePudding(ChloeObj *p);
void *ChloeBanana(const char *path, int *out_size);
/* chloe_pumpkin.c */
int ChloePumpkin(ChloeObj *p);
int ChloeCrumble(ChloeObj *p);
int ChloeTapioca(ChloeObj *p);
/* chloe_rolls.c */
int ChloeRolls(ChloeObj *p);
int ChloeChocolate(ChloeObj *p);
int ChloeMint(ChloeObj *p);
/* chloe_scone.c */
int ChloeScone(ChloeObj *p);
int ChloePekoe(ChloeObj *p);
/* chloe_sherbet.c */
int ChloeSherbet(ChloeObj *p);
/* chloe_strawberry.c */
int ChloeStrawberry(ChloeObj *p);
/* chloe_tea.c */
int ChloeTea(ChloeObj *p);
int ChloeCoffee(ChloeObj *p);
/* chloe_vanilla.c */
int ChloeVanilla(ChloeObj *p);

#ifdef __cplusplus
}
#endif

#endif /* CHLOE_H */
