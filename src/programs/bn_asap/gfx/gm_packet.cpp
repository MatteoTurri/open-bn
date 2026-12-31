/*
 * gm_packet: DMA packet buffers and heap of the renderer on top of the VPU1 device (/dev/ps2mem).
 */

#include "gm_packet.h"

#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/ps2/dev.h>
#include <linux/ps2/ee.h>
#include "lib/ps2dev_ext.h"
#include "ps2vpu.h"
#include "programs/bn_asap/fw/fw.h"
#include "fw/fw_pk.h"  /* bn's, which declares fwPkAddDmaChain_withCall_physAddr */

/* Sizes that init() takes for 0. */
#define DEFAULT_DBUF_SIZE 0x8000
#define DEFAULT_HEAP_SIZE 0x8000

/* Frames after which the DMA has done with a block of the heap. */
#define CLEANUP_DELAY 4

/* The memory of the VU1 as the device maps it: 16 KB of program, then 16 KB of data. */
#define VU1_MICRO_SIZE         0x4000
#define VU1_MEM_SIZE           (2 * VU1_MICRO_SIZE)
#define VU1_MICRO_INSTRUCTIONS (VU1_MICRO_SIZE / 8)
#define VU1_DATA_QWORDS        1024

/* Pages of physical memory. The DMA tags of a half of the double buffer fill its last page, then the one before it and
   so on, while the data grows upwards. */
#define PAGE_SIZE 4096
#define PAGE_MASK 0xfff

gm_packet::gm_packet()
{
	fChannel = -1;
	unk_04 = 0;
	fVpu = 0;
	fExtraBuf = 0;
	fFlags = 0;
	fDbufSize = 0;
	fHeapSize = 0;
	fCleanupDelay = CLEANUP_DELAY;
	fPhysTable = 0;
	fMemBase = 0;
	fHeapMem = 0;
	fLastDbufUsed = 0;
	fLastDbufCap = 0;
}

gm_packet::~gm_packet()
{
	term();
}

int gm_packet::init(int dbufSize, int heapSize)
{
	term();

	if (dbufSize == 0)
		dbufSize = DEFAULT_DBUF_SIZE;
	if (heapSize == 0)
		heapSize = DEFAULT_HEAP_SIZE;
	fDbufSize = dbufSize;
	fHeapSize = heapSize;

	if (fChannel < 0) {
		fChannel = open("/dev/ps2mem", O_RDWR);
		if (fChannel < 0)
			return 0;
	}

	fVpu = g_vpu1;
	if (fVpu == 0)
		return 0;

	int pool = ps2_vpu_fd(fVpu);

	void *p = mmap(0, VU1_MEM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, pool, 0);
	if (p == MAP_FAILED)
		p = 0;
	fExtraBuf = (char *)p;

	int total = fDbufSize * 2 + fHeapSize;
	p = mmap(0, total, PROT_READ | PROT_WRITE, MAP_SHARED, fChannel, 0);
	if (p == MAP_FAILED)
		return 0;

	int npages = (total + PAGE_SIZE - 1) / PAGE_SIZE;

	fMemBase = (char *)p;
	fHeapMem = fMemBase + fDbufSize * 2;

	fPhysTable = new int[npages];
	ioctl(fChannel, PS2IOC_PHYSADDR, fPhysTable);

	init_heap();

	fParity = 0;
	unk_38 = 0;
	fPutStart = 0;
	fPutEnd = 0;
	fFlags = GM_PACKET_ACTIVE;
	fCursor = fMemBase;
	fTagCursor = fMemBase + fDbufSize - PAGE_SIZE;
	fChainStart = fTagCursor;
	return 1;
}

void gm_packet::term()
{
	if (!(fFlags & GM_PACKET_ACTIVE))
		return;

	if (fChannel >= 0) {
		if (fMemBase != 0) {
			int sz = fDbufSize * 2 + fHeapSize;
			munmap(fMemBase, sz);
			fMemBase = 0;
			fHeapMem = 0;
		}
		close(fChannel);
		fChannel = -1;
	}

	if (fExtraBuf != 0) {
		munmap(fExtraBuf, VU1_MEM_SIZE);
		fExtraBuf = 0;
	}

	fVpu = 0;
	unk_04 = 0;
	if (fPhysTable != 0) {
		delete[] fPhysTable;
		fPhysTable = 0;
	}

	fFlags &= ~GM_PACKET_ACTIVE;
}

void gm_packet::init_heap()
{
	int n = fHeapSize / 16 - 1;
	gm_heap_block *base = (gm_heap_block *)fHeapMem;
	gm_heap_block *first = base + 1;

	base->next = first;
	base->size = 1;
	first->next = 0;
	first->size = n;

	fHeapFreeList = base;
	fPendingList = 0;
}

void *gm_packet::alloc_heap(int size)
{
	if (!(fFlags & GM_PACKET_ACTIVE))
		return 0;
	if (size == 0)
		return 0;

	gm_heap_block *prev = fHeapFreeList;
	gm_heap_block *blk;

	size = (size + 15) / 16 + 1;

	blk = prev->next;
	while (blk != 0) {
		gm_heap_block *next = blk->next;

		if (blk->size >= size) {
			if (blk->size == size) {
				prev->next = next;
			} else {
				gm_heap_block *rest = (gm_heap_block *)((char *)blk + size * 16);
				prev->next = rest;
				rest->next = next;
				rest->size = blk->size - size;
				blk->size = size;
			}
			blk->gen = fParity;
			return (char *)blk + 16;
		}
		prev = blk;
		blk = next;
	}
	return 0;
}

void gm_packet::free_heap(void *p)
{
	if (!(fFlags & GM_PACKET_ACTIVE))
		return;
	if (!p)
		return;

	gm_heap_block *node = (gm_heap_block *)((char *)p - 16);
	gm_heap_block *prev = fHeapFreeList;
	gm_heap_block *cur = prev->next;

	while (cur != 0 && !(node < (void *)cur)) {
		prev = cur;
		cur = cur->next;
	}

	if ((char *)node + node->size * 16 == (char *)cur && cur != 0) {
		node->size += cur->size;
		node->next = cur->next;
	} else {
		node->next = cur;
	}

	if ((char *)prev + prev->size * 16 == (char *)node) {
		if (prev != fHeapFreeList) {
			prev->size += node->size;
			prev->next = node->next;
		} else {
			prev->next = node;
		}
	} else {
		prev->next = node;
	}
}

void gm_packet::free_heap2(void *p)
{
	if (!(fFlags & GM_PACKET_ACTIVE))
		return;
	if (!p)
		return;

	gm_heap_block *blk = (gm_heap_block *)((char *)p - 16);
	blk->pend = fPendingList;
	fPendingList = blk;
}

/* Frees the pending blocks that are at least fCleanupDelay generations old (an
   inline copy of free_heap); the younger ones stay pending. */
void gm_packet::cleanup_heap()
{
	if (!(fFlags & GM_PACKET_ACTIVE))
		return;
	if (fPendingList == 0)
		return;

	gm_heap_block *blk = fPendingList;
	gm_heap_block *prevKept = 0;

	for (;;) {
		int age = fParity - blk->gen;
		gm_heap_block *next = blk->pend;

		if (age >= fCleanupDelay) {
			char *up = (char *)blk + 16;
			if (!(fFlags & GM_PACKET_ACTIVE))
				goto skip;
			if (up == 0)
				goto skip;
			{
				gm_heap_block *node = (gm_heap_block *)(up - 16);
				gm_heap_block *prev = fHeapFreeList;
				gm_heap_block *cur = prev->next;

				while (cur != 0 && !(node < cur)) {
					prev = cur;
					cur = cur->next;
				}

				if ((char *)node + node->size * 16 == (char *)cur && cur != 0) {
					node->size += cur->size;
					node->next = cur->next;
				} else {
					node->next = cur;
				}

				if ((char *)prev + prev->size * 16 == (char *)node) {
					if (prev != fHeapFreeList) {
						prev->size += node->size;
						prev->next = node->next;
					} else {
						prev->next = node;
					}
				} else {
					prev->next = node;
				}
			}
		} else {
			if (prevKept != 0)
				prevKept->pend = blk;
			else
				fPendingList = blk;
			prevKept = blk;
		}

skip:
		blk = next;
		if (blk == 0)
			break;
	}

	if (prevKept != 0)
		prevKept->pend = 0;
	else
		fPendingList = 0;
}

void gm_packet::send()
{
	if (!(fFlags & GM_PACKET_ACTIVE))
		return;
	flush_packet();
	end_list();

	char *cur = fTagCursor;
	if (cur != fChainStart) {
		*(unsigned *)cur = PS2_DMATAG_RET << 28;
		*(unsigned *)(cur + 4) = 0;
		cur += 16;
		int r = (int)get_phys_addr((int *)fChainStart);
		fwPkAddDmaChain_withCall_physAddr(r);
		unsigned rem = (unsigned)(long)cur & PAGE_MASK;
		char *newcur = cur - 2 * PAGE_SIZE;
		if (rem == 0)
			cur = newcur;
		fTagCursor = cur;
		fChainStart = cur;
	}
}

void gm_packet::flip()
{
	if (!(fFlags & GM_PACKET_ACTIVE))
		return;
	flush_packet();
	end_list();

	char *cur = fTagCursor;
	if (cur != fChainStart) {
		*(unsigned *)cur = PS2_DMATAG_RET << 28;
		*(unsigned *)(cur + 4) = 0;
		cur += 16;
		fwPkAddDmaChain_withCall_physAddr(get_phys_addr((int *)fChainStart));
		if (((unsigned)(long)cur & PAGE_MASK) == 0)
			cur -= 2 * PAGE_SIZE;
		fTagCursor = cur;
		fChainStart = cur;
	}

	char *base = fMemBase;
	if (fParity & 1)
		base += fDbufSize;
	char *lim = (char *)((unsigned)(long)fTagCursor & ~PAGE_MASK);
	fLastDbufUsed = fCursor - base;
	fLastDbufCap = base + fDbufSize - lim;
	fParity++;
	char *next = fMemBase;
	next += (fParity & 1) * fDbufSize;
	fCursor = next;
	fTagCursor = next + fDbufSize - PAGE_SIZE;
	fChainStart = fTagCursor;

	cleanup_heap();
}

void gm_packet::wait()
{
	int fd = ps2_vpu_fd(fVpu);
	ioctl(fd, PS2IOC_SENDQCT, 1);
}

void *gm_packet::alloc_packet(int size)
{
	if (!(fFlags & GM_PACKET_ACTIVE))
		return 0;
	char *p = fCursor;
	fCursor = p + size;
	return p;
}

void gm_packet::put_packet(int *p, int size)
{
	if (!(fFlags & GM_PACKET_ACTIVE))
		return;
	int *end = (int *)((char *)p + size);
	if (p == fPutEnd) {
		fPutEnd = end;
	} else {
		flush_packet();
		fPutStart = p;
		fPutEnd = end;
	}
}

void gm_packet::flush_packet()
{
	if (!(fFlags & GM_PACKET_ACTIVE))
		return;
	char *putStart = (char *)fPutStart;
	if (putStart == 0)
		return;

	int wasListing = fFlags & GM_PACKET_LIST;
	fPutStart = 0;
	char *putEnd = (char *)fPutEnd;
	fPutEnd = 0;
	char *cur = fTagCursor;
	int remaining = (int)(putEnd - putStart);

	if (!wasListing) {
		if (remaining > 0) {
			do {
				if (((unsigned)(long)(cur + 16) & PAGE_MASK) == 0) {
					char *wrapped = cur - 2 * PAGE_SIZE + 16;
					*(unsigned *)cur = PS2_DMATAG_NEXT << 28;
					int r = (int)get_phys_addr((int *)wrapped);
					*(unsigned *)(cur + 4) = r;
					cur = wrapped;
				}
				int chunkBytes = PAGE_SIZE - ((unsigned)(long)putStart & PAGE_MASK);
				if (remaining < chunkBytes)
					chunkBytes = remaining;
				remaining -= chunkBytes;
				int qwords = chunkBytes / 16;
				*(unsigned *)cur = (PS2_DMATAG_REF << 28) | qwords;
				int phys = (int)get_phys_addr((int *)putStart);
				*(unsigned *)(cur + 4) = phys;
				cur += 16;
				putStart += chunkBytes;
			} while (remaining > 0);
		}
	} else {
		if (((unsigned)(long)cur & PAGE_MASK) == 0)
			cur = cur - 2 * PAGE_SIZE;
		int chunk = remaining / 16;
		*(unsigned *)cur = (PS2_DMATAG_REF << 28) | chunk;
		*(char **)(cur + 4) = putStart;
		cur += 16;
	}

	fTagCursor = cur;
}

void gm_packet::begin_list()
{
	if (!(fFlags & GM_PACKET_ACTIVE))
		return;
	if (fFlags & GM_PACKET_LIST)
		return;
	flush_packet();
	fFlags |= GM_PACKET_LIST;
	fListDataStart = fCursor;
	fListTagStart = fTagCursor;
}

/* Closes the display list opened by begin_list(): allocates in the heap the DMA tag buffer plus a copy of the
   segment [fListDataStart, fCursor), rebuilds the chain with rebuild_list_dmatag and copies the segment. */
int *gm_packet::end_list()
{
	if (!(fFlags & GM_PACKET_ACTIVE))
		return 0;
	if (!(fFlags & GM_PACKET_LIST))
		return 0;

	flush_packet();
	fFlags &= ~GM_PACKET_LIST;

	int count = count_list_dmatag();
	int extra = (count + 254) / 255 + 1;
	int tagBytes = (count + extra) * 16;
	int used = fCursor - fListDataStart;
	int *p = (int *)alloc_heap(tagBytes + used);
	int *data = (int *)((char *)p + tagBytes);
	if (p != 0) {
		rebuild_list_dmatag(p, data);
		memcpy(data, fListDataStart, used);
	}
	fCursor = fListDataStart;
	fTagCursor = fListTagStart;
	return p;
}

void gm_packet::put_list(int *p)
{
	if (!(fFlags & GM_PACKET_ACTIVE))
		return;
	if (fFlags & GM_PACKET_LIST)
		return;
	if (p == 0)
		return;

	flush_packet();
	char *cur = fTagCursor;
	if (((unsigned)(long)(cur + 16) & PAGE_MASK) == 0) {
		char *wrapped = cur - 2 * PAGE_SIZE + 16;
		*(unsigned *)cur = PS2_DMATAG_NEXT << 28;
		int r = (int)get_phys_addr((int *)wrapped);
		*(unsigned *)(cur + 4) = r;
		cur = wrapped;
	}
	*(unsigned *)cur = PS2_DMATAG_CALL << 28;
	int phys = (int)get_phys_addr((int *)p);
	*(unsigned *)(cur + 4) = phys;
	char *newcur = cur + 16;
	fTagCursor = newcur;
	p[-1] = fParity;
}

int gm_packet::count_list_dmatag()
{
	int *p = (int *)fListTagStart;
	int count = 0;
	while (p != (int *)fTagCursor) {
		unsigned off = (unsigned)(long)p & PAGE_MASK;
		if (off == 0)
			p = (int *)((char *)p - 2 * PAGE_SIZE);
		int tag = *p;
		int bytes = (tag & 0x00ffffff) << 4;
		p = (int *)((char *)p + 16);
		int next = count + 1;
		int extra = (bytes + PAGE_SIZE - 1) / (PAGE_SIZE - 1);
		count = next + extra;
	}
	return count;
}

/* Rebuilds in `list` the chain of DMA "ref" tags of the list [fListTagStart, fTagCursor),
   relocating by src - fListDataStart the addresses that still point into the
   double buffer (below fHeapMem) and splitting each tag at the ends of the physical pages. A NEXT tag
   continues the chain where the list itself goes into another page. */
void gm_packet::rebuild_list_dmatag(int *list, int *src)
{
	int *dst = list;
	char *tag = fListTagStart;
	int len0 = (char *)src - fListDataStart;

	if (tag != fTagCursor) {
		do {
			if (((unsigned)(long)tag & PAGE_MASK) == 0)
				tag -= 2 * PAGE_SIZE;

			int addr = *(int *)(tag + 4);
			unsigned word0 = *(unsigned *)tag;
			tag += 16;

			int bytes = (int)((word0 & 0x00ffffff) << 4);
			if ((unsigned)(long)addr < (unsigned)(long)fHeapMem)
				addr += len0;

			while (bytes > 0) {
				if (((unsigned)(long)(dst + 4) & PAGE_MASK) == 0) {
					dst[0] = PS2_DMATAG_NEXT << 28;
					dst[1] = get_phys_addr(dst + 4);
					dst += 4;
				}

				int chunk = PAGE_SIZE - (addr & PAGE_MASK);
				if (bytes < chunk)
					chunk = bytes;
				bytes -= chunk;
				dst[0] = (PS2_DMATAG_REF << 28) | (chunk / 16);
				dst[1] = get_phys_addr((int *)addr);
				dst += 4;
				addr += chunk;
			}
		} while (tag != fTagCursor);
	}

	*(unsigned *)dst = PS2_DMATAG_RET << 28;
	*(unsigned *)(dst + 1) = 0;
}

unsigned gm_packet::get_phys_addr(int *p)
{
	int off = (char *)p - fMemBase;
	int page = off / PAGE_SIZE;
	int within = off & PAGE_MASK;
	return fPhysTable[page] + within;
}

void *gm_packet::get_virt_addr(int phys)
{
	int total = fDbufSize * 2 + fHeapSize;
	int npages = (total + PAGE_SIZE - 1) / PAGE_SIZE;
	for (int i = 0; i < npages; i++) {
		int off = phys - fPhysTable[i];
		if ((unsigned)off < PAGE_SIZE) {
			return fMemBase + i * PAGE_SIZE + off;
		}
	}
	return 0;
}

void gm_packet::get_heap_usage(int *total, int *free, int *maxfree)
{
	if (total)
		*total = fHeapSize;

	if (free || maxfree) {
		int sum = 0;
		gm_heap_block *cur = fHeapFreeList;
		gm_heap_block *first = cur;
		int best = 0;
		do {
			int sz = cur->size;
			cur = cur->next;
			int bytes = sz * 16 - 16;
			sum += bytes;
			if (best < bytes)
				best = bytes;
		} while (cur != first); /* NOTE: bug: the list ends with 0, it is not circular. */

		if (free)
			*free = sum;
		if (maxfree)
			*maxfree = best;
	}
}

void gm_packet::get_dbuf_usage(int *size, int *used, int *cap)
{
	if (size)
		*size = fDbufSize;
	if (used)
		*used = fLastDbufUsed;
	if (cap)
		*cap = fLastDbufCap;
}

void gm_packet::render_heap(char *buf, int n)
{
	for (int i = 0; i < n; i++)
		buf[i] = 0;

	int total = fHeapSize;
	char *heapBase = fHeapMem;
	if (total == 0)
		return;

	for (gm_heap_block *blk = fHeapFreeList; blk != 0; blk = blk->next) {
		int offset = (char *)blk - heapBase;
		int end = offset + blk->size * 16;
		int start = offset * n / total;
		end = end * n / total;
		for (int i = start; i < end; i++)
			buf[i] = -1;
	}
}

void gm_packet::render_dbuf(char *buf, int n)
{
	int usedCol = fLastDbufUsed * n / fDbufSize;
	int capCol = fLastDbufCap * n / fDbufSize;
	int freeStart = n - capCol;
	for (int i = 0; i < n; i++) {
		if (i >= usedCol && i < freeStart)
			buf[i] = -1;
		else
			buf[i] = 0;
	}
}

void gm_packet::print_phys_table()
{
	int total = fDbufSize * 2 + fHeapSize;
	int npages = (total + PAGE_SIZE - 1) / PAGE_SIZE;
	for (int i = 0; i < npages; i++) {
		printf("%08x\n", fPhysTable[i]);
	}
	fflush(stdout);
}

void gm_packet::print_heap()
{
	printf("%p - %p ...\n", fHeapMem, fHeapMem + fHeapSize);

	gm_heap_block *minNode = fHeapFreeList;
	char *heapMem = fHeapMem;
	gm_heap_block *cur = minNode;
	gm_heap_block *first = minNode;
	do {
		if ((unsigned long)cur < (unsigned long)minNode)
			minNode = cur;
		cur = cur->next;
	} while (cur != first); /* NOTE: bug: the list ends with 0, it is not circular. */

	cur = minNode;
	do {
		if (cur == fHeapFreeList)
			printf("* ");
		else
			printf("  ");

		int size = cur->size;
		int startIdx = (int)(((char *)cur - heapMem) >> 4);
		int endIdx = startIdx + size;
		printf("%3d - %3d ( %3d QW )\n", startIdx, endIdx, size);

		cur = cur->next;
	} while (cur != minNode); /* NOTE: bug: the list ends with 0, it is not circular. */
}

/* Walks the DMA chain from fChainStart and prints each tag (an unknown ID
   prints as "----"), with the tag address translated to physical and
   the ADDR field to virtual. */
void gm_packet::print_chain()
{
	static char *tagName[] = { "REFE", "CNT ", "NEXT", "REF ", "REFS", "CALL", "RET ", "END ", "----" };
	int *p = (int *)fChainStart;
	int *ret = 0;

	while (p) {
		int qwc = p[0];
		int addr = p[1];

		char *virt;
		int total = fDbufSize * 2 + fHeapSize;
		int npages = (total + PAGE_SIZE - 1) / PAGE_SIZE;
		for (int i = 0; i < npages; i++) {
			int off = addr - fPhysTable[i];
			if ((unsigned)off < PAGE_SIZE) {
				virt = fMemBase + i * PAGE_SIZE + off;
				goto found;
			}
		}
		virt = 0;
found:

		int id = qwc >> 28;
		qwc = (qwc & 0xffff) << 4;
		if ((unsigned)id > PS2_DMATAG_END)
			id = PS2_DMATAG_END + 1;

		int *cur = p;
		switch (id) {
		case PS2_DMATAG_CNT:
			p += qwc / 4 + 4;
			break;
		case PS2_DMATAG_NEXT:
			p = (int *)virt;
			qwc = 1;
			break;
		case PS2_DMATAG_REF:
		case PS2_DMATAG_REFS:
			p += 4;
			break;
		case PS2_DMATAG_CALL:
			ret = p + 4;
			p = (int *)virt;
			break;
		case PS2_DMATAG_RET:
			p = ret;
			break;
		case PS2_DMATAG_REFE:
		case PS2_DMATAG_END:
		default:
			p = 0;
			break;
		}

		if (qwc == 0)
			virt = fMemBase;

		int off = (char *)cur - fMemBase;
		printf("%08x : %s %08x ( %08x - %08x bytes )\n", fPhysTable[off / PAGE_SIZE] + (off & PAGE_MASK),
		    tagName[id], virt - fMemBase, addr, qwc);
	}
}

void gm_packet::dump_vumem(int start, int count)
{
	printf("dump vumem 0x%04x\n", start);

	if (start < 0)
		start = 0;
	if (start > VU1_DATA_QWORDS)
		start = VU1_DATA_QWORDS;
	if (count < 0)
		count = 0;
	int maxn = VU1_DATA_QWORDS - start;
	if (count > maxn)
		count = maxn;

	int *p = (int *)(fExtraBuf + VU1_MICRO_SIZE + start * 16);
	float *fp = (float *)p;
	for (int i = 0; i < count; i++) {
		printf("%08x %08x %08x %08x : ", p[0], p[1], p[2], p[3]);
		printf("%.6f %.6f %.6f %.6f\n", fp[0], fp[1], fp[2], fp[3]);
		fp += 4;
		p += 4;
	}
}

void gm_packet::dump_micro(int start, int count)
{
	if (start < 0)
		start = 0;
	if (start > VU1_MICRO_INSTRUCTIONS)
		start = VU1_MICRO_INSTRUCTIONS;
	if (count < 0)
		count = 0;
	int maxn = VU1_MICRO_INSTRUCTIONS - start;
	if (count > maxn)
		count = maxn;

	int *p = (int *)(fExtraBuf + start * 8);
	for (int i = 0; i < count; i++) {
		printf("%08x %08x\n", p[0], p[1]);
		p += 2;
	}
}

void gm_packet::clear_vumem()
{
	int *p = (int *)(fExtraBuf + VU1_MICRO_SIZE);
	for (int i = 0; i < VU1_DATA_QWORDS; i++) {
		p[0] = 0;
		p[1] = 0;
		p[2] = 0;
		p[3] = 0;
		p += 4;
	}
}

void gm_packet::clear_micro()
{
	int *p = (int *)fExtraBuf;
	for (int i = 0; i < VU1_MICRO_INSTRUCTIONS; i++) {
		p[0] = 0;
		p[1] = 0;
		p += 2;
	}
}
