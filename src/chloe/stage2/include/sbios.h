/* The SBIOS of PS2 Linux: the services the console's boot loader leaves to the kernel. */

#ifndef SBIOS_H
#define SBIOS_H

#include <eetypes.h>

#define SB_GETVER       0
#define SB_SIFSENDCMD   34

typedef int (*sbios_t)(int service, void *arg);

/* the argument of SB_SIFSENDCMD */
struct sb_sifsendcmd_arg {
	u_int cid;
	void *packet;
	int packet_size;
	void *src;              /* extra data sent before the packet */
	void *dest;
	int size;
};

#endif /* SBIOS_H */
