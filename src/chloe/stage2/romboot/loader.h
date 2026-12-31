/* The loader (loader.s), linked at LOADER_ADDR, with kpatch in its data. */

#ifndef LOADER_H
#define LOADER_H

#include <eetypes.h>

#define LOADER_ADDR     0x200000        /* physical */

extern u_char loader[];
extern u_char loader_end[];

#endif /* LOADER_H */
