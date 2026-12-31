/* sysmem: the memory of the IOP. */

#ifndef IOP_SYSMEM_H
#define IOP_SYSMEM_H

/* the mode of AllocSysMemory() */
#define ALLOC_FIRST         0       /* the lowest block that is large enough */
#define ALLOC_LAST          1       /* the highest block that is large enough */
#define ALLOC_ADDRESS       2       /* the block at ptr */

void *AllocSysMemory(int mode, int size, void *ptr);
int FreeSysMemory(void *ptr);

#endif /* IOP_SYSMEM_H */
