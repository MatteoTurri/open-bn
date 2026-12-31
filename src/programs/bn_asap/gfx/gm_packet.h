/*
 * gm_packet: the DMA packet double buffer and the qword heap of the GS/VU1
 * renderer. A heap block has a 16-byte header before the returned pointer.
 */

#ifndef GM_PACKET_H
#define GM_PACKET_H

/* Bits of gm_packet::fFlags. */
#define GM_PACKET_ACTIVE 1
#define GM_PACKET_LIST   2  /* between begin_list() and end_list() */

struct gm_heap_block {
	/* 0x00 */ gm_heap_block *next;  /* main free list, ascending addresses */
	/* 0x04 */ int size;  /* size in qwords, header included */
	/* 0x08 */ gm_heap_block *pend;  /* link of the pending list */
	/* 0x0C */ int gen;  /* generation (fParity) at allocation */
}; /* size = 0x10 */

class gm_graph;
struct ps2_vpu_struct;

class gm_packet {
	friend class gm_graph;

public:
	gm_packet();
	~gm_packet();

	int init(int dbufSize, int heapSize);
	void wait();
	void term();
	void send();
	void flip();

	void init_heap();
	void cleanup_heap();
	void *alloc_heap(int size);
	void free_heap(void *p);
	void free_heap2(void *p);

	void *alloc_packet(int size);
	void put_packet(int *p, int size);

	/* The write position of the double buffer; the caller writes the data there and then calls end_packet(). */
	int *begin_packet()
	{
		if (fFlags == 0)
			return 0;
		return (int *)fCursor;
	}
	/* Pads the data up to `p` with zeros to a qword, takes it from the buffer and returns its size. */
	int end_packet(int *p)
	{
		if (fFlags == 0)
			return 0;
		int rem = (int)p & 0xC;
		if (rem != 0) {
			for (; rem < 16; rem += 4)
				*p++ = 0;
		}
		int size = (char *)p - fCursor;
		fCursor = (char *)p;
		return size;
	}
	void begin_list();

	unsigned get_phys_addr(int *p);
	void *get_virt_addr(int phys);
	/* `free` gets the free bytes, `maxfree` those of the largest free block. */
	void get_heap_usage(int *total, int *free, int *maxfree);
	void get_dbuf_usage(int *size, int *used, int *cap);

	void put_list(int *p);
	int count_list_dmatag();
	void flush_packet();

	int *end_list();
	void rebuild_list_dmatag(int *list, int *src);
	void print_chain();

	void render_dbuf(char *buf, int n);
	void render_heap(char *buf, int n);
	void print_phys_table();
	void print_heap();
	void dump_vumem(int start, int count);
	void dump_micro(int start, int count);
	void clear_vumem();
	void clear_micro();

private:
	/* 0x00 */ int fChannel;  /* file descriptor of /dev/ps2mem, -1 = not open */
	/* 0x04 */ int unk_04;  /* only set to 0 */
	/* 0x08 */ ps2_vpu_struct *fVpu;  /* VPU1 handle (g_vpu1) */
	/* 0x0C */ char *fExtraBuf;  /* the memory of the VU1: program, then data */
	/* 0x10 */ unsigned fFlags;  /* GM_PACKET_* */
	/* 0x14 */ int fDbufSize;  /* size of one half of the double buffer */
	/* 0x18 */ int fHeapSize;  /* total heap size */
	/* 0x1C */ int fCleanupDelay;  /* generations before a pending block is freed (4) */
	/* 0x20 */ int *fPhysTable;  /* physical address of each page of fMemBase */
	/* 0x24 */ char *fMemBase;  /* double buffer (2 * fDbufSize), then the heap */
	/* 0x28 */ char *fHeapMem;  /* heap base, inside fMemBase */
	/* 0x2C */ gm_heap_block *fHeapFreeList;  /* free list sentinel */
	/* 0x30 */ gm_heap_block *fPendingList;  /* blocks waiting to be freed (free_heap2) */
	/* 0x34 */ char *fChainStart;  /* first DMA tag not yet added to the chain */
	/* 0x38 */ int unk_38;  /* only set to 0 */
	/* 0x3C */ int fParity;  /* frame counter (flip) */
	/* 0x40 */ char *fTagCursor;  /* DMA tag write cursor, at the end of the double buffer half */
	/* 0x44 */ char *fCursor;  /* bump allocation cursor */
	/* 0x48 */ char *fListTagStart;  /* tag cursor at begin_list */
	/* 0x4C */ char *fListDataStart;  /* data cursor at begin_list */
	/* 0x50 */ void *fPutStart;  /* start of the contiguous put_packet data not yet flushed, or 0 */
	/* 0x54 */ void *fPutEnd;  /* end of that data */
	/* 0x58 */ int fLastDbufUsed;
	/* 0x5C */ int fLastDbufCap;
}; /* size = 0x60 */

#endif
