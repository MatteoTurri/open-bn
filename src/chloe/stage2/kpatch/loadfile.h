/* The calls to the LOADFILE server of the IOP. */

#ifndef LOADFILE_H
#define LOADFILE_H

#include <eetypes.h>

int lf_bind(void);
void lf_unbind(void);
int lf_module_load(const char *path, int arglen, const char *args, int mode);
int lf_buffer_load(void *addr, int arglen, const char *args, int mode);

/* Adds the request of lf_buffer_load() to the server, which in the ROM lacks it. */
int iop_patch(void);
void iop_find_modload(u_int *load_buffer, u_int *start_module);
void iop_find_loadfile(u_int *check, u_int *entry);

#endif /* LOADFILE_H */
