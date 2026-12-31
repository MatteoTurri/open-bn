/*
 * Chloe library: stage 1, the program that puts stage 2 in /dev/akmem. It is not part of the text of bn: the build
 * encrypts its code and puts it in the data, between ChloeDoushite and ChloeUsotsuki, and ChloeMaple decrypts it in
 * a buffer and calls it. It runs without relocations, so it uses no global, no string and no function of its own:
 * it calls libc through the ChloeObj.
 */

#include <fcntl.h>
#include <unistd.h>
#include "akmem.h"
#include "chloe.h"

/* The image, from the address where stage 2 runs: stage 2 with the arguments of the program after it, then the
 * program read from the disk. */
#define IMAGE_ADDR 0x81000000
#define IMAGE_ARGV 0x3f000        /* the addresses of the arguments of the program */
#define IMAGE_ARG_STRINGS 0x3f100 /* their strings, one after the other */
#define IMAGE_PROGRAM 0x40000

#define PHYS_ADDR(addr) ((addr) & 0xfffffff)

/* Stage 2 takes its arguments from the immediates of the lui/ori pairs that follow its first words. */
#define STAGE2_INSN_ARGS 4
typedef struct {
	unsigned short imm;
	unsigned short op;
} MipsInsn; /* size = 0x4 */

int chloe_stage1(ChloeObj *p)
{
	unsigned int path[4]; /* "/dev/akmem", encrypted */
	unsigned int pathKey = 0x9d1cb237;
	int size = IMAGE_PROGRAM + p->programSize;
	int fd, i, j, n, pos;
	AkmemAlloc alloc;
	AkmemSegment window;
	AkmemSegment *seg;
	AkmemCommit commit;
	unsigned int name[4]; /* "PS2REBOOT" */
	char *argv[1];
	unsigned char *image, *program;
	unsigned int *argTable;
	unsigned int key;
	unsigned char b;
	char c;

	path[0] = 0xeb79d618;
	path[1] = 0x1b0e0500;
	path[2] = 0xe46b0c4a;
	path[3] = 0x3e04b3dc;
	for (i = 0; i < 4; i++) {
		pathKey ^= path[i];
		path[i] = pathKey;
	}
	fd = p->openFn(path, O_WRONLY);
	path[0] = 0;
	path[1] = 0;
	path[2] = 0;
	path[3] = 0;
	if (fd < 0)
		return -1;

	seg = &window;
	alloc.count = 1;
	alloc.segments = seg;
	seg->start = (IMAGE_ADDR / p->pageSize) * p->pageSize;
	seg->end = ((IMAGE_ADDR + size + p->pageSize - 1) / p->pageSize) * p->pageSize;
	if (p->ioctlFn(fd, AKMEM_IOC_ALLOC, &alloc) < 0)
		goto fail;
	if (p->lseekFn(fd, IMAGE_ADDR, SEEK_SET) == -1)
		goto fail;

	image = (unsigned char *)p->mallocFn(size);
	if (image == 0)
		goto fail;
	p->memsetFn(image, 0, size);
	program = image + IMAGE_PROGRAM;
	argTable = (unsigned int *)(image + IMAGE_ARGV);

	/* the cipher of ChloeMaple */
	key = CHLOE_KEY;
	for (j = 0; j < p->stage2Size; j++) {
		b = ((unsigned char *)p->stage2)[j];
		image[j] = b ^ key;
		key = (key + (((b << 3) & ~7) | (b >> 5))) & 0xff;
	}
	p->memcpyFn(program, p->program, p->programSize);

	/* the third instruction, a nop, becomes a branch to the code after the arguments: its offset here, its opcode
	   below */
	image[8] = 0x13;
	((MipsInsn *)image)[STAGE2_INSN_ARGS + 0].imm = (unsigned int)p->sbiosAddr >> 16;
	((MipsInsn *)image)[STAGE2_INSN_ARGS + 1].imm = p->sbiosAddr & 0xffff;
	((MipsInsn *)image)[STAGE2_INSN_ARGS + 2].imm = (unsigned int)p->memSize >> 16;
	((MipsInsn *)image)[STAGE2_INSN_ARGS + 3].imm = p->memSize & 0xffff;
	((MipsInsn *)image)[STAGE2_INSN_ARGS + 4].imm = (unsigned int)p->programSize >> 16;
	((MipsInsn *)image)[STAGE2_INSN_ARGS + 5].imm = p->programSize & 0xffff;
	((MipsInsn *)image)[STAGE2_INSN_ARGS + 6].imm = p->argCount >> 16;
	((MipsInsn *)image)[STAGE2_INSN_ARGS + 7].imm = p->argCount & 0xffff;
	image[11] = 0x10; /* the opcode of the branch at image[8] */
	((MipsInsn *)image)[STAGE2_INSN_ARGS + 8].imm = (IMAGE_ADDR + IMAGE_ARGV) >> 16;
	((MipsInsn *)image)[STAGE2_INSN_ARGS + 9].imm = (IMAGE_ADDR + IMAGE_ARGV) & 0xffff;

	/* not checked against IMAGE_PROGRAM: the 10 arguments of 256 bytes of bnexec.cpp fit */
	pos = IMAGE_ARG_STRINGS;
	for (n = 0; n < p->argCount; n++) {
		argTable[n] = PHYS_ADDR(IMAGE_ADDR + pos);
		j = 0;
		do {
			c = ((char **)p->args)[n][j];
			image[pos] = c;
			pos++;
			j++;
		} while (c != 0);
	}

	if (p->writeFn(fd, image, size) < 0) {
		p->closeFn(fd);
		p->freeFn(image);
		return -1;
	}
	p->memsetFn(image, 0, size);
	p->freeFn(image);

	name[0] = 0x52325350;
	name[1] = 0x4f4f4245;
	name[2] = 0x54;
	name[3] = 0;
	argv[0] = (char *)name;
	commit.entry = IMAGE_ADDR;
	commit.argc = 1;
	commit.argv = argv;
	if (p->ioctlFn(fd, AKMEM_IOC_COMMIT, &commit) < 0)
		goto fail;
	p->closeFn(fd);
	return 0;

fail:
	p->closeFn(fd);
	return -1;
}
